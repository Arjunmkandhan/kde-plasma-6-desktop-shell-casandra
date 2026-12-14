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
    pub edge: String,
    pub thickness: u32,
    pub floating: bool,
    pub seconds: bool,
    pub military: bool,
    pub reduced_motion: bool,
    pub theme: String,
    pub start: Vec<String>,
    pub center: Vec<String>,
    pub end: Vec<String>,
    pub disabled: Vec<String>,
}

impl Default for Config {
    fn default() -> Self {
        Self {
            version: 1,
            edge: "top".into(),
            thickness: 48,
            floating: true,
            seconds: false,
            military: true,
            reduced_motion: false,
            theme: "cream".into(),
            start: vec!["session".into()],
            center: vec!["date".into(), "clock".into()],
            end: vec!["tray".into()],
            disabled: vec![],
        }
    }
}
impl Config {
    pub fn validate(&self) -> Result<()> {
        if self.version != 1
            || !matches!(self.edge.as_str(), "top" | "bottom" | "left" | "right")
            || !(40..=72).contains(&self.thickness)
            || !matches!(self.theme.as_str(), "cream" | "ink" | "sage")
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
        let mut expected: Vec<_> = super::registry::widgets().map(|(id, _)| id).collect();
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
    let text = read(path)?;
    let Some(raw) = text.as_ref() else {
        return Ok((Config::default(), None));
    };
    let mut table: toml::Table =
        toml::from_str(raw).map_err(|_| "Invalid TOML. Open safe mode or restore a backup.")?;
    match table.get("version").and_then(|n| n.as_integer()) {
        Some(1) => (),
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
    let c: Config = table
        .try_into()
        .map_err(|_| "Unknown setting or invalid type")?;
    c.validate()?;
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
    c.validate()?;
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
    if let Some(previous) = old {
        if previous == raw {
            return Ok(raw);
        }
        replace(&path.with_extension("bak"), &previous)?;
    }
    replace(path, &raw)?;
    File::open(dir)
        .and_then(|d| d.sync_all())
        .map_err(|_| "Check saved file. Directory sync failed.")?;
    Ok(raw)
}
