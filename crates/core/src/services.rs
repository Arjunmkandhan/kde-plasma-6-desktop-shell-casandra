//! Per-provider preferences. The original three-tab profiles keep their order.
use serde::{Deserialize, Serialize};
#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default, deny_unknown_fields)]
pub struct Services {
    pub disabled: Vec<String>,
    pub remote_art: bool,
    pub lyrics: bool,
    pub mascot: bool,
    pub spectrum: String,
    pub history: bool,
    pub retention: u32,
    pub interval: u32,
    pub sensors: bool,
    pub gpu: bool,
    pub favorites: Vec<String>,
}
impl Default for Services {
    fn default() -> Self {
        Self {
            disabled: vec![],
            remote_art: false,
            lyrics: false,
            mascot: true,
            spectrum: "off".into(),
            history: false,
            retention: 30,
            interval: 2,
            sensors: false,
            gpu: false,
            favorites: vec![],
        }
    }
}
pub const PROVIDERS: [&str; 10] = [
    "art",
    "audio",
    "network",
    "bluetooth",
    "display",
    "power",
    "privacy",
    "metrics",
    "notifications",
    "launcher",
];
impl Services {
    pub fn validate(&self) -> Result<(), &'static str> {
        if !matches!(self.spectrum.as_str(), "off" | "linear" | "circle" | "wave")
            || !(1..=10).contains(&self.interval)
            || !(1..=1440).contains(&self.retention)
            || self
                .disabled
                .iter()
                .enumerate()
                .any(|(i, id)| !PROVIDERS.contains(&id.as_str()) || self.disabled[..i].contains(id))
            || self.favorites.len() > 50
            || self.favorites.iter().enumerate().any(|(i, id)| {
                id.is_empty()
                    || id.len() > 192
                    || self.favorites[..i].contains(id)
                    || !id
                        .bytes()
                        .all(|c| c.is_ascii_alphanumeric() || b"._-+".contains(&c))
            })
        {
            return Err("Invalid service preferences");
        }
        Ok(())
    }
}
/// Hann-windowed 512-sample mono spectrum. Keep no PCM between frames.
fn analyze(samples: &[i16; 512], wave: bool) -> [f32; 48] {
    let mut out = [0.; 48];
    if wave {
        for (i, v) in out.iter_mut().enumerate() {
            *v = f32::from(samples[i * 512 / 48]) / 32768.;
        }
        return out;
    }
    use std::f32::consts::TAU;
    let mut data = [(0., 0.); 512];
    for (i, &x) in samples.iter().enumerate() {
        let j = i.reverse_bits() >> (usize::BITS - 9);
        data[j].0 = f32::from(x) * (1. - (TAU * i as f32 / 511.).cos()) / 65536.;
    }
    for shift in 1..=9 {
        let n = 1 << shift;
        for pair in data.chunks_exact_mut(n) {
            for i in 0..n / 2 {
                let (s, c) = (-TAU * i as f32 / n as f32).sin_cos();
                let (a, b) = pair[i + n / 2];
                let (x, y) = (a * c - b * s, b * c + a * s);
                let (u, v) = pair[i];
                pair[i] = (u + x, v + y);
                pair[i + n / 2] = (u - x, v - y);
            }
        }
    }
    for (i, &(x, y)) in data.iter().enumerate().take(256).skip(1) {
        let bin = (((i - 1) as f32 / 255.).sqrt() * 48.) as usize;
        out[bin] = out[bin].max((x.hypot(y) / 128.).sqrt().min(1.));
    }
    out
}
/// # Safety
/// Input is 512 signed native-endian samples and output is 48 writable floats.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn casandra_analyze(
    input: *const [i16; 512],
    output: *mut [f32; 48],
    wave: bool,
) {
    // SAFETY: host supplies non-overlapping fixed arrays for this call.
    unsafe {
        *output = analyze(&*input, wave);
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn settings_and_real_spectrum() {
        let mut prefs = Services::default();
        assert_eq!(prefs.spectrum, "off");
        assert!(!prefs.remote_art && !prefs.history && !prefs.gpu);
        prefs.disabled.push("unknown".into());
        assert!(prefs.validate().is_err());
        assert_eq!(analyze(&[0; 512], false), [0.; 48]);
        let signal = std::array::from_fn(|i| {
            (28000. * (std::f32::consts::TAU * i as f32 / 16.).sin()) as i16
        });
        let bands = analyze(&signal, false);
        assert!(bands[16] > 0.8 && bands[0] < 0.01);
        assert!(analyze(&signal, true).iter().any(|x| *x < 0.));
    }
}
