//! Pinned SKWD-Wall Custom v2 launch contract. Never run a discovery command.
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};
use std::{
    ffi::CString,
    os::unix::ffi::OsStrExt,
    path::{Path, PathBuf},
};

#[derive(Clone, Copy, Debug, Default, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "lowercase")]
pub enum Mode {
    #[default]
    Auto,
    Local,
    System,
    Off,
}

const CUSTOM: &str = "skwd-wall-custom";
const HELM: &str = "skwd-helm";
pub const ACTIONS: &[&str] = &[
    "wallpaper.open",
    "wallpaper.mixer",
    "wallpaper.settings",
    "wallpaper.next",
    "wallpaper.previous",
];

fn executable(dir: &Path, name: &str) -> Option<PathBuf> {
    let path = dir.join(name).canonicalize().ok()?;
    if path.file_name()? != name || !path.is_file() {
        return None;
    }
    let c = CString::new(path.as_os_str().as_bytes()).ok()?;
    // SAFETY: c owns a live, NUL-terminated absolute path.
    (unsafe { libc::access(c.as_ptr(), libc::X_OK) } == 0).then_some(path)
}

pub fn plan(mode: Mode, id: &str, profile: Option<&str>) -> Result<Value, &'static str> {
    if mode == Mode::Off {
        return Err("Wallpaper integration is off");
    }
    let home = std::env::var_os("HOME").map(PathBuf::from);
    resolve(mode, home.as_deref(), Path::new("/usr/bin"), id, profile)
}

fn resolve(
    mode: Mode,
    home: Option<&Path>,
    system: &Path,
    id: &str,
    profile: Option<&str>,
) -> Result<Value, &'static str> {
    let local = home
        .filter(|p| p.is_absolute() && matches!(mode, Mode::Auto | Mode::Local))
        .into_iter()
        .flat_map(|p| [p.join(".local/bin"), p.join(".local/lib/skwd-wall-custom")]);
    let package = matches!(mode, Mode::Auto | Mode::System).then(|| system.to_owned());
    let picker = local
        .chain(package)
        .find_map(|dir| executable(&dir, CUSTOM))
        .ok_or("No executable SKWD-Wall Custom launcher found for this selection")?;
    let helm = picker
        .parent()
        .and_then(|p| executable(p, HELM))
        .or_else(|| executable(system, HELM));
    let location = if picker.starts_with(system) {
        "System package"
    } else {
        "Local installation"
    };
    let args = match (id, profile) {
        ("", None) => return Ok(json!({"location":location,"controls":helm.is_some()})),
        ("wallpaper.open", None) => vec![],
        ("wallpaper.mixer", None) => vec!["--mixer"],
        ("wallpaper.open", Some(name))
            if !name.is_empty()
                && name.len() <= 128
                && !name.starts_with('-')
                && name.trim() == name
                && !name.chars().any(char::is_control) =>
        {
            vec!["--profile", name]
        }
        ("wallpaper.settings", None) => vec!["ui", "open", "settings"],
        ("wallpaper.next", None) => vec!["next"],
        ("wallpaper.previous", None) => vec!["prev"],
        _ => return Err("Invalid picker action or profile ID"),
    };
    let control = matches!(
        id,
        "wallpaper.settings" | "wallpaper.next" | "wallpaper.previous"
    );
    let path = if control {
        helm.ok_or("SKWD controls require skwd-helm")?
    } else {
        picker
    };
    let program = path.to_str().ok_or("SKWD launcher path needs UTF-8")?;
    Ok(json!({"program":program,"args":args,"control":control}))
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::{
        fs,
        os::unix::fs::{PermissionsExt, symlink},
    };
    #[test]
    fn installations_and_launch_contract() {
        let root = std::env::temp_dir().join(format!("casandra-picker-{}", std::process::id()));
        fs::create_dir(&root).unwrap();
        let bin = root.join(".local/bin");
        let app = root.join(".local/lib/skwd-wall-custom");
        let sys = root.join("usr/bin");
        for p in [&bin, &app, &sys] {
            fs::create_dir_all(p).unwrap();
        }
        let find = |mode| resolve(mode, Some(&root), &sys, "wallpaper.open", None);
        let stock = sys.join("skwd-wall");
        fs::write(&stock, "").unwrap();
        fs::set_permissions(&stock, fs::Permissions::from_mode(0o755)).unwrap();
        symlink(&stock, bin.join(CUSTOM)).unwrap();
        fs::write(sys.join(CUSTOM), "").unwrap();
        assert!(find(Mode::Auto).is_err());
        fs::set_permissions(sys.join(CUSTOM), fs::Permissions::from_mode(0o755)).unwrap();
        assert_eq!(
            find(Mode::Auto).unwrap()["program"],
            json!(sys.join(CUSTOM))
        );
        fs::remove_file(bin.join(CUSTOM)).unwrap();
        symlink(app.join(CUSTOM), bin.join(CUSTOM)).unwrap();
        assert!(find(Mode::Local).is_err());
        fs::copy(&stock, app.join(CUSTOM)).unwrap();
        assert_eq!(
            find(Mode::Auto).unwrap()["program"],
            json!(app.join(CUSTOM))
        );
        assert_eq!(
            find(Mode::System).unwrap()["program"],
            json!(sys.join(CUSTOM))
        );
        assert!(find(Mode::Off).is_err());
        let call = |id, profile| resolve(Mode::Local, Some(&root), &sys, id, profile);
        assert!(call("wallpaper.next", None).is_err());
        fs::copy(&stock, app.join(HELM)).unwrap();
        for (id, argv) in [
            ("wallpaper.open", vec![]),
            ("wallpaper.mixer", vec!["--mixer"]),
            ("wallpaper.settings", vec!["ui", "open", "settings"]),
            ("wallpaper.next", vec!["next"]),
            ("wallpaper.previous", vec!["prev"]),
        ] {
            assert_eq!(call(id, None).unwrap()["args"], json!(argv));
        }
        for bad in ["", "--debug", "a\nclose", "a\0b"] {
            assert!(call("wallpaper.open", Some(bad)).is_err());
        }
        assert_eq!(
            call("wallpaper.open", Some("Night sky")).unwrap()["args"],
            json!(["--profile", "Night sky"])
        );
        fs::remove_dir_all(root).unwrap();
    }
}
