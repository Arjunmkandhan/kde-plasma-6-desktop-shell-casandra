//! Persist only layout and user choices. Session data is never part of a profile.
use serde::{Deserialize, Serialize};
#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default, deny_unknown_fields)]
pub struct Dashboard {
    pub enabled: bool,
    pub width: u16,
    pub height: u16,
    pub placement: String,
    pub tabs: Vec<String>,
    pub cards: Vec<String>,
    pub collapsed: Vec<String>,
}
const TABS: [&str; 3] = ["home", "media", "workspaces"];
const CARDS: [&str; 3] = ["calendar", "session", "weather"];
impl Default for Dashboard {
    fn default() -> Self {
        Self {
            enabled: true,
            width: 480,
            height: 650,
            placement: "auto".into(),
            tabs: TABS.map(String::from).into(),
            cards: CARDS.map(String::from).into(),
            collapsed: vec![],
        }
    }
}
fn unique(items: &[String], allowed: &[&str]) -> bool {
    items.len() <= allowed.len()
        && items
            .iter()
            .enumerate()
            .all(|(i, id)| allowed.contains(&id.as_str()) && !items[..i].contains(id))
}
impl Dashboard {
    pub fn validate(&self) -> Result<(), &'static str> {
        if !(360..=800).contains(&self.width)
            || !(360..=900).contains(&self.height)
            || !matches!(
                self.placement.as_str(),
                "auto" | "top" | "bottom" | "left" | "right"
            )
            || self.tabs.len() != TABS.len()
            || !unique(&self.tabs, &TABS)
            || self.cards.len() != CARDS.len()
            || !unique(&self.cards, &CARDS)
            || !unique(&self.collapsed, &CARDS)
        {
            return Err("Invalid dashboard size, placement or order");
        }
        Ok(())
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn layout_is_a_bounded_permutation() {
        let mut d = Dashboard::default();
        d.tabs.reverse();
        d.collapsed.push("weather".into());
        assert_eq!(
            serde_json::from_str::<Dashboard>(&serde_json::to_string(&d).unwrap()).unwrap(),
            d
        );
        d.validate().unwrap();
        d.width = 359;
        assert!(d.validate().is_err());
        d.width = 360;
        d.cards[1] = d.cards[0].clone();
        assert!(d.validate().is_err());
    }
}
