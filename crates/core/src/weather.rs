//! Explicit, manually chosen coordinates. A disabled profile has no location.
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};

#[derive(Clone, Default, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default, deny_unknown_fields)]
pub struct Weather {
    pub enabled: bool,
    pub label: String,
    pub latitude: String,
    pub longitude: String,
}
impl Weather {
    pub fn validate(&self) -> Result<(), &'static str> {
        if !self.enabled {
            return if self == &Self::default() {
                Ok(())
            } else {
                Err("Clear location when disabling weather")
            };
        }
        if self.label.len() > 80 || self.label.chars().any(char::is_control) {
            return Err("Invalid location label");
        }
        for (value, max) in [(&self.latitude, 90.), (&self.longitude, 180.)] {
            if value.len() > 20
                || !value
                    .parse::<f64>()
                    .is_ok_and(|n| n.is_finite() && n.abs() <= max)
            {
                return Err("Enter latitude from −90 to 90 and longitude from −180 to 180");
            }
        }
        Ok(())
    }
}
pub fn parse(body: Value) -> Result<Value, &'static str> {
    let v = &body["current"];
    let u = &body["current_units"];
    let bad = "Unexpected weather response";
    if u["temperature_2m"] != "°C" || u["wind_speed_10m"] != "km/h" || u["time"] != "unixtime" {
        return Err(bad);
    }
    let temp = v["temperature_2m"]
        .as_f64()
        .filter(|t| (-120.0..=80.0).contains(t))
        .ok_or(bad)?;
    let wind = v["wind_speed_10m"]
        .as_f64()
        .filter(|w| (0.0..=600.0).contains(w))
        .ok_or(bad)?;
    let time = v["time"].as_i64().filter(|&t| t > 0).ok_or(bad)?;
    let condition = match v["weather_code"].as_i64().ok_or(bad)? {
        0 => "Clear",
        1 => "Mostly clear",
        2 => "Partly cloudy",
        3 => "Overcast",
        45 | 48 => "Fog",
        51 | 53 | 55 => "Drizzle",
        56 | 57 => "Freezing drizzle",
        61 | 63 | 65 => "Rain",
        66 | 67 => "Freezing rain",
        71 | 73 | 75 | 77 => "Snow",
        80..=82 => "Rain showers",
        85 | 86 => "Snow showers",
        95 => "Thunderstorm",
        96 | 99 => "Thunderstorm with hail",
        _ => return Err(bad),
    };
    Ok(json!({"temperature":temp,"wind":wind,"time":time,"condition":condition}))
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn no_implicit_location_and_no_nonfinite_coordinates() {
        let mut w = Weather::default();
        assert!(!w.enabled);
        w.enabled = true;
        w.longitude = "0".into();
        for s in ["", "NaN", "-91", "0&token=1"] {
            w.latitude = s.into();
            assert!(w.validate().is_err());
        }
        w.latitude = "90".into();
        w.validate().unwrap();
        w.enabled = false;
        assert!(w.validate().is_err());
    }
}
