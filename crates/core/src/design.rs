//! Fixed colors, style bounds and contrast policy shared by all Qt views.
use crate::palette::{contrast, hex};
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};
use std::collections::BTreeMap;

#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default, deny_unknown_fields)]
pub struct Design {
    pub radius: u8,
    pub spacing: u8,
    pub text_size: u8,
    pub icon_size: u8,
    pub monochrome: bool,
    pub outline: bool,
    pub opacity: u8,
    pub accents: BTreeMap<String, String>,
}
impl Default for Design {
    fn default() -> Self {
        Self {
            radius: 18,
            spacing: 10,
            text_size: 14,
            icon_size: 21,
            monochrome: false,
            outline: true,
            opacity: 100,
            accents: BTreeMap::new(),
        }
    }
}
impl Design {
    pub fn validate(&self, theme: &str) -> Result<(), &'static str> {
        if !matches!(theme, "cream" | "ink" | "sage" | "oled" | "contrast")
            || self.radius > 28
            || !(4..=16).contains(&self.spacing)
            || !(13..=18).contains(&self.text_size)
            || !(16..=28).contains(&self.icon_size)
            || !(90..=100).contains(&self.opacity)
        {
            return Err("Unsupported appearance or style range");
        }
        for (id, color) in &self.accents {
            if !(id == "all" || crate::registry::widgets().any(|(key, _)| key == id)) || !hex(color)
            {
                return Err("Use a known widget and a #RRGGBB accent");
            }
        }
        Ok(())
    }
    pub fn colors(&self, theme: &str, applied: Option<&Value>) -> Value {
        let mut roles = applied.cloned().unwrap_or_else(|| fixed(theme));
        let mut skipped = 0;
        let mut accents = BTreeMap::new();
        for (id, color) in &self.accents {
            if ["surface", "canvas", "tint"]
                .iter()
                .all(|key| contrast(color, roles[key].as_str().unwrap()) >= 4.5)
            {
                if id == "all" {
                    roles["accent"] = json!(color);
                } else {
                    accents.insert(id, color);
                }
            } else {
                skipped += 1;
            }
        }
        roles["accents"] = json!(accents);
        roles["skipped"] = json!(skipped);
        roles
    }
}
fn fixed(theme: &str) -> Value {
    let [canvas, surface, text, muted, accent, tint, line] = match theme {
        "ink" => [
            "#171920", "#242730", "#f7f0eb", "#c5bbc0", "#f3b6a9", "#48363c", "#95888e",
        ],
        "sage" => [
            "#e5eee6", "#f4faf5", "#203c34", "#405d50", "#226049", "#d3e7d9", "#728b7e",
        ],
        "oled" => [
            "#000000", "#090909", "#ffffff", "#ccced2", "#a5dafe", "#192635", "#8292a0",
        ],
        "contrast" => [
            "#000000", "#000000", "#ffffff", "#f2f2f2", "#ffec66", "#19212c", "#ffffff",
        ],
        _ => [
            "#f6eee6", "#fffaf4", "#392b2b", "#6e5554", "#8d3f47", "#f5dcd6", "#937977",
        ],
    };
    json!({"canvas":canvas,"surface":surface,"text":text,"muted":muted,"accent":accent,"tint":tint,"line":line,
        "dark":matches!(theme,"ink"|"oled"|"contrast")})
}

#[derive(Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Preset {
    version: u8,
    theme: String,
    design: Design,
}
pub fn parse(document: &str) -> Result<Value, &'static str> {
    if document.len() > 4096 {
        return Err("Style preset exceeds 4 KiB");
    }
    let data: Preset = serde_json::from_str(document).map_err(|_| "Invalid style preset")?;
    if data.version != 1 {
        return Err("Unknown style version");
    }
    data.design.validate(&data.theme)?;
    Ok(json!(data))
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn readable_presets_and_scoped_overrides() {
        let mut d = Design::default();
        let now = std::time::Instant::now();
        for i in 0..100 {
            let name = ["cream", "ink", "sage", "oled", "contrast"][i % 5];
            let roles = d.colors(name, None);
            for fg in ["text", "muted", "accent"] {
                for bg in ["surface", "canvas", "tint"] {
                    assert!(
                        contrast(roles[fg].as_str().unwrap(), roles[bg].as_str().unwrap()) >= 4.5,
                        "{name} {fg} {bg}"
                    );
                }
            }
        }
        eprintln!(
            "100 palette switches with contrast checks {:?}",
            now.elapsed()
        );
        d.accents.insert("clock".into(), "#112233".into());
        assert_eq!(d.colors("cream", None)["accents"]["clock"], "#112233");
        assert_eq!(d.colors("ink", None)["skipped"], 1);
        let doc = json!({"version":1,"theme":"cream","design":d});
        assert_eq!(parse(&doc.to_string()).unwrap(), doc);
        for bad in [
            r#"{"theme":"bad","version":1,"design":{}}"#,
            r#"{"theme":"ink","version":1,"design":{"text_size":99}}"#,
            r#"{"theme":"ink","version":1,"design":{},"shortcuts":{}}"#,
        ] {
            assert!(parse(bad).is_err());
        }
    }
}
