use super::config::Config;
use std::collections::{HashMap, HashSet};

type Specs<'a> = [(&'a str, &'a [&'a str])];
// Only compiled-in modules can participate. External extensions have no loader here.
#[derive(Clone, Copy)]
pub struct Manifest {
    pub id: &'static str,
    pub label: Option<&'static str>,
    pub api: u16,
    pub requires: &'static [&'static str],
}
const fn module(
    id: &'static str,
    label: Option<&'static str>,
    requires: &'static [&'static str],
) -> Manifest {
    Manifest {
        id,
        label,
        api: 1,
        requires,
    }
}
pub const MODULES: &[Manifest] = &[
    module("time", None, &[]),
    module("desktops", None, &[]),
    module("workspaces", Some("Workspaces"), &["desktops"]),
    module("dock", Some("Application dock"), &["desktops"]),
    module("watcher", None, &[]),
    module("session", Some("Casandra button"), &[]),
    module("date", Some("Date"), &["time"]),
    module("clock", Some("Clock"), &["time"]),
    module("tray", Some("System tray"), &["watcher"]),
];
pub fn widgets() -> impl Iterator<Item = (&'static str, &'static str)> {
    MODULES
        .iter()
        .filter_map(|m| m.label.map(|label| (m.id, label)))
}
pub fn validate(manifests: &[Manifest]) -> Result<(), &'static str> {
    let mut specs = vec![];
    let mut ids = vec![];
    for m in manifests {
        if m.api != 1
            || m.id.is_empty()
            || m.id.len() > 64
            || !m.id.bytes().all(|b| b.is_ascii_lowercase() || b == b'-')
            || m.label == Some("")
        {
            return Err("Invalid module manifest or incompatible API");
        }
        if m.requires.iter().collect::<HashSet<_>>().len() != m.requires.len() {
            return Err("Duplicate dependency");
        }
        specs.push((m.id, m.requires));
        ids.push(m.id);
    }
    resolve(&specs, &ids).map(|_| ())
}
pub fn resolve<'a>(
    specs: &Specs<'a>,
    roots: &[&'a str],
) -> Result<HashMap<&'a str, usize>, &'static str> {
    let map: HashMap<_, _> = specs.iter().copied().collect();
    if map.len() != specs.len() {
        return Err("Duplicate module ID");
    }
    fn visit<'a>(
        key: &'a str,
        map: &HashMap<&'a str, &'a [&'a str]>,
        stack: &mut HashSet<&'a str>,
        leases: &mut HashMap<&'a str, usize>,
    ) -> Result<(), &'static str> {
        if !stack.insert(key) {
            return Err("Dependency cycle");
        }
        let deps = map.get(key).ok_or("Missing module")?;
        let count = leases.entry(key).or_default();
        *count += 1;
        if *count == 1 {
            for dep in *deps {
                visit(dep, map, stack, leases)?
            }
        }
        stack.remove(key);
        Ok(())
    }
    let mut leases = HashMap::new();
    for id in roots {
        visit(id, &map, &mut HashSet::new(), &mut leases)?
    }
    Ok(leases)
}
#[derive(Default)]
pub struct Registry {
    active: HashMap<&'static str, usize>,
    pub revision: u64,
}
impl Registry {
    pub fn update(&mut self, c: &Config) -> Result<(), &'static str> {
        c.validate()?;
        let active: Vec<_> = widgets()
            .map(|(id, _)| id)
            .filter(|id| !c.disabled.iter().any(|s| s == id))
            .collect();
        let specs: Vec<_> = MODULES.iter().map(|m| (m.id, m.requires)).collect();
        self.active = resolve(&specs, &active)?;
        self.revision += 1;
        Ok(())
    }
    pub fn accepts(&self, revision: u64) -> bool {
        revision == self.revision
    }
    pub fn leases(&self, id: &str) -> usize {
        self.active.get(id).copied().unwrap_or(0)
    }
}
