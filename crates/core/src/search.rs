//! Opt-in, bounded launcher providers. No interpreter, index, history database or network client.
use crate::extensions::plain;
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};
use std::{
    ffi::{CStr, CString, c_char},
    path::{Component, Path},
    sync::atomic::{AtomicU64, Ordering},
    time::{Duration, Instant},
};
#[derive(Clone, Default, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(default, deny_unknown_fields)]
pub struct Options {
    pub enabled: Vec<String>,
    pub folder: String,
    pub exclude: Vec<String>,
    pub bookmarks: Vec<Entry>,
    pub commands: Vec<Entry>,
}
#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Entry {
    pub name: String,
    pub value: String,
}
const PREFIX: [(&str, &str); 7] = [
    ("=", "math"),
    ("f ", "files"),
    ("b ", "bookmarks"),
    ("? ", "web"),
    (":", "emoji"),
    ("clip", "clipboard"),
    ("! ", "developer"),
];
fn args(value: &str) -> Option<Vec<&str>> {
    let words = match value {
        "docker ps" => vec!["-e", "/usr/bin/docker", "ps"],
        "podman ps" => vec!["-e", "/usr/bin/podman", "ps"],
        "terminal" => vec![],
        _ => {
            let host = value.strip_prefix("ssh ")?;
            if host.len() > 120
                || !host.as_bytes().first()?.is_ascii_alphanumeric()
                || !host
                    .bytes()
                    .all(|b| b.is_ascii_alphanumeric() || b"._-".contains(&b))
            {
                return None;
            }
            vec!["-e", "/usr/bin/ssh", host]
        }
    };
    Some(words)
}
fn private(p: &Path) -> bool {
    p.components().any(|c| match c {
        Component::Normal(s) => {
            let n = s.to_string_lossy();
            n.starts_with('.')
                || matches!(
                    n.to_ascii_lowercase().as_str(),
                    "node_modules"
                        | "target"
                        | "secrets"
                        | "private"
                        | "passwords"
                        | "credentials"
                        | "proc"
                        | "sys"
                        | "dev"
                )
        }
        Component::RootDir => false,
        _ => true,
    })
}
impl Options {
    pub fn validate(&self) -> Result<(), &'static str> {
        if self.enabled.len() > 7
            || self.enabled.iter().enumerate().any(|(i, x)| {
                self.enabled[..i].contains(x) || !PREFIX.iter().any(|(_, id)| x == id)
            })
        {
            return Err("Unknown or duplicate provider");
        }
        let folder = Path::new(&self.folder);
        if !self.folder.is_empty()
            && (!plain(&self.folder, 1024)
                || !folder.is_absolute()
                || folder.parent().is_none()
                || private(folder))
        {
            return Err("Choose a non-private subdirectory");
        }
        if self.exclude.len() > 32
            || self
                .exclude
                .iter()
                .any(|x| !plain(x, 80) || x.contains('/'))
        {
            return Err("Use up to 32 excluded file or folder names");
        }
        if self.bookmarks.len() > 50
            || self.commands.len() > 20
            || self
                .bookmarks
                .iter()
                .chain(&self.commands)
                .any(|e| !plain(&e.name, 80))
        {
            return Err("Check names or entry limit");
        }
        for b in &self.bookmarks {
            if !plain(&b.value, 512)
                || !b.value.starts_with("https://")
                || b.value.contains(['@', '\\', ' '])
                || b.value[8..].starts_with('/')
                || b.value.len() == 8
            {
                return Err("Use a public HTTPS bookmark without credentials");
            }
        }
        if self.commands.iter().any(|e| args(&e.value).is_none()) {
            return Err(
                "Allowed actions: terminal, docker ps, podman ps or ssh followed by one host alias",
            );
        }
        Ok(())
    }
}
struct Calc<'a> {
    s: &'a [u8],
    pos: usize,
}
impl Calc<'_> {
    fn peek(&mut self) -> u8 {
        while self.s.get(self.pos) == Some(&b' ') {
            self.pos += 1;
        }
        self.s.get(self.pos).copied().unwrap_or_default()
    }
    fn parse(&mut self, min: u8, depth: u8) -> Option<f64> {
        if depth > 16 {
            return None;
        }
        let mut a = match self.peek() {
            b'(' => {
                self.pos += 1;
                let v = self.parse(0, depth + 1)?;
                if self.peek() != b')' {
                    return None;
                }
                self.pos += 1;
                v
            }
            b'-' => {
                self.pos += 1;
                -self.parse(3, depth + 1)?
            }
            _ => {
                let start = self.pos;
                while self
                    .s
                    .get(self.pos)
                    .is_some_and(|x| x.is_ascii_digit() || *x == b'.')
                {
                    self.pos += 1;
                }
                std::str::from_utf8(&self.s[start..self.pos])
                    .ok()?
                    .parse::<f64>()
                    .ok()?
            }
        };
        loop {
            let op = self.peek();
            let prec = match op {
                b'+' | b'-' => 1,
                b'*' | b'/' => 2,
                _ => break,
            };
            if prec < min {
                break;
            }
            self.pos += 1;
            let b = self.parse(prec + 1, depth + 1)?;
            a = match op {
                b'+' => a + b,
                b'-' => a - b,
                b'*' => a * b,
                _ => a / b,
            };
            if !a.is_finite() {
                return None;
            }
        }
        Some(a)
    }
}
fn calculate(s: &str) -> Option<f64> {
    let parts: Vec<_> = s.split_whitespace().collect();
    if let [value, from, "to", to] = parts.as_slice() {
        let v = value.parse::<f64>().ok()?;
        let num = match (*from, *to) {
            ("c", "f") => v * 1.8 + 32.,
            ("f", "c") => (v - 32.) / 1.8,
            ("km", "mi") => v / 1.609344,
            ("mi", "km") => v * 1.609344,
            ("kg", "lb") => v / 0.45359237,
            ("lb", "kg") => v * 0.45359237,
            ("gib", "mib") => v * 1024.,
            ("mib", "gib") => v / 1024.,
            _ => return None,
        };
        return num.is_finite().then_some(num);
    }
    let mut c = Calc {
        s: s.as_bytes(),
        pos: 0,
    };
    let n = c.parse(0, 0)?;
    (c.pos == s.len() && n.is_finite()).then_some(n)
}
static EPOCH: AtomicU64 = AtomicU64::new(0);
#[unsafe(no_mangle)]
pub extern "C" fn casandra_cancel_search() -> u64 {
    EPOCH.fetch_add(1, Ordering::Relaxed).wrapping_add(1)
}
fn result(name: &str, op: &str, value: &str) -> Value {
    json!({"name":name,"op":op,"target":value,"id":value})
}
fn files(o: &Options, q: &str, epoch: u64) -> Vec<Value> {
    let mut rows = vec![];
    if q.chars().count() < 2 || o.folder.is_empty() || epoch != EPOCH.load(Ordering::Relaxed) {
        return rows;
    }
    let root = Path::new(&o.folder);
    if std::env::var_os("HOME").is_none_or(|p| Path::new(&p).starts_with(root))
        || root.canonicalize().as_deref().ok() != Some(root)
    {
        return rows;
    }
    let excluded: Vec<_> = o.exclude.iter().map(|name| name.to_lowercase()).collect();
    let start = Instant::now();
    let mut count = 0;
    let mut pending = vec![(root.to_path_buf(), 0)];
    while let Some((dir, depth)) = pending.pop() {
        if epoch != EPOCH.load(Ordering::Relaxed) || start.elapsed() > Duration::from_millis(300) {
            break;
        }
        let Ok(entries) = dir.read_dir() else {
            continue;
        };
        for entry in entries.flatten() {
            count += 1;
            if count > 10000
                || epoch != EPOCH.load(Ordering::Relaxed)
                || start.elapsed() > Duration::from_millis(300)
            {
                return rows;
            }
            let Ok(name) = entry.file_name().into_string() else {
                continue;
            };
            let lower = name.to_lowercase();
            if private(Path::new(&name))
                || excluded.contains(&lower)
                || lower.ends_with(".key")
                || lower.ends_with(".pem")
                || lower.ends_with(".kdbx")
            {
                continue;
            }
            let Ok(t) = entry.file_type() else { continue };
            if t.is_dir() && depth < 5 && pending.len() < 256 {
                pending.push((entry.path(), depth + 1));
            }
            if t.is_file()
                && lower.contains(q)
                && let Some(path) = entry.path().to_str()
                && plain(path, 2048)
            {
                rows.push(result(&format!("Reveal · {name}"), "file", path));
                if rows.len() == 24 {
                    return rows;
                }
            }
        }
    }
    rows
}
fn find(o: &Options, query: &str, epoch: u64) -> Value {
    let q = query.trim_start().to_lowercase();
    let Some(&(prefix, id)) = PREFIX
        .iter()
        .find(|(prefix, id)| q.starts_with(prefix) && o.enabled.iter().any(|x| x == id))
    else {
        return json!({});
    };
    let term = q[prefix.len()..].trim();
    let mut rows = vec![];
    match id {
        "files" => rows = files(o, term, epoch),
        "math" => {
            if let Some(n) = calculate(term) {
                let s = format!("{n}");
                rows.push(result(&format!("Copy · {s}"), "copy", &s));
            }
        }
        "clipboard" if term.is_empty() => {
            rows.push(result("Open Klipper history", "clipboard", ""))
        }
        "emoji" => {
            for (word, glyph) in [
                ("smile", "🙂"),
                ("laugh", "😂"),
                ("love heart", "❤️"),
                ("fire", "🔥"),
                ("check", "✅"),
                ("thumbs up", "👍"),
                ("rocket", "🚀"),
                ("wave", "👋"),
                ("eyes", "👀"),
                ("coffee", "☕"),
            ] {
                if word.contains(term) {
                    rows.push(result(&format!("{glyph}  {word}"), "copy", glyph));
                }
            }
        }
        "web" if !term.is_empty() => rows.push(result(
            "Search DuckDuckGo in browser",
            "web",
            query.trim_start()[prefix.len()..].trim(),
        )),
        "bookmarks" | "developer" => {
            for entry in if id == "bookmarks" {
                &o.bookmarks
            } else {
                &o.commands
            } {
                if !entry.name.to_lowercase().contains(term) {
                    continue;
                }
                if id == "developer" {
                    rows.push(json!({"name":entry.name,"op":"developer","id":entry.value,"args":args(&entry.value)}));
                } else {
                    rows.push(result(&entry.name, "link", &entry.value));
                }
            }
        }
        _ => {}
    }
    rows.truncate(24);
    json!({"provider":id,"rows":rows})
}
/// # Safety
/// The host provides a live NUL-terminated JSON request and releases the returned string with casandra_free.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn casandra_search(input: *const c_char, epoch: u64) -> *mut c_char {
    #[derive(Deserialize)]
    struct Query {
        prefs: Options,
        text: String,
    }
    // SAFETY: the caller holds the immutable request for the duration of the call.
    let raw = unsafe { CStr::from_ptr(input) }.to_bytes();
    let output = std::panic::catch_unwind(|| {
        if let Ok(q) = serde_json::from_slice::<Query>(raw)
            && q.text.len() <= 384
            && q.prefs.validate().is_ok()
        {
            return find(&q.prefs, &q.text, epoch);
        }
        json!({})
    })
    .unwrap_or_default();
    CString::new(output.to_string())
        .unwrap_or_default()
        .into_raw()
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn calculator_and_actions() {
        assert_eq!(calculate("2*(3+4) - 1"), Some(13.));
        assert_eq!(calculate("-2 + 2/4"), Some(-1.5));
        assert_eq!(calculate("0 c to f"), Some(32.));
        for s in ["1/0", "1 +", "2x", "1 2", "alert()"] {
            assert!(calculate(s).is_none());
        }
        for v in [
            "ssh -oProxyCommand=x",
            "ssh foo;id",
            "shell",
            "docker ps -a",
            "ssh a b",
        ] {
            assert!(args(v).is_none());
        }
        assert_eq!(args("ssh lab").unwrap(), ["-e", "/usr/bin/ssh", "lab"]);
    }
    #[test]
    fn explicit_providers_keep_input_local_and_route_only_granted_prefixes() {
        let mut o = Options::default();
        assert_eq!(find(&o, "? hidden", 0), json!({}));
        o.enabled = PREFIX.iter().map(|(_, id)| id.to_string()).collect();
        o.bookmarks.push(Entry {
            name: "Docs".into(),
            value: "https://example.org/Guide".into(),
        });
        o.commands.push(Entry {
            name: "Console".into(),
            value: "terminal".into(),
        });
        o.validate().unwrap();
        for (query, op, target) in [
            ("? MiXeD & input", "web", "MiXeD & input"),
            ("clip", "clipboard", ""),
            (":fire", "copy", "🔥"),
            ("b doc", "link", "https://example.org/Guide"),
            ("= 5+6", "copy", "11"),
        ] {
            let res = find(&o, query, 0);
            assert_eq!(res["rows"][0]["op"], op);
            assert_eq!(res["rows"][0]["target"], target);
        }
        assert_eq!(find(&o, "! con", 0)["rows"][0]["args"], json!([]));
        assert_eq!(find(&o, "clipboard", 0)["rows"], json!([]));
        o.bookmarks[0].value = "https://user@example.org".into();
        assert!(o.validate().is_err());
    }
    #[test]
    fn bounded_files() {
        let dir = std::env::temp_dir().join(format!("casandra-search-{}", std::process::id()));
        std::fs::create_dir(&dir).unwrap();
        let o = Options {
            folder: dir.to_str().unwrap().into(),
            exclude: vec!["skip".into()],
            ..Default::default()
        };
        for name in ["skip", ".hidden", "private"] {
            std::fs::create_dir(dir.join(name)).unwrap();
            std::fs::write(dir.join(name).join("missing"), "").unwrap();
        }
        std::os::unix::fs::symlink(dir.join("skip"), dir.join("other")).unwrap();
        let e = casandra_cancel_search();
        assert!(files(&o, "missing", e).is_empty());
        for n in 0..10000 {
            std::fs::write(dir.join(format!("hit-{n}")), "").unwrap();
        }
        assert_eq!(files(&o, "hit", e).len(), 24);
        for _ in 0..100 {
            let old = casandra_cancel_search();
            casandra_cancel_search();
            assert!(files(&o, "hit", old).is_empty());
        }
        std::fs::remove_dir_all(dir).unwrap();
    }
}
