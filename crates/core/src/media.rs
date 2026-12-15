//! MPRIS policy. Qt translates typed D-Bus values and executes only an approved call.
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};
#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default, deny_unknown_fields)]
pub struct Media {
    pub enabled: bool,
    pub preferred: String,
}
impl Default for Media {
    fn default() -> Self {
        Self {
            enabled: true,
            preferred: String::new(),
        }
    }
}
impl Media {
    pub fn validate(&self) -> Result<(), &'static str> {
        let id = &self.preferred;
        if id.is_empty()
            || (id.starts_with("org.mpris.MediaPlayer2.")
                && id.len() <= 255
                && id.split('.').all(|part| {
                    !part.is_empty()
                        && !part.as_bytes()[0].is_ascii_digit()
                        && part
                            .bytes()
                            .all(|c| c.is_ascii_alphanumeric() || b"_-".contains(&c))
                }))
        {
            Ok(())
        } else {
            Err("Choose a valid MPRIS player")
        }
    }
}
pub fn plan(player: &Value, action: &str, value: Option<f64>) -> Result<Value, &'static str> {
    let unsupported = "Player does not support that action";
    if player["CanControl"] != true {
        return Err(unsupported);
    }
    let playing = player["PlaybackStatus"] == "Playing";
    let v = value.filter(|n| n.is_finite());
    Ok(match action {
        "play_pause" if playing && player["CanPause"] == true => json!({"method":"Pause"}),
        "play_pause" if !playing && player["CanPlay"] == true => json!({"method":"Play"}),
        "previous" if player["CanGoPrevious"] == true => json!({"method":"Previous"}),
        "next" if player["CanGoNext"] == true => json!({"method":"Next"}),
        "seek" if player["CanSeek"] == true => {
            let id = player["track"]
                .as_str()
                .filter(|s| s.starts_with('/') && *s != "/org/mpris/MediaPlayer2/TrackList/NoTrack")
                .ok_or(unsupported)?;
            let length = player["length"]
                .as_i64()
                .filter(|l| *l > 0)
                .ok_or(unsupported)?;
            let ratio = v.filter(|r| (0.0..=1.0).contains(r)).ok_or(unsupported)?;
            json!({"method":"SetPosition","track":id,"position":((length as f64 *ratio) as i64).min(length-1)})
        }
        "shuffle" if player["Shuffle"].is_boolean() => {
            json!({"property":"Shuffle","value":player["Shuffle"]!=true})
        }
        "repeat" => json!({"property":"LoopStatus","value":match player["LoopStatus"].as_str(){
            Some("None")=>"Playlist",Some("Playlist")=>"Track",Some("Track")=>"None",_=>return Err(unsupported)}}),
        "volume" if player["Volume"].is_number() => {
            json!({"property":"Volume","value":v.filter(|r|(0.0..=1.0).contains(r)).ok_or(unsupported)?})
        }
        _ => return Err(unsupported),
    })
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn seek_is_track_scoped_and_capability_gated() {
        let mut p = json!({"CanControl":true,"CanSeek":true,"length":3000000,"track":"/track/1"});
        assert_eq!(plan(&p, "seek", Some(0.5)).unwrap()["position"], 1500000);
        for action in ["play_pause", "next", "shuffle", "repeat", "volume", "Quit"] {
            assert!(plan(&p, action, None).is_err());
        }
        p["track"] = json!("/org/mpris/MediaPlayer2/TrackList/NoTrack");
        assert!(plan(&p, "seek", Some(0.5)).is_err());
        p["CanControl"] = json!(false);
        p["CanPause"] = json!(true);
        assert!(plan(&p, "play_pause", None).is_err());
    }
}
