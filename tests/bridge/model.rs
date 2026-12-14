// Fixed-size local experiment only. The child inherits anonymous pipes.
use std::time::{SystemTime, UNIX_EPOCH};
#[unsafe(no_mangle)]
pub extern "C" fn clock_sample(sequence: u64) -> u64 {
    let now = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default();
    (sequence << 32) | (now.as_secs() & 0xffff_ffff)
}
#[cfg(not(embedded))]
fn main() -> std::io::Result<()> {
    use std::io::{Read, Write};
    let mut buf = [0; 8];
    let mut input = std::io::stdin().lock();
    let mut output = std::io::stdout().lock();
    while input.read_exact(&mut buf).is_ok() {
        output.write_all(&clock_sample(u64::from_ne_bytes(buf)).to_ne_bytes())?;
        output.flush()?;
    }
    Ok(())
}
