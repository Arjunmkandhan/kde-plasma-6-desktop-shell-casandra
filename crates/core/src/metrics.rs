//! One visible performance page. All filesystem work runs on a worker.
use serde_json::{Value, json};
use std::{
    collections::BTreeMap,
    ffi::{CString, c_char},
    fs,
    path::Path,
    sync::Mutex,
    time::Instant,
};
fn read(path: impl AsRef<Path>) -> String {
    fs::read_to_string(path).unwrap_or_default()
}
fn num(s: &str) -> Option<u64> {
    s.trim().parse().ok()
}
fn entries(p: impl AsRef<Path>) -> impl Iterator<Item = std::path::PathBuf> {
    fs::read_dir(p)
        .into_iter()
        .flatten()
        .flatten()
        .map(|e| e.path())
}
type Counts = BTreeMap<String, (u64, u64)>;
fn counters(cpu: &str, net: &str, disk: &str) -> Counts {
    let mut stats = Counts::new();
    for line in cpu.lines().filter(|l| l.starts_with("cpu")) {
        let mut fields = line.split_whitespace();
        let Some(name) = fields.next() else { continue };
        let vals: Vec<u64> = fields.take(8).filter_map(num).collect();
        if vals.len() >= 5 {
            stats.insert(name.to_owned(), (vals.iter().sum(), vals[3] + vals[4]));
        }
    }
    for line in net.lines() {
        if let Some((name, data)) = line.split_once(':') {
            let parts: Vec<_> = data.split_whitespace().collect();
            if name.trim() != "lo"
                && parts.len() >= 9
                && let (Some(rx), Some(tx)) = (num(parts[0]), num(parts[8]))
            {
                stats.insert(format!("Net · {}", name.trim()), (rx, tx));
            }
        }
    }
    for line in disk.lines() {
        let p: Vec<_> = line.split_whitespace().collect();
        if p.len() > 9
            && !p[2].starts_with("loop")
            && Path::new("/sys/block").join(p[2]).exists()
            && let (Some(r), Some(w)) = (num(p[5]), num(p[9]))
        {
            stats.insert(format!("Disk · {}", p[2]), (r * 512, w * 512));
        }
    }
    stats
}
fn change(name: &str, c: (u64, u64), old: (u64, u64), secs: f64) -> Option<String> {
    let (a, b) = (c.0.checked_sub(old.0)?, c.1.checked_sub(old.1)?);
    if name.starts_with("cpu") {
        return (a > 0 && a >= b).then(|| format!("{:.1}%", 100. * (a - b) as f64 / a as f64));
    }
    if secs <= 0. {
        return None;
    }
    let unit = if name.starts_with("Disk") {
        "read / write"
    } else {
        "down / up"
    };
    Some(format!(
        "{:.1} / {:.1} KiB/s {unit}",
        a as f64 / 1024. / secs,
        b as f64 / 1024. / secs
    ))
}
fn sample(prev: &mut Option<(Counts, Instant)>, sensors: bool, gpu: bool) -> Value {
    let mut rows = vec![];
    let mut add = |name: &str, value: String| rows.push(json!({"label":name,"detail":value}));
    let counters = counters(
        &read("/proc/stat"),
        &read("/proc/net/dev"),
        &read("/proc/diskstats"),
    );
    let now = Instant::now();
    let memory = read("/proc/meminfo");
    let mem: BTreeMap<_, _> = memory
        .lines()
        .filter_map(|line| {
            let (key, rest) = line.split_once(':')?;
            Some((key, num(rest.split_whitespace().next()?)?))
        })
        .collect();
    for (label, total, free) in [
        ("RAM", "MemTotal", "MemAvailable"),
        ("Swap", "SwapTotal", "SwapFree"),
    ] {
        if let (Some(t), Some(f)) = (mem.get(total), mem.get(free)) {
            add(
                label,
                format!("{} / {} MiB", t.saturating_sub(*f) / 1024, t / 1024),
            );
        }
    }
    // SAFETY: libc writes the full structure on success, the root path is static.
    unsafe {
        let mut st = std::mem::MaybeUninit::<libc::statvfs>::uninit();
        if libc::statvfs(c"/".as_ptr(), st.as_mut_ptr()) == 0 {
            let s = st.assume_init();
            let k = s.f_frsize as f64 / 1073741824.;
            add(
                "Root filesystem",
                format!(
                    "{:.1} GiB available of {:.1}",
                    s.f_bavail as f64 * k,
                    s.f_blocks as f64 * k
                ),
            );
        }
    }
    if let Some((last, stamp)) = prev.as_ref() {
        for (key, c) in &counters {
            if let Some(old) = last.get(key)
                && let Some(value) = change(key, *c, *old, now.duration_since(*stamp).as_secs_f64())
            {
                add(key, value);
            }
        }
    } else {
        add("CPU and traffic", "Waiting for second sample…".into());
    }
    *prev = Some((counters, now));
    if sensors {
        let mut seen = false;
        for p in entries("/sys/class/hwmon") {
            let name = read(p.join("name"));
            if !matches!(
                name.trim(),
                "coretemp" | "k10temp" | "acpitz" | "thinkpad" | "zenpower"
            ) {
                continue;
            }
            for i in 1..=32 {
                if let Some(milli) = num(&read(p.join(format!("temp{i}_input")))) {
                    let label = read(p.join(format!("temp{i}_label")));
                    add(
                        &format!("{} {}", name.trim(), label.trim()),
                        format!("{:.1} °C", milli as f64 / 1000.),
                    );
                    seen = true;
                }
            }
        }
        if !seen {
            add("CPU sensors", "Unavailable".into());
        }
    }
    if gpu {
        let mut seen = false;
        for card in entries("/sys/class/drm") {
            let Some(s) = card.file_name().and_then(|s| s.to_str()) else {
                continue;
            };
            if s.strip_prefix("card").is_none_or(|n| num(n).is_none()) {
                continue;
            }
            let dev = card.join("device");
            let mut values = vec![];
            for (field, desc, scale) in [
                ("gpu_busy_percent", "% busy", 1),
                ("mem_info_vram_used", "MiB VRAM", 1048576),
            ] {
                if read(dev.join("power/runtime_status")).trim() == "active"
                    && let Some(n) = num(&read(dev.join(field)))
                {
                    values.push(format!("{} {desc}", n / scale));
                }
            }
            if !values.is_empty() {
                seen = true;
                add(s, values.join(" · "));
            }
        }
        if !seen {
            add("Active GPU counters", "Unavailable or suspended".into());
        }
    }
    // Never read command lines or environment variables.
    let mut processes = vec![];
    for p in entries("/proc").take(8192) {
        if p.file_name()
            .and_then(|n| n.to_str())
            .is_none_or(|id| num(id).is_none())
        {
            continue;
        }
        let status = read(p.join("status"));
        if let Some(rss) = status
            .lines()
            .find_map(|l| num(l.strip_prefix("VmRSS:")?.split_whitespace().next()?))
        {
            processes.push((
                rss,
                status
                    .lines()
                    .next()
                    .unwrap_or_default()
                    .trim_start_matches("Name:")
                    .trim()
                    .to_owned(),
            ));
        }
    }
    processes.sort_unstable_by(|a, b| b.cmp(a));
    for (rss, name) in processes.into_iter().take(5) {
        add(&name, format!("{} MiB resident", rss / 1024));
    }
    Value::Array(rows)
}
#[unsafe(no_mangle)]
pub extern "C" fn casandra_metrics(reset: bool, sensors: bool, gpu: bool) -> *mut c_char {
    static PREV: Mutex<Option<(Counts, Instant)>> = Mutex::new(None);
    let result = std::panic::catch_unwind(|| {
        let mut prev = PREV.lock().unwrap_or_else(|e| e.into_inner());
        if reset {
            *prev = None;
        }
        sample(&mut prev, sensors, gpu)
    })
    .unwrap_or(Value::Null);
    CString::new(result.to_string())
        .unwrap_or_default()
        .into_raw()
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn rates_handle_resets_and_idle() {
        let c = counters("cpu0 20 0 0 80 0", " wlan0: 1024 0 0 0 0 0 0 0 2048", "");
        assert_eq!(change("cpu0", c["cpu0"], (0, 0), 1.).unwrap(), "20.0%");
        assert!(change("cpu0", (1, 0), (2, 0), 1.).is_none());
        assert_eq!(
            change("Net", c["Net · wlan0"], (0, 0), 2.).unwrap(),
            "0.5 / 1.0 KiB/s down / up"
        );
        let mut prev = None;
        assert!(sample(&mut prev, false, false).as_array().unwrap().len() > 1);
    }
}
