//! User motion preferences. Reduced motion remains a separate top-level legacy switch.
use serde::{Deserialize, Serialize};

#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default, deny_unknown_fields)]
pub struct Motion {
    pub duration: u16,
    pub intensity: u8,
    pub easing: String,
    pub quality: String,
    pub panels: bool,
    pub indicators: bool,
    pub dock: bool,
    pub controls: bool,
    pub colors: bool,
}
impl Default for Motion {
    fn default() -> Self {
        Self {
            duration: 155,
            intensity: 65,
            easing: "smooth".into(),
            quality: "balanced".into(),
            panels: true,
            indicators: true,
            dock: true,
            controls: true,
            colors: true,
        }
    }
}
impl Motion {
    pub fn validate(&self) -> Result<(), &'static str> {
        if !(60..=600).contains(&self.duration)
            || self.intensity > 100
            || !matches!(self.easing.as_str(), "smooth" | "spring" | "linear")
            || !matches!(self.quality.as_str(), "efficient" | "balanced" | "full")
        {
            return Err("Unsupported animation settings");
        }
        Ok(())
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn duration_intensity_and_modes_are_bounded() {
        for (duration, intensity, valid) in [
            (59, 50, false),
            (60, 0, true),
            (600, 100, true),
            (601, 1, false),
            (300, 101, false),
        ] {
            assert_eq!(
                Motion {
                    duration,
                    intensity,
                    ..Default::default()
                }
                .validate()
                .is_ok(),
                valid
            );
        }
        for quality in ["efficient", "balanced", "full", "invalid"] {
            assert_eq!(
                Motion {
                    quality: quality.into(),
                    ..Default::default()
                }
                .validate()
                .is_ok(),
                quality != "invalid"
            );
        }
    }
}
