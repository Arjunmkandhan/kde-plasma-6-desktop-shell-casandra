//! SKWD beta.29 has no wallpaper revision or output ID in theme.current.
//! Only the latest correlated reply can replace the shared applied palette.
use serde_json::{Value, json};

#[derive(Default)]
pub struct Feed {
    serial: u64,
    subscribed: bool,
    pending: Option<u64>,
    source: Option<String>,
    last: Option<Value>,
}

impl Feed {
    pub fn roles(&self) -> Option<&Value> {
        self.last.as_ref()
    }
    pub fn step(&mut self, kind: &str, frame: Value) -> Result<Value, &'static str> {
        match kind {
            "connect" => {
                self.subscribed = false;
                self.source = None;
                self.pending = None;
                return Ok(self.send("subscribe"));
            }
            "fetch" if self.subscribed && self.pending.is_none() => {
                return Ok(self.send("theme.current"));
            }
            "frame" => (),
            _ => return Err("Invalid palette operation"),
        }
        if let Some(event) = frame.get("event") {
            if event == "skwd.wall.unsubscribed" {
                return Ok(json!({"retry":true}));
            }
            if event != "skwd.wall.theme_done" || !self.subscribed {
                return Ok(Value::Null);
            }
            self.pending = None;
            self.source = None;
            let data = &frame["data"];
            if data["ok"] != true || !valid_source(&data["source"]) {
                return Ok(
                    json!({"stop":true,"status":"SKWD theme unconfirmed. Keeping previous colors."}),
                );
            }
            self.source = data["source"].as_str().map(str::to_owned);
            return Ok(json!({"defer":true}));
        }
        if self.pending.is_none() || frame["id"].as_u64() != self.pending {
            return Ok(Value::Null);
        }
        self.pending = None;
        if !self.subscribed {
            if frame.get("error").is_some() || frame["result"]["subscribed"] != true {
                return Ok(json!({"retry":true}));
            }
            self.subscribed = true;
            return Ok(self.send("theme.current"));
        }
        let expected = self.source.take();
        let snapshot = &frame["result"];
        if frame.get("error").is_some()
            || !valid_source(&snapshot["source"])
            || expected.is_some_and(|s| snapshot["source"] != s)
        {
            return Ok(
                json!({"stop":true,"status":"No matching applied snapshot. Keeping previous colors."}),
            );
        }
        let Some(roles) = validate(snapshot) else {
            return Ok(
                json!({"stop":true,"status":"Invalid SKWD colors. Keeping previous colors."}),
            );
        };
        let mut result = json!({"stop":true,"status":"Following the applied SKWD palette · shared across outputs"});
        if self.last.as_ref() != Some(&roles) {
            self.last = Some(roles.clone());
            result["roles"] = roles;
        }
        Ok(result)
    }

    fn send(&mut self, method: &str) -> Value {
        self.serial += 1;
        self.pending = Some(self.serial);
        json!({"send":{"method":method,"params":{},"id":self.serial}})
    }
}

fn valid_source(value: &Value) -> bool {
    value.as_str().is_some_and(|s| {
        !s.trim().is_empty() && s.len() <= 4096 && !s.chars().any(char::is_control)
    })
}
pub fn hex(s: &str) -> bool {
    s.len() == 7 && s.starts_with('#') && s[1..].bytes().all(|b| b.is_ascii_hexdigit())
}
fn luminance(s: &str) -> f64 {
    let channel = |i| {
        let c = f64::from(u8::from_str_radix(&s[i..i + 2], 16).unwrap()) / 255.0;
        if c <= 0.04045 {
            c / 12.92
        } else {
            ((c + 0.055) / 1.055).powf(2.4)
        }
    };
    0.2126 * channel(1) + 0.7152 * channel(3) + 0.0722 * channel(5)
}
pub fn contrast(a: &str, b: &str) -> f64 {
    let (a, b) = (luminance(a), luminance(b));
    (a.max(b) + 0.05) / (a.min(b) + 0.05)
}
fn validate(snapshot: &Value) -> Option<Value> {
    let dark = snapshot["dark"].as_bool()?;
    let p = &snapshot["palette"];
    for role in [
        "primary",
        "primaryText",
        "tertiary",
        "surface",
        "surfaceText",
        "surfaceVariant",
        "surfaceContainer",
        "background",
        "outline",
    ] {
        if !hex(p[role].as_str()?) {
            return None;
        }
    }
    let surface = p["surface"].as_str()?;
    let canvas = p["background"].as_str()?;
    let tint = p["surfaceContainer"].as_str()?;
    let text = p["surfaceText"].as_str()?;
    let readable = |fg: &str| {
        [surface, canvas, tint]
            .iter()
            .all(|bg| contrast(fg, bg) >= 4.5)
    };
    if !readable(text) {
        return None;
    }
    let accent = p["primary"].as_str()?;
    let muted = p["outline"].as_str()?;
    Some(
        json!({"dark":dark,"canvas":canvas,"surface":surface,"text":text,"line":muted,
        "tint":tint,"accent":if readable(accent){accent}else{text},"muted":if readable(muted){muted}else{text}}),
    )
}

#[cfg(test)]
mod tests {
    use super::*;
    fn snapshot(id: u64, source: &str) -> Value {
        json!({"id":id,"result":{"source":source,"dark":false,"palette":{
            "primary":"#684466","primaryText":"#ffffff","tertiary":"#334455",
            "surface":"#fffafa","surfaceText":"#221122","surfaceVariant":"#ffdddd",
            "surfaceContainer":"#ffeeee","background":"#ffffff","outline":"#888888"}}})
    }
    #[test]
    fn applied_only_latest_source_and_valid_changes() {
        let mut feed = Feed::default();
        assert_eq!(
            feed.step("connect", Value::Null).unwrap()["send"]["method"],
            "subscribe"
        );
        let mut frame = |v| feed.step("frame", v).unwrap();
        assert_eq!(
            frame(json!({"id":1,"result":{"subscribed":true}}))["send"]["method"],
            "theme.current"
        );
        for ev in ["skwd.wall.applied", "preview", "lockscreen", "cancel"] {
            assert!(frame(json!({"event":ev})).is_null());
        }
        let event = |ok| json!({"event":"skwd.wall.theme_done","data":{"source":"image","ok":ok}});
        for _ in 0..100 {
            assert_eq!(frame(event(true))["defer"], true);
        }
        assert!(frame(snapshot(2, "old")).is_null());
        assert_eq!(feed.step("fetch", Value::Null).unwrap()["send"]["id"], 3);
        assert!(feed.step("frame", snapshot(3, "old")).unwrap()["roles"].is_null());
        for i in 4..=104 {
            feed.step("frame", event(true)).unwrap();
            feed.step("fetch", Value::Null).unwrap();
            let mut reply = snapshot(i, "image");
            if i == 6 {
                reply["result"]["palette"]["primary"] = json!("#112233");
            }
            if i > 6 {
                reply["result"]["palette"]["surfaceText"] =
                    json!(if i % 2 == 0 { "invalid" } else { "#fffafa" });
            }
            let changed = feed.step("frame", reply).unwrap()["roles"].is_object();
            assert_eq!(changed, i == 4 || i == 6);
        }
        assert_eq!(feed.step("frame", event(false)).unwrap()["stop"], true);
        assert_eq!(feed.last.unwrap()["accent"], "#112233");
    }
}
