//! Data-only widgets. A manifest can bind one audited source, never code or another package.
use serde::{Deserialize, Serialize};
use std::collections::BTreeSet;
type Result<T> = std::result::Result<T, &'static str>;
#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Manifest {
    pub id: String,
    pub title: String,
    pub version: u16,
    pub api: u16,
    pub kind: String,
    pub permissions: Vec<String>,
    #[serde(default)]
    pub text: String,
}
#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Package {
    pub manifest: Manifest,
    pub enabled: bool,
}
#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Placement {
    pub id: String,
    pub output: String,
    pub x: u8,
    pub y: u8,
    pub w: u8,
    pub h: u8,
}
#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Layout {
    pub name: String,
    pub items: Vec<Placement>,
    #[serde(default = "normal_interval")]
    pub memory_seconds: u8,
}
#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(default, deny_unknown_fields)]
pub struct Studio {
    pub visible: bool,
    pub packages: Vec<Package>,
    pub layouts: Vec<Layout>,
    pub selected: String,
    pub battery: String,
    pub ac: String,
    pub search: crate::search::Options,
}
fn normal_interval() -> u8 {
    5
}
impl Default for Studio {
    fn default() -> Self {
        Self {
            visible: false,
            packages: vec![],
            selected: "Work".into(),
            layouts: [
                "Work",
                "Study",
                "Coding",
                "Gaming",
                "Entertainment",
                "Minimal",
            ]
            .into_iter()
            .map(|s| Layout {
                name: s.into(),
                items: vec![],
                memory_seconds: normal_interval(),
            })
            .collect(),
            battery: String::new(),
            ac: String::new(),
            search: Default::default(),
        }
    }
}
pub fn plain(s: &str, n: usize) -> bool {
    !s.trim().is_empty() && s.len() <= n && !s.chars().any(char::is_control)
}
impl Manifest {
    fn validate(&self) -> Result<()> {
        let grant = match self.kind.as_str() {
            "clock" | "calendar" => "time",
            "weather" => "weather",
            "media" => "media",
            "memory" => "memory",
            "label" => "",
            _ => return Err("Unknown widget type. Only built-in renderers are allowed."),
        };
        if self.api != 1
            || self.version == 0
            || !self.id.starts_with("widget.")
            || self.id.len() <= 7
            || self.id.len() > 64
            || !self.id[7..]
                .bytes()
                .all(|b| b.is_ascii_lowercase() || b.is_ascii_digit() || b == b'-')
            || !plain(&self.title, 64)
        {
            return Err("Expected API 1, a positive version, title and widget.id");
        }
        if (grant.is_empty() && (!self.permissions.is_empty() || !plain(&self.text, 240)))
            || (!grant.is_empty() && (self.permissions != [grant] || !self.text.is_empty()))
        {
            return Err(
                "Only the exact data permission for this type is allowed. Labels require text and no grants.",
            );
        }
        Ok(())
    }
}
pub fn parse(input: &str) -> Result<Manifest> {
    if input.len() > 2048 {
        return Err("Manifest exceeds 2 KiB");
    }
    let m: Manifest = serde_json::from_str(input).map_err(
        |_| "Invalid manifest or unsupported fields. No scripts, dependencies or nested widgets.",
    )?;
    m.validate()?;
    Ok(m)
}
impl Studio {
    pub fn validate(&self) -> Result<()> {
        if self.packages.len() > 32 || self.layouts.is_empty() || self.layouts.len() > 12 {
            return Err("Limit of 32 widgets and 12 layouts");
        }
        let mut ids = BTreeSet::new();
        for pkg in &self.packages {
            pkg.manifest.validate()?;
            if !ids.insert(&pkg.manifest.id) {
                return Err("Duplicate widget ID");
            }
        }
        let mut names = BTreeSet::new();
        let mut count = 0;
        for layout in &self.layouts {
            if !plain(&layout.name, 48) || !names.insert(&layout.name) {
                return Err("Layout names must be unique");
            }
            if !matches!(layout.memory_seconds, 5 | 15 | 60) {
                return Err("Select a supported memory refresh interval");
            }
            let mut slots = BTreeSet::new();
            for item in &layout.items {
                count += 1;
                if !ids.contains(&item.id)
                    || !plain(&item.output, 160)
                    || !slots.insert((&item.id, &item.output))
                    || item.w < 3
                    || item.h < 2
                    || item.x.saturating_add(item.w) > 24
                    || item.y.saturating_add(item.h) > 16
                {
                    return Err("Unknown, duplicate or out-of-bounds widget placement");
                }
            }
        }
        if count > 180
            || !names.contains(&self.selected)
            || [&self.ac, &self.battery]
                .iter()
                .any(|s| !s.is_empty() && !names.contains(*s))
        {
            return Err("Invalid layout selection or more than 180 placements");
        }
        self.search.validate()
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    fn widget(n: usize) -> Manifest {
        Manifest {
            id: format!("widget.test-{n}"),
            api: 1,
            version: 1,
            title: "Clock".into(),
            kind: "clock".into(),
            text: String::new(),
            permissions: vec!["time".into()],
        }
    }
    #[test]
    fn closed_schema() {
        let mut v = serde_json::to_value(widget(0)).unwrap();
        assert!(parse(&v.to_string()).is_ok());
        for (k, val) in [
            ("api", serde_json::json!(2)),
            ("permissions", serde_json::json!(["time", "network"])),
            ("requires", serde_json::json!(["widget.test-0"])),
            ("exec", serde_json::json!("sh")),
            ("kind", serde_json::json!("qml")),
        ] {
            let mut bad = v.clone();
            bad[k] = val;
            assert!(parse(&bad.to_string()).is_err());
        }
        v["text"] = "unrequested".into();
        assert!(parse(&v.to_string()).is_err());
    }
    #[test]
    fn independent_lifecycle() {
        let mut s = Studio::default();
        for n in 0..20 {
            s.packages.push(Package {
                manifest: widget(n),
                enabled: true,
            });
        }
        for _ in 0..100 {
            for i in 0..20 {
                let mut p = s.packages.remove(i);
                s.validate().unwrap();
                p.enabled = false;
                s.packages.insert(i, p);
                s.validate().unwrap();
                s.packages[i].enabled = true;
                assert!(s.packages.iter().all(|p| p.enabled));
            }
        }
    }
    #[test]
    fn layout_isolation() {
        let mut s = Studio::default();
        for n in 0..30 {
            let m = widget(n);
            s.layouts[0].items.push(Placement {
                id: m.id.clone(),
                output: "screen-a".into(),
                x: ((n % 6) * 4) as u8,
                y: ((n / 6) * 3) as u8,
                w: 4,
                h: 3,
            });
            s.packages.push(Package {
                manifest: m,
                enabled: true,
            });
        }
        let saved = s.layouts.clone();
        for n in 0..100 {
            s.selected = s.layouts[n % 6].name.clone();
            s.validate().unwrap();
        }
        assert_eq!(saved, s.layouts);
        s.layouts[1].memory_seconds = 0;
        assert!(s.validate().is_err());
        s.layouts[1].memory_seconds = 60;
        s.validate().unwrap();
        s.layouts[0].items[0].w = 255;
        assert!(s.validate().is_err());
    }
}
