use serde::{Deserialize, Serialize};
use std::{
    fs::{self, File, OpenOptions},
    io::{ErrorKind, Read, Write},
    os::unix::fs::{DirBuilderExt, OpenOptionsExt},
    path::Path,
};

type Result<T> = std::result::Result<T, &'static str>;
const LIMIT: u64 = 64 * 1024;

#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default, deny_unknown_fields)]
pub struct Config {
    pub version: u32,
    pub studio: super::extensions::Studio,
    pub style: String,
    pub dock_mode: String,
    pub icon_overrides: std::collections::BTreeMap<String, String>,
    pub pins: Vec<String>,
    pub shortcuts: std::collections::BTreeMap<String, Vec<String>>,
    pub follow_wallpaper: bool,
    pub picker: super::picker::Mode,
    pub window_access: bool,
    pub edge: String,
    pub thickness: u32,
    pub floating: bool,
    pub seconds: bool,
    pub military: bool,
    pub motion: super::motion::Motion,
    pub reduced_motion: bool,
    pub dashboard: super::dashboard::Dashboard,
    pub weather: super::weather::Weather,
    pub services: super::services::Services,
    pub media: super::media::Media,
    pub design: super::design::Design,
    pub theme: String,
    pub start: Vec<String>,
    pub center: Vec<String>,
    pub end: Vec<String>,
    pub disabled: Vec<String>,
}

impl Default for Config {
    fn default() -> Self {
        Self {
            version: 2,
            studio: Default::default(),
            style: "pills".into(),
            dock_mode: "always".into(),
            icon_overrides: Default::default(),
            pins: vec![],
            shortcuts: Default::default(),
            follow_wallpaper: false,
            picker: Default::default(),
            window_access: false,
            edge: "top".into(),
            thickness: 48,
            floating: true,
            seconds: false,
            military: true,
            motion: Default::default(),
            reduced_motion: false,
            dashboard: Default::default(),
            services: Default::default(),
            media: Default::default(),
            weather: Default::default(),
            design: Default::default(),
            theme: "cream".into(),
            start: vec!["session".into(), "workspaces".into()],
            center: vec!["date".into(), "clock".into()],
            end: vec!["dock".into(), "tray".into()],
            disabled: vec![],
        }
    }
}
fn builtins() -> impl Iterator<Item = &'static str> {
    super::registry::widgets().map(|(id, _)| id)
}

