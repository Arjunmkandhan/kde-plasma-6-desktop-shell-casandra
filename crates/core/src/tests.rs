use super::{config::*, registry::*, *};
use std::fs;

#[test]
fn dependency_cycles_missing_services_and_duplicate_ids_fail() {
    for specs in [
        vec![("a", &["a"][..])],
        vec![("a", &["b"][..]), ("b", &["a"][..])],
        vec![("a", &["missing"][..])],
        vec![("a", &[][..]), ("a", &[][..])],
    ] {
        assert!(resolve(&specs, &["a"]).is_err());
    }
}

#[test]
fn consumers_share_one_source_and_release_it() {
    let mut model = Registry::default();
    let mut c = Config::default();
    model.update(&c).unwrap();
    assert_eq!(model.leases("time"), 2);
    let rev = model.revision;
    c.disabled = vec!["clock".into()];
    model.update(&c).unwrap();
    assert_eq!(model.leases("time"), 1);
    assert!(!model.accepts(rev));
    c.disabled.push("date".into());
    model.update(&c).unwrap();
    assert_eq!(model.leases("time"), 0);
}

#[test]
fn malformed_and_future_config_cannot_be_overwritten() {
    let d = std::env::temp_dir().join(format!("casandra-test-{}", std::process::id()));
    fs::create_dir(&d).unwrap();
    let p = d.join("config.toml");
    let first = Config::default();
    save(&p, &first, None).unwrap();
    let good = fs::read_to_string(&p).unwrap();
    for text in ["bad =", "version = 29", "version = 1\nedge='diagonal'"] {
        fs::write(&p, text).unwrap();
        assert!(load(&p).is_err());
        let mut core = Core::default();
        let init = core
            .dispatch(Request::Init {
                path: p.clone(),
                safe: false,
            })
            .unwrap();
        assert_eq!(init["readOnly"], true);
        assert_eq!(init["tray"], false);
        assert!(
            core.dispatch(Request::Preview {
                config: first.clone(),
                revision: 1
            })
            .is_err()
        );
        assert_eq!(
            core.dispatch(Request::Defaults).unwrap()["defaults"]["disabled"],
            json!(["tray"])
        );
        assert!(save(&p, &first, Some(&good)).is_err());
        assert_eq!(fs::read_to_string(&p).unwrap(), text);
    }
    fs::write(&p, "version = 0\nposition = 'bottom'").unwrap();
    let (migrated, source) = load(&p).unwrap();
    assert_eq!(migrated.edge, "bottom");
    // Interrupt a migration before the temporary file can be committed.
    let tmp = p.with_extension(format!("tmp-{}", std::process::id()));
    fs::write(&tmp, "partial").unwrap();
    assert!(save(&p, &migrated, source.as_deref()).is_err());
    assert_eq!(fs::read_to_string(&p).unwrap(), source.as_deref().unwrap());
    fs::remove_file(tmp).unwrap();
    save(&p, &migrated, source.as_deref()).unwrap();
    assert!(
        fs::read_to_string(p.with_extension("bak"))
            .unwrap()
            .contains("position")
    );
    assert_eq!(load(&p).unwrap().0, migrated);
    fs::remove_dir_all(d).unwrap();
}
#[test]
fn reject_unknown_actions_and_unexpected_arguments() {
    assert!(validate_action("settings.open").is_ok());
    assert!(validate_action("settings.open extra").is_err());
    assert!(validate_action("workspaces.remove").is_err());
}

#[test]
fn ticks_are_aligned_and_never_spin() {
    assert_eq!(casandra_tick(59999, false), 1);
    assert_eq!(casandra_tick(60000, false), 60000);
    assert_eq!(casandra_tick(1200, true), 800);
}
#[test]
fn stale_changes_and_invalid_layout_cannot_mutate_state() {
    let mut core = Core::default();
    let mut c = Config::default();
    core.dispatch(Request::Init {
        path: "/unused/config.toml".into(),
        safe: true,
    })
    .unwrap();
    c.center.push("tray".into());
    assert!(
        core.dispatch(Request::Preview {
            config: c,
            revision: 1
        })
        .is_err()
    );
    assert!(
        core.dispatch(Request::Preview {
            config: Config::default(),
            revision: 0
        })
        .is_err()
    );
    assert!(
        core.dispatch(Request::Save {
            config: Config::default(),
            revision: 1
        })
        .is_err()
    );
    assert_eq!(core.saved, core.current);
}

