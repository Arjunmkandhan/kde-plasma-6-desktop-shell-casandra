//! Local tools are separate from the exported shell profile and the credential vault.
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};
use std::{
    collections::BTreeSet,
    ffi::{CStr, CString, c_char},
    fs::{self, OpenOptions},
    io::Write,
    os::unix::fs::{DirBuilderExt, MetadataExt, OpenOptionsExt},
    path::Path,
};

type Result<T> = std::result::Result<T, &'static str>;
#[derive(Default, Serialize, Deserialize)]
#[serde(default, deny_unknown_fields)]
struct Tools {
    tasks: Vec<Task>,
    notes: String,
    end: i64,
    paused: i64,
    projects: Vec<String>,
    pins: Vec<String>,
    disabled: BTreeSet<String>,
    editor: String,
}
#[derive(Serialize, Deserialize)]
struct Task {
    text: String,
    due: i64,
    done: bool,
}
fn valid_repo(s: &str) -> bool {
    let parts: Vec<_> = s.split('/').collect();
    parts.len() == 2
        && parts.iter().all(|v| {
            !v.is_empty()
                && v.len() <= 100
                && !matches!(*v, "." | "..")
                && v.bytes()
                    .all(|b| b.is_ascii_alphanumeric() || b"-_.".contains(&b))
        })
}
impl Tools {
    fn edit(&mut self, cmd: &Value, now: i64) -> Result<()> {
        let action = cmd["op"].as_str().unwrap_or_default();
        let text = cmd["text"].as_str().unwrap_or_default();
        let n = cmd["value"].as_i64().unwrap_or(0);
        match action {
            "notes" if text.len() <= 65536 => self.notes = text.into(),
            "add"
                if self.tasks.len() < 1000
                    && !text.trim().is_empty()
                    && text.len() <= 512
                    && (0..=253402300799).contains(&n) =>
            {
                self.tasks.insert(
                    0,
                    Task {
                        text: text.trim().into(),
                        due: n,
                        done: false,
                    },
                )
            }
            "check" | "delete" if (0..self.tasks.len() as i64).contains(&n) => {
                let t = &mut self.tasks[n as usize];
                if action == "delete" {
                    self.tasks.remove(n as usize);
                } else {
                    t.done = !t.done;
                }
            }
            "start" if (1..=180).contains(&n) => {
                self.end = now + 60 * n;
                self.paused = 0;
            }
            "pause" if self.end > now => {
                self.paused = self.end - now;
                self.end = 0;
            }
            "resume" if self.paused > 0 => {
                self.end = now + self.paused;
                self.paused = 0;
            }
            "stop" => {
                self.end = 0;
                self.paused = 0;
            }
            "project"
                if self.projects.len() < 20
                    && Path::new(text).is_absolute()
                    && text.len() <= 4096
                    && !self.projects.iter().any(|p| p == text) =>
            {
                self.projects.push(text.into())
            }
            "pin"
                if self.pins.len() < 10
                    && valid_repo(text)
                    && !self.pins.iter().any(|v| v.eq_ignore_ascii_case(text)) =>
            {
                self.pins.push(text.into())
            }
            "unpin" => self.pins.retain(|v| v != text),
            "remove" => self.projects.retain(|v| v != text),
            "editor" if matches!(text, "code" | "kate" | "kdevelop" | "konsole") => {
                self.editor = text.into()
            }
            "toggle"
                if matches!(
                    text,
                    "tasks"
                        | "notes"
                        | "timer"
                        | "projects"
                        | "codeforces"
                        | "phone"
                        | "github"
                        | "whatsapp"
                        | "telegram"
                        | "discord"
                        | "spotify"
                        | "calendar"
                        | "mail"
                        | "events"
                        | "graph"
                        | "repos"
                        | "issues"
                        | "pulls"
                        | "reviews"
                        | "notifications"
                        | "runs"
                        | "releases"
                        | "library"
                        | "playback"
                        | "agenda"
                        | "inbox"
                ) =>
            {
                if !self.disabled.remove(text) {
                    self.disabled.insert(text.into());
                    if text == "timer" {
                        self.end = 0;
                        self.paused = 0;
                    }
                }
            }
            _ => return Err("Invalid input, duplicate or limit reached."),
        }
        Ok(())
    }
}

