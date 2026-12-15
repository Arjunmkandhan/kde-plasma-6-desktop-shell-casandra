//! A KWin position is a display index. Only IDs survive reordering.
use serde::{Deserialize, Serialize};
use std::collections::HashSet;

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Desk {
    pub index: i32,
    pub id: String,
    pub name: String,
}
#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Snapshot {
    pub desks: Vec<Desk>,
    pub current: String,
}
impl Snapshot {
    pub fn checked(mut self) -> Result<Self, &'static str> {
        self.desks.sort_unstable_by_key(|d| d.index);
        let mut seen = HashSet::new();
        if self.desks.len() > 25
            || self.desks.iter().enumerate().any(|(i, d)| {
                d.index != i as i32 || d.id.is_empty() || d.id.len() > 128 || !seen.insert(&d.id)
            })
            || !seen.contains(&self.current)
        {
            return Err("Inconsistent KWin snapshot");
        }
        Ok(self)
    }
    fn ids(&self) -> Vec<&str> {
        self.desks.iter().map(|d| d.id.as_str()).collect()
    }
    pub fn verify(&self, after: &Self, operation: &str, target: &str) -> bool {
        let mut ids = self.ids();
        let Some(i) = ids.iter().position(|id| *id == self.current) else {
            return false;
        };
        let actual = after.ids();
        let now = after.current.as_str();
        match operation {
            "switch" => actual == ids && now == target,
            "DynamicDesktopsCreate" => {
                actual.len() == ids.len() + 1
                    && actual.starts_with(&ids)
                    && actual.last() == Some(&now)
            }
            "DynamicDesktopsRemove" if ids.len() > 1 && self.current == target => {
                ids.remove(i);
                actual == ids && now == ids[i.saturating_sub(1)]
            }
            "DynamicDesktopsPrevious" => {
                actual == ids && now == ids[(i + ids.len() - 1) % ids.len()]
            }
            "DynamicDesktopsNext" => actual == ids && now == ids[(i + 1) % ids.len()],
            _ => false,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn make(n: usize, i: usize) -> Snapshot {
        Snapshot {
            desks: (0..n)
                .map(|j| Desk {
                    index: j as i32,
                    id: format!("id{j}"),
                    name: format!("Desk {j}"),
                })
                .collect(),
            current: format!("id{i}"),
        }
    }
    #[test]
    fn stale_or_ambiguous_changes_never_pass() {
        let a = make(3, 2);
        assert!(a.verify(&make(2, 1), "DynamicDesktopsRemove", "id2"));
        assert!(!a.verify(&make(2, 1), "DynamicDesktopsRemove", "id1"));
        assert!(!a.verify(&make(2, 0), "DynamicDesktopsRemove", "id2"));
        assert!(!a.verify(&make(5, 4), "DynamicDesktopsCreate", ""));
        assert!(a.verify(&make(4, 3), "DynamicDesktopsCreate", ""));
        assert!(!make(1, 0).verify(&make(1, 0), "DynamicDesktopsRemove", "id0"));
        for i in 0..3 {
            let old = make(3, i);
            let mut new = make(3, i.saturating_sub(1));
            new.desks.remove(i);
            if i == 0 {
                new.current = "id1".into()
            }
            assert!(old.verify(&new, "DynamicDesktopsRemove", &old.current));
        }
    }
    #[test]
    fn validate_reorder_rename_and_burst() {
        let mut a = make(25, 4);
        let start = std::time::Instant::now();
        for n in 0..200 {
            let mut b = make(25, n % 25);
            b.desks.reverse();
            b.desks[5].name = "Renamed".into();
            b = b.checked().unwrap();
            assert!(a.verify(&b, "switch", &b.current));
            a = b;
        }
        eprintln!("200 validated switches: {:?}", start.elapsed());
        a.desks[3].id = a.desks[2].id.clone();
        assert!(a.checked().is_err());
        assert!(make(0, 0).checked().is_err());
        assert!(make(26, 0).checked().is_err());
        assert!(make(2, 2).checked().is_err());
    }
}