impl Config {
    pub fn validate(&self) -> Result<()> {
        self.validate_for(builtins())
    }
    fn validate_for<'a>(&self, catalog: impl Iterator<Item = &'a str>) -> Result<()> {
        if self.icon_overrides.len() > 50
            || self.icon_overrides.iter().any(|(id, icon)| {
                [id, icon].iter().any(|s| {
                    s.is_empty()
                        || s.len() > 192
                        || s.starts_with('.')
                        || !s
                            .bytes()
                            .all(|b| b.is_ascii_alphanumeric() || b"._-+".contains(&b))
                })
            })
        {
            return Err("Expected at most 50 named application icon overrides");
        }
        if self.pins.len() > 50
            || self.pins.iter().any(|id| {
                id.is_empty()
                    || id.len() > 192
                    || id.starts_with('.')
                    || !id
                        .bytes()
                        .all(|b| b.is_ascii_alphanumeric() || b"._-+".contains(&b))
            })
            || self
                .pins
                .iter()
                .collect::<std::collections::HashSet<_>>()
                .len()
                != self.pins.len()
        {
            return Err("Expected at most 50 distinct application IDs");
        }
        if self.picker == super::picker::Mode::Off
            && self.shortcuts.keys().any(|id| id.starts_with("wallpaper."))
        {
            return Err("Enable the wallpaper picker before binding its shortcuts");
        }
        if (!self.dashboard.enabled && self.shortcuts.contains_key("dashboard.toggle"))
            || (!(self.dashboard.enabled && self.media.enabled)
                && self.shortcuts.contains_key("media.toggle"))
        {
            return Err("Enable the drawer before binding its shortcut");
        }
        let mut seen = std::collections::HashSet::new();
        for (id, keys) in &self.shortcuts {
            if !super::BINDABLE.contains(&id.as_str())
                || keys.is_empty()
                || keys.len() > 2
                || keys.iter().any(|k| {
                    k.is_empty()
                        || k.len() > 64
                        || k.chars().any(char::is_control)
                        || !seen.insert(k.to_lowercase())
                })
            {
                return Err("Invalid or duplicate shortcut");
            }
        }
        self.studio.validate()?;
        self.services.validate()?;
        for (id, module) in [
            ("launcher.toggle", "launcher"),
            ("notifications.toggle", "notifications"),
            ("controls.toggle", "controls"),
        ] {
            let disabled = if module == "controls" {
                [
                    "audio",
                    "network",
                    "bluetooth",
                    "display",
                    "power",
                    "privacy",
                ]
                .iter()
                .all(|m| self.services.disabled.iter().any(|s| s == m))
            } else {
                self.services.disabled.iter().any(|s| s == module)
            };
            if self.shortcuts.contains_key(id) && (!self.dashboard.enabled || disabled) {
                return Err("Enable the module before binding its shortcut");
            }
        }
        self.dashboard.validate()?;
        self.media.validate()?;
        self.weather.validate()?;
        self.motion.validate()?;
        self.design.validate(&self.theme)?;
        if self.version != 2
            || !matches!(
                self.style.as_str(),
                "numbers"
                    | "dots"
                    | "pills"
                    | "icons"
                    | "names"
                    | "counts"
                    | "grid"
                    | "carousel"
                    | "hybrid"
            )
            || !matches!(self.dock_mode.as_str(), "always" | "intelligent" | "hover")
            || !matches!(self.edge.as_str(), "top" | "bottom" | "left" | "right")
            || !(40..=72).contains(&self.thickness)
        {
            return Err("Unsupported appearance or schema");
        }
        let mut ids: Vec<_> = self
            .start
            .iter()
            .chain(&self.center)
            .chain(&self.end)
            .map(String::as_str)
            .collect();
        ids.sort_unstable();
        let mut expected: Vec<_> = catalog.collect();
        expected.sort_unstable();
        let mut off = self.disabled.clone();
        off.sort();
        off.dedup();
        if ids != expected
            || off.len() != self.disabled.len()
            || !off.iter().all(|id| ids.contains(&id.as_str()))
        {
            return Err("Invalid or duplicate widget");
        }
        Ok(())
    }
}
fn read(path: &Path) -> Result<Option<String>> {
    let file = match OpenOptions::new()
        .read(true)
        .custom_flags(libc::O_NOFOLLOW | libc::O_NONBLOCK)
        .open(path)
    {
        Err(e) if e.kind() == ErrorKind::NotFound => return Ok(None),
        Err(_) => return Err("Cannot open profile safely"),
        Ok(f) => f,
    };
    if !file
        .metadata()
        .is_ok_and(|v| v.is_file() && v.len() <= LIMIT)
    {
        return Err("Expected a regular profile under 64 KiB");
    }
    let mut data = String::new();
    file.take(LIMIT + 1)
        .read_to_string(&mut data)
        .map_err(|_| "Cannot read profile")?;
    if data.len() as u64 > LIMIT {
        return Err("Profile too large");
    }
    Ok(Some(data))
}
pub fn load(path: &Path) -> Result<(Config, Option<String>)> {
    load_for(path, builtins())
}
fn load_for<'a>(
    path: &Path,
    catalog: impl Iterator<Item = &'a str>,
) -> Result<(Config, Option<String>)> {
    let text = read(path)?;
    let Some(raw) = text.as_ref() else {
        return Ok((Config::default(), None));
    };
    let mut table: toml::Table =
        toml::from_str(raw).map_err(|_| "Invalid TOML. Open safe mode or restore a backup.")?;
    match table.get("version").and_then(|n| n.as_integer()) {
        Some(1 | 2) => (),
        Some(0) => {
            if let Some(pos) = table.remove("position")
                && table.insert("edge".into(), pos).is_some()
            {
                return Err("Conflicting edge settings");
            }
            table.insert("version".into(), 1.into());
        }
        _ => return Err("Unknown profile version. The original file was preserved."),
    }
    let legacy = table.get("version").and_then(|n| n.as_integer()) == Some(1);
    let mut c: Config = table
        .try_into()
        .map_err(|_| "Unknown setting or invalid type")?;
    if legacy {
        c.version = 2;
        for (id, zone) in [("workspaces", &mut c.start), ("dock", &mut c.end)] {
            if !zone.iter().any(|v| v == id) {
                zone.push(id.into());
            }
            if !c.disabled.iter().any(|v| v == id) {
                c.disabled.push(id.into());
            }
        }
    }
    c.validate_for(catalog)?;
    Ok((c, text))
}
fn replace(path: &Path, data: &str) -> Result<()> {
    let tmp = path.with_extension(format!("tmp-{}", std::process::id()));
    let mut f = OpenOptions::new()
        .create_new(true)
        .write(true)
        .mode(0o600)
        .open(&tmp)
        .map_err(|_| "Cannot create private profile")?;
    if f.write_all(data.as_bytes())
        .and_then(|_| f.sync_all())
        .and_then(|_| fs::rename(&tmp, path))
        .is_err()
    {
        let _ = fs::remove_file(tmp);
        return Err("Cannot commit profile");
    }
    Ok(())
}
pub fn save(path: &Path, c: &Config, expected: Option<&str>) -> Result<String> {
    save_for(path, c, expected, builtins())
}
fn save_for<'a>(
    path: &Path,
    c: &Config,
    expected: Option<&str>,
    catalog: impl Iterator<Item = &'a str>,
) -> Result<String> {
    c.validate_for(catalog)?;
    let dir = path.parent().ok_or("No configuration directory")?;
    fs::DirBuilder::new()
        .recursive(true)
        .mode(0o700)
        .create(dir)
        .map_err(|_| "Cannot create config directory")?;
    if dir.is_symlink() {
        return Err("Use a regular Casandra directory");
    }
    let old = read(path)?;
    if old.as_deref() != expected {
        return Err("Profile changed outside Casandra. Restart to reload.");
    }
    let raw = toml::to_string_pretty(c).map_err(|_| "Cannot serialize settings")?;
    if raw.len() as u64 > LIMIT {
        return Err("Profile exceeds 64 KiB. Remove unused layouts or entries.");
    }
    if let Some(previous) = old {
        if previous == raw {
            return Ok(raw);
        }
        // Restoring a backup must never silently restore weather consent or location.
        let mut backup: toml::Table =
            toml::from_str(&previous).map_err(|_| "Cannot prepare profile backup")?;
        let extensions = backup.remove("studio").is_some();
        let weather = backup.remove("weather").is_some();
        let services = backup
            .get_mut("services")
            .and_then(toml::Value::as_table_mut);
        let changed = services.is_some();
        if let Some(options) = services {
            for id in [
                "history",
                "remote_art",
                "lyrics",
                "spectrum",
                "sensors",
                "gpu",
            ] {
                options.remove(id);
            }
        }
        let backup = if extensions || weather || changed {
            toml::to_string_pretty(&backup).map_err(|_| "Cannot prepare profile backup")?
        } else {
            previous
        };
        replace(&path.with_extension("bak"), &backup)?;
    }
    replace(path, &raw)?;
    File::open(dir)
        .and_then(|d| d.sync_all())
        .map_err(|_| "Check saved file. Directory sync failed.")?;
    Ok(raw)
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn drawer_settings_round_trip_without_backing_up_consent() {
        let dir = std::env::temp_dir().join(format!("casandra-drawer-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        let path = dir.join("config.toml");
        let mut c = Config::default();
        c.dashboard.tabs.reverse();
        c.services.spectrum = "linear".into();
        c.services.history = true;
        c.services.remote_art = true;
        c.services.favorites.push("org.example.Editor".into());
        c.weather.enabled = true;
        c.weather.label = "Test location".into();
        c.weather.latitude = "52.52".into();
        c.weather.longitude = "13.41".into();
        c.media.preferred = "org.mpris.MediaPlayer2.example".into();
        c.shortcuts
            .insert("media.toggle".into(), vec!["Ctrl+Alt+U".into()]);
        let saved = save(&path, &c, None).unwrap();
        assert_eq!(load(&path).unwrap().0, c);
        c.weather = Default::default();
        c.services.spectrum = "off".into();
        c.services.history = false;
        c.services.remote_art = false;
        save(&path, &c, Some(&saved)).unwrap();
        let (restored, raw) = load(&path.with_extension("bak")).unwrap();
        assert_eq!(restored, c);
        assert!(!raw.unwrap().contains("52.52"));
        c.media.enabled = false;
        assert!(c.validate().is_err());
        c.shortcuts.clear();
        c.validate().unwrap();
        fs::remove_dir_all(dir).unwrap();
    }
    #[test]
    fn hundred_widget_profile_round_trips() {
        let dir = std::env::temp_dir().join(format!("casandra-scale-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        let path = dir.join("config.toml");
        let ids: Vec<_> = (0..100).map(|i| format!("widget-{i}")).collect();
        let catalog = || ids.iter().map(String::as_str);
        let mut cfg = Config {
            start: ids[..35].to_vec(),
            center: ids[35..65].to_vec(),
            end: ids[65..].to_vec(),
            ..Config::default()
        };
        let mut previous = None;
        let start = std::time::Instant::now();
        for _ in 0..100 {
            cfg.start.rotate_left(1);
            previous = Some(save_for(&path, &cfg, previous.as_deref(), catalog()).unwrap());
            assert_eq!(load_for(&path, catalog()).unwrap().0, cfg);
        }
        eprintln!(
            "100 saves and reloads with 100 widget IDs: {:?}",
            start.elapsed()
        );
        // Only test storage uses this catalog. Unknown IDs remain rejected in the real host.
        assert!(load(&path).is_err());
        fs::remove_dir_all(dir).unwrap();
    }
}