fn local(dir: &Path, cmd: &Value) -> Result<Value> {
    let file = dir.join("tools-v1.json");
    let mut data = match fs::symlink_metadata(&file) {
        Ok(m) if m.is_file() && m.len() <= 2_000_000 && m.mode() & 0o077 == 0 => {
            serde_json::from_slice::<Tools>(
                &fs::read(&file).map_err(|_| "Cannot read local data.")?,
            )
            .map_err(|_| "Damaged local data. Original preserved.")?
        }
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => Tools::default(),
        _ => return Err("Check ownership, permissions and size of private local data."),
    };
    if cmd["op"] != "load" {
        let now = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map_err(|_| "Check system time.")?
            .as_secs() as i64;
        data.edit(cmd, now)?;
        let bytes = serde_json::to_vec(&data).map_err(|_| "Cannot save.")?;
        if bytes.len() > 2_000_000 {
            return Err("Storage limit reached.");
        }
        fs::DirBuilder::new()
            .recursive(true)
            .mode(0o700)
            .create(dir)
            .map_err(|_| "Private data directory unavailable.")?;
        let tmp = dir.join(format!(".tools-{}.tmp", std::process::id()));
        let mut out = OpenOptions::new()
            .create_new(true)
            .write(true)
            .mode(0o600)
            .open(&tmp)
            .map_err(|_| "Cannot create private file.")?;
        if out
            .write_all(&bytes)
            .and_then(|_| out.sync_all())
            .and_then(|_| fs::rename(&tmp, &file))
            .is_err()
        {
            let _ = fs::remove_file(&tmp);
            return Err("Save failed. Original preserved.");
        }
    }
    Ok(json!(data))
}
fn cards(key: &str, v: &Value) -> Result<Value> {
    let mut rows = vec![];
    let mut row = |title: &str, detail: &str, url: &str| {
        if !title.is_empty() && rows.len() < 500 {
            rows.push(json!({"title":title.chars().take(160).collect::<String>(),"detail":detail.chars().take(180).collect::<String>(),"link":url.chars().take(512).collect::<String>()}));
        }
    };
    let s = |p: &str| v.pointer(p).and_then(Value::as_str).unwrap_or_default();
    match key {
        "graph" => {
            let graph = &v["data"]["viewer"]["contributionsCollection"]["contributionCalendar"];
            let weeks = graph["weeks"]
                .as_array()
                .ok_or("Contribution history unavailable.")?;
            let counts: Vec<u64> = weeks
                .iter()
                .rev()
                .take(53)
                .rev()
                .flat_map(|w| {
                    w["contributionDays"]
                        .as_array()
                        .into_iter()
                        .flatten()
                        .take(7)
                })
                .filter_map(|d| d["contributionCount"].as_u64())
                .collect();
            return Ok(
                json!([{"title":format!("{} contributions",graph["totalContributions"]),"days":counts}]),
            );
        }
        "mail" => row(
            "Inbox",
            &format!(
                "{} unread messages",
                v["messagesUnread"]
                    .as_u64()
                    .ok_or("Unread count unavailable.")?
            ),
            "https://mail.google.com/",
        ),
        "codeforces" if v["status"] == "OK" => {
            let handle = s("/result/0/handle");
            row(
                handle,
                &format!(
                    "{} · rating {}",
                    s("/result/0/rank"),
                    v["result"][0]["rating"]
                        .as_i64()
                        .map(|n| n.to_string())
                        .as_deref()
                        .unwrap_or("unrated")
                ),
                &format!("https://codeforces.com/profile/{handle}"),
            );
        }
        "playback" => row(
            s("/item/name"),
            if v["is_playing"] == true {
                "Playing"
            } else {
                "Paused"
            },
            s("/item/external_urls/spotify"),
        ),
        _ => {
            let list = match key {
                "agenda" | "library" | "reviews" | "issues" | "pulls" => &v["items"],
                "runs" => &v["workflow_runs"],
                _ => v,
            };
            for item in list
                .as_array()
                .ok_or("Requested data unavailable.")?
                .iter()
                .take(500)
            {
                let field = |p: &str| item.pointer(p).and_then(Value::as_str).unwrap_or_default();
                let url = field("/html_url");
                match key {
                    "repos" => row(field("/full_name"), field("/description"), url),
                    "issues" | "reviews" | "pulls" => row(field("/title"), field("/state"), url),
                    "notifications" => row(
                        field("/subject/title"),
                        field("/repository/full_name"),
                        "https://github.com/notifications",
                    ),
                    "runs" => row(
                        field("/name"),
                        item["conclusion"].as_str().unwrap_or(field("/status")),
                        url,
                    ),
                    "releases" => row(field("/tag_name"), field("/name"), url),
                    "library" => row(
                        field("/track/name"),
                        field("/track/artists/0/name"),
                        field("/track/external_urls/spotify"),
                    ),
                    "agenda" if item["status"] != "cancelled" => row(
                        item["summary"].as_str().unwrap_or("Busy"),
                        item["start"]["dateTime"]
                            .as_str()
                            .unwrap_or(field("/start/date")),
                        field("/htmlLink"),
                    ),
                    _ => {}
                }
            }
        }
    }
    Ok(json!(rows))
}
/// # Safety
/// Caller supplies a live, nul-terminated JSON buffer and releases the result with casandra_free.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn casandra_hub(input: *const c_char) -> *mut c_char {
    // SAFETY: the caller keeps the request live through this synchronous call.
    let bytes = unsafe { CStr::from_ptr(input) }.to_bytes();
    let result = std::panic::catch_unwind(|| {
        let cmd: Value = serde_json::from_slice(bytes).map_err(|_| "Invalid request")?;
        if let Some(key) = cmd["widget"].as_str() {
            cards(key, &cmd["data"]).map(|rows| json!({"rows":rows}))
        } else {
            local(
                Path::new(cmd["dir"].as_str().ok_or("Missing data path")?),
                &cmd,
            )
        }
    })
    .unwrap_or(Err("Cannot load data"))
    .unwrap_or_else(|e| json!({"error":e}));
    CString::new(result.to_string())
        .unwrap_or_default()
        .into_raw()
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn bounded_offline_tools() {
        let mut t = Tools::default();
        for i in 0..1000 {
            t.edit(
                &json!({"op":"add","text":format!("task {i}"),"value":10}),
                1,
            )
            .unwrap();
        }
        assert!(t.edit(&json!({"op":"add","text":"overflow"}), 2).is_err());
        for i in 0..100 {
            t.edit(&json!({"op":"start","value":25}), i).unwrap();
            t.edit(&json!({"op":"pause"}), i + 10).unwrap();
            t.edit(&json!({"op":"resume"}), i + 100).unwrap();
            assert_eq!(t.end, i + 1590);
        }
        assert!(!valid_repo("../bad"));
        assert!(!valid_repo("a/b?query"));
        assert!(valid_repo("KDE/kwallet"));
    }
    #[test]
    fn agenda_is_bounded_and_redacted() {
        let data = json!({"items":vec![json!({"summary":"meeting","description":"private","start":{"dateTime":"2026-12-17T12:00:00+05:30"}});501]});
        let r = cards("agenda", &data).unwrap();
        assert_eq!(r.as_array().unwrap().len(), 500);
        assert!(!r.to_string().contains("private"));
        assert!(cards("mail", &json!({})).is_err());
    }
}
