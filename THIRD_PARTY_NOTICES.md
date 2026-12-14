# Third-party review

This preview includes no vendored reference code, fonts, icon sets, shaders, wallpapers or binaries. It builds against Qt 6 and LayerShellQt with optional dbusmenu-lxqt. Rust dependencies include libc, serde, serde_json and toml. See [Cargo.lock](Cargo.lock) for exact crate resolutions. The [research manifest](docs/PROVENANCE.md) links the inspected originals. It is not a software bill of materials.

Casandra's distribution license is undecided. Prefer original components. The original Caelestia projects carry GPL v3 text, the KDE port specifies GPL-3.0-or-later, and Noctalia and SKWD have MIT root notices. Review SKWD's separate licensing guidance. No root license was found for Dynamic Desktops at the reviewed revision. Use its installed interface only.

The KDE port lists dotfiles and a separate icon set as submodules. Its pinned dotfiles commit differs from the independent branch snapshot. Neither the icon set nor the submodule contents are cleared for reuse. No permission to reuse an asset follows from the enclosing repository label.

Before importing anything, inspect the exact files, submodules, build scripts, transitive dependencies and asset terms. Check Qt module selection, Quickshell's [license](https://github.com/quickshell-mirror/quickshell/blob/master/LICENSE) and bundled exceptions at the selected release, CXX-Qt and each Rust crate. Record attribution, source availability, modifications and redistribution obligations. Resolve any GPL compatibility and corresponding-source requirements before adoption. Block packaging until license choice, notices, inventory and scans agree.
