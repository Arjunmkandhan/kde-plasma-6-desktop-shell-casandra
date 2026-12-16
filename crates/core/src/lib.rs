//! Rust state owner. Qt serializes edits and moves disk saves to a worker.
mod config;
mod dashboard;
mod design;
mod desktop;
mod extensions;
mod hub;
mod media;
mod metrics;
mod motion;
mod palette;
mod picker;
mod registry;
mod search;
mod services;
#[cfg(test)]
mod tests;
mod weather;

use config::{Config, load, save};
use registry::Registry;
use serde::Deserialize;
use serde_json::{Value, json};
use std::{
    ffi::{CStr, CString, c_char},
    path::PathBuf,
    sync::Mutex,
};

const BINDABLE: [&str; 19] = [
    "widgets.open",
    "providers.open",
    "launcher.toggle",
    "controls.toggle",
    "notifications.toggle",
    "accounts.open",
    "communications.open",
    "projects.open",
    "study.open",
    "settings.open",
    "workspaces.open",
    "dock.toggle",
    "wallpaper.open",
    "wallpaper.next",
    "wallpaper.previous",
    "dashboard.toggle",
    "media.toggle",
    "motion.open",
    "motion.toggle",
];
const ACTIONS: [&str; 21] = [
    "widgets.open",
    "providers.open",
    "settings.open",
    "launcher.toggle",
    "controls.toggle",
    "notifications.toggle",
    "accounts.open",
    "communications.open",
    "projects.open",
    "study.open",
    "shell.disable",
    "shell.status",
    "dashboard.toggle",
    "media.toggle",
    "media.play_pause",
    "media.next",
    "media.previous",
    "motion.open",
    "motion.toggle",
    "workspaces.open",
    "dock.toggle",
];
fn validate_action(name: &str) -> Result<(), &'static str> {
    if ACTIONS.contains(&name) || picker::ACTIONS.contains(&name) {
        Ok(())
    } else {
        Err("Unknown action or invalid arguments")
    }
}
#[derive(Deserialize)]
#[serde(tag = "op", rename_all = "lowercase", deny_unknown_fields)]
enum Request {
    Init {
        path: PathBuf,
        safe: bool,
    },
    Preview {
        config: Config,
        revision: u64,
    },
    Save {
        config: Config,
        revision: u64,
    },
    Cancel,
    Action {
        id: String,
    },
    Actions,
    Weather {
        body: Value,
    },
    Media {
        player: Value,
        action: String,
        value: Option<f64>,
    },
    Manifest {
        document: String,
    },
    Preset {
        document: String,
    },
    Colors,
    Palette {
        kind: String,
        frame: Option<Value>,
    },
    Picker {
        #[serde(default)]
        id: String,
        profile: Option<String>,
    },
    Desktops {
        snapshot: desktop::Snapshot,
    },
    Verify {
        before: desktop::Snapshot,
        after: desktop::Snapshot,
        operation: String,
        target: String,
    },
    Defaults,
}
#[derive(Default)]
struct Core {
    path: PathBuf,
    raw: Option<String>,
    saved: Config,
    current: Config,
    registry: Registry,
    feed: palette::Feed,
    readonly: bool,
    warning: String,
}
impl Core {
    fn dispatch(&mut self, request: Request) -> Result<Value, &'static str> {
        let commit = matches!(request, Request::Save { .. });
        match request {
            Request::Init { path, safe } => {
                if !path.is_absolute() {
                    return Err("Expected an absolute config path");
                }
                registry::validate(registry::MODULES)?;
                *self = Self::default();
                self.path = path;
                self.readonly = safe;
                if safe {
                    self.saved.disabled = vec!["tray".into()];
                    self.warning = "Safe mode · changes are temporary".into();
                } else {
                    match load(&self.path) {
                        Ok((c, raw)) => {
                            self.saved = c;
                            self.raw = raw;
                        }
                        Err(msg) => {
                            self.readonly = true;
                            self.warning = msg.into();
                            self.saved.disabled = vec!["tray".into()];
                        }
                    }
                }
                self.current = self.saved.clone();
            }
            Request::Preview { config, revision } | Request::Save { config, revision } => {
                if !self.registry.accepts(revision) {
                    return Err("Stale settings. Retry the change.");
                }
                config.validate()?;
                if self.readonly && !config.disabled.iter().any(|id| id == "tray") {
                    return Err("Tray is unavailable during recovery");
                }
                if commit {
                    if self.readonly {
                        return Err("Read-only session");
                    }
                    self.raw = Some(save(&self.path, &config, self.raw.as_deref())?);
                    self.saved = config.clone();
                }
                self.current = config;
            }
            Request::Cancel => self.current = self.saved.clone(),
            Request::Action { id } => {
                validate_action(&id)?;
                return Ok(json!({"action":id}));
            }
            Request::Desktops { snapshot } => return Ok(json!({"snapshot":snapshot.checked()?})),
            Request::Verify {
                before,
                after,
                operation,
                target,
            } => {
                return Ok(
                    json!({"ok":before.checked()?.verify(&after.checked()?,&operation,&target)}),
                );
            }
            Request::Weather { body } => return weather::parse(body),
            Request::Media {
                player,
                action,
                value,
            } => return media::plan(&player, &action, value),
            Request::Manifest { document } => {
                if self.readonly {
                    return Err("Extensions disabled in recovery");
                }
                return Ok(json!({"manifest":extensions::parse(&document)?}));
            }
            Request::Preset { document } => return design::parse(&document),
            Request::Colors => {
                return Ok(self
                    .current
                    .design
                    .colors(&self.current.theme, self.feed.roles()));
            }
            Request::Palette { kind, frame } => {
                if self.readonly || !self.current.follow_wallpaper {
                    return Err("Wallpaper colors disabled");
                }
                return self.feed.step(&kind, frame.unwrap_or(Value::Null));
            }
            Request::Picker { id, profile } => {
                if self.readonly || self.path.as_os_str().is_empty() {
                    return Err("Wallpaper launcher unavailable in recovery");
                }
                return picker::plan(self.current.picker, &id, profile.as_deref());
            }
            Request::Actions => {
                return Ok(json!({"actions":([&ACTIONS[..],picker::ACTIONS].concat())}));
            }
            Request::Defaults => {
                let mut defaults = Config::default();
                if self.readonly {
                    defaults.disabled.push("tray".into());
                }
                return Ok(json!({"defaults":defaults}));
            }
        }
        if !self.current.follow_wallpaper {
            self.feed = palette::Feed::default();
        }
        self.registry.update(&self.current)?;
        Ok(
            json!({"widgets":registry::widgets().collect::<std::collections::BTreeMap<_,_>>(),"config":self.current,"revision":self.registry.revision,
            "readOnly":self.readonly,"warning":self.warning,"dirty":self.saved!=self.current,
            "desktops":!self.readonly && self.registry.leases("desktops")>0,"time":self.registry.leases("time")>0,"tray":self.registry.leases("watcher")>0}),
        )
    }
}
static CORE: Mutex<Option<Core>> = Mutex::new(None);
fn process(bytes: &[u8]) -> Result<Value, &'static str> {
    if bytes.len() > 65536 {
        return Err("Request exceeds size limit");
    }
    let req = serde_json::from_slice(bytes).map_err(|_| "Invalid request")?;
    CORE.lock()
        .map_err(|_| "Core unavailable")?
        .get_or_insert_with(Core::default)
        .dispatch(req)
}
/// # Safety
/// Input is a non-null NUL-terminated buffer kept alive by Qt until return.
/// Caller must release the result once with casandra_free.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn casandra_request(input: *const c_char) -> *mut c_char {
    let result = std::panic::catch_unwind(|| {
        // SAFETY: host owns this immutable QByteArray for the entire call.
        let bytes = unsafe { CStr::from_ptr(input) }.to_bytes();
        process(bytes)
    })
    .unwrap_or(Err("Core panic"))
    .unwrap_or_else(|e| json!({"error":e}));
    CString::new(result.to_string())
        .unwrap_or_default()
        .into_raw()
}
/// # Safety
/// Only accept a live pointer returned by casandra_request, exactly once.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn casandra_free(data: *mut c_char) {
    // SAFETY: matching allocator and ownership as specified above.
    drop(unsafe { CString::from_raw(data) });
}
/// Delay to the next local calendar tick. Qt formats using the user's locale.
#[unsafe(no_mangle)]
pub extern "C" fn casandra_tick(ms: i64, seconds: bool) -> i32 {
    let interval = if seconds { 1000 } else { 60000 };
    (interval - ms.rem_euclid(interval)) as i32
}