#[test]
fn isolated_replacement_and_event_burst() {
    let specs = [("display", &["source"][..]), ("source", &[][..])];
    let start = std::time::Instant::now();
    for _ in 0..1000 {
        let consumers = resolve(&specs, &["display"; 20]).unwrap();
        assert_eq!(consumers["display"], 20);
        assert_eq!(consumers["source"], 1);
        assert!(validate_action("shell.status").is_ok());
    }
    assert!(resolve(&specs, &[]).unwrap().is_empty());
    let replacement = [("display", &["alternate"][..]), ("alternate", &[][..])];
    let changed = resolve(&replacement, &["display"]).unwrap();
    assert!(!changed.contains_key("source"));
    eprintln!("1000 registry + action iterations: {:?}", start.elapsed());
}
#[test]
fn repeated_saves_survive_cancellation_and_leftover_temporary_files() {
    use std::os::unix::fs::PermissionsExt;
    let dir = std::env::temp_dir().join(format!("casandra-save-test-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    let p = dir.join("config.toml");
    let mut expected = None;
    let start = std::time::Instant::now();
    for n in 0..100 {
        let cfg = Config {
            seconds: n % 2 == 0,
            ..Default::default()
        };
        expected = Some(save(&p, &cfg, expected.as_deref()).unwrap());
        assert_eq!(load(&p).unwrap().0, cfg);
    }
    eprintln!("100 saves + reloads: {:?}", start.elapsed());
    assert_eq!(
        fs::metadata(&p).unwrap().permissions().mode() & 0o777,
        0o600
    );
    fs::write(dir.join("config.tmp-interrupted"), "invalid").unwrap();
    assert_eq!(load(&p).unwrap().1, expected);
    fs::write(&p, "version = 1\nseconds = true").unwrap();
    assert!(save(&p, &Config::default(), expected.as_deref()).is_err());
    assert!(load(&p).unwrap().0.seconds);
    fs::remove_dir_all(dir).unwrap();
}
#[test]
fn hour_of_minute_ticks_without_polling() {
    let mut now = 0;
    for tick in 1..=60 {
        now += i64::from(casandra_tick(now, false));
        assert_eq!(now, tick * 60_000);
    }
}

#[test]
fn incompatible_or_broken_manifests_are_rejected_even_when_disabled() {
    validate(MODULES).unwrap();
    for broken in [
        Manifest {
            api: 2,
            ..MODULES[0]
        },
        Manifest {
            id: "bad id",
            ..MODULES[0]
        },
        Manifest {
            requires: &["absent"],
            ..MODULES[0]
        },
        Manifest {
            requires: &["time", "time"],
            ..MODULES[1]
        },
    ] {
        assert!(validate(&[broken]).is_err());
    }
}

#[test]
fn legacy_layout_is_preserved_and_new_modules_start_disabled() {
    let dir = std::env::temp_dir().join(format!("casandra-upgrade-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    let path = dir.join("config.toml");
    let legacy = "version = 1\nstart = ['tray']\ncenter = ['clock','session']\nend = ['date']\ndisabled = ['session']";
    fs::write(&path, legacy).unwrap();
    let (mut config, raw) = load(&path).unwrap();
    assert_eq!(config.version, 2);
    assert_eq!(config.disabled, ["session", "workspaces", "dock"]);
    assert_eq!(config.center, ["clock", "session"]);
    assert!(config.shortcuts.is_empty() && !config.window_access);
    assert_eq!(fs::read_to_string(&path).unwrap(), legacy);
    config
        .shortcuts
        .insert("settings.open".into(), vec!["Meta+Ctrl+F9".into()]);
    save(&path, &config, raw.as_deref()).unwrap();
    assert_eq!(
        fs::read_to_string(path.with_extension("bak")).unwrap(),
        legacy
    );
    assert_eq!(load(&path).unwrap().0, config);
    config
        .shortcuts
        .insert("shell.disable".into(), vec!["Alt+F12".into()]);
    assert!(config.validate().is_err());
    config.shortcuts.clear();
    config.pins = vec!["../../bin/sh".into()];
    assert!(config.validate().is_err());
    config.pins = vec!["app".into(), "app".into()];
    assert!(config.validate().is_err());
    fs::remove_dir_all(dir).unwrap();
}

#[test]
fn phase_three_preferences_round_trip_and_recovery_blocks_providers() {
    let dir = std::env::temp_dir().join(format!("casandra-appearance-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    let path = dir.join("config.toml");
    let mut cfg: Config = toml::from_str("version=2").unwrap();
    assert!(!cfg.follow_wallpaper && cfg.shortcuts.is_empty());
    assert_eq!(cfg.picker, picker::Mode::Auto);
    cfg.picker = picker::Mode::Local;
    cfg.motion.quality = "full".into();
    cfg.design.accents.insert("clock".into(), "#685555".into());
    cfg.icon_overrides
        .insert("org.kde.dolphin".into(), "folder".into());
    cfg.follow_wallpaper = true;
    cfg.shortcuts
        .insert("wallpaper.open".into(), vec!["Meta+F8".into()]);
    save(&path, &cfg, None).unwrap();
    assert_eq!(load(&path).unwrap().0, cfg);
    cfg.picker = picker::Mode::Off;
    assert!(cfg.validate().is_err());
    cfg.shortcuts.clear();
    cfg.validate().unwrap();
    for bad in [
        "../icon.svg",
        "https://example.invalid/icon.png",
        "file:///tmp/image",
        "",
    ] {
        cfg.icon_overrides
            .insert("org.kde.dolphin".into(), bad.into());
        assert!(cfg.validate().is_err());
    }
    let mut core = Core::default();
    core.dispatch(Request::Init { path, safe: true }).unwrap();
    assert!(
        core.dispatch(Request::Picker {
            id: "wallpaper.open".into(),
            profile: None
        })
        .is_err()
    );
    assert!(
        core.dispatch(Request::Palette {
            kind: "connect".into(),
            frame: None
        })
        .is_err()
    );
    fs::remove_dir_all(dir).unwrap();
}

#[test]
fn recovery_never_activates_saved_widget_or_launcher_grants() {
    let d = std::env::temp_dir().join(format!("casandra-studio-{}", std::process::id()));
    fs::create_dir(&d).unwrap();
    let p = d.join("config.toml");
    let mut c = Config::default();
    c.studio.visible = true;
    c.studio.search.enabled.push("developer".into());
    c.studio.search.commands.push(search::Entry {
        name: "Lab".into(),
        value: "ssh trusted-host".into(),
    });
    let manifest = r#"{"id":"widget.local","title":"Local","api":1,"version":1,"kind":"label","text":"private caption","permissions":[]}"#;
    c.studio.packages.push(extensions::Package {
        manifest: extensions::parse(manifest).unwrap(),
        enabled: true,
    });
    let first = save(&p, &c, None).unwrap();
    let mut core = Core::default();
    let snapshot = core
        .dispatch(Request::Init {
            path: p.clone(),
            safe: true,
        })
        .unwrap();
    assert_eq!(snapshot["config"]["studio"]["packages"], json!([]));
    assert_eq!(snapshot["config"]["studio"]["search"]["enabled"], json!([]));
    assert!(
        core.dispatch(Request::Manifest {
            document: manifest.into()
        })
        .is_err()
    );
    assert_eq!(load(&p).unwrap().0.studio, c.studio);
    c.studio.selected = "Study".into();
    save(&p, &c, Some(&first)).unwrap();
    let backup = fs::read_to_string(p.with_extension("bak")).unwrap();
    for text in ["[studio", "private caption", "trusted-host"] {
        assert!(!backup.contains(text));
    }
    fs::remove_dir_all(d).unwrap();
}
