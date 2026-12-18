FROM debian:13-slim
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential cmake ninja-build pkg-config git python3 openssl ca-certificates gitleaks \
    qt6-base-dev qt6-declarative-dev qt6-declarative-dev-tools qt6-qmllint-plugins qt6-qpa-plugins qt6-wayland \
    qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-templates \
    qml6-module-qtquick-window qml6-module-qtquick-layouts qml6-module-qtqml-workerscript \
    qml6-module-qtqml qml6-module-qtqml-models qml6-module-qttest fonts-dejavu-core \
    libkf6globalaccel-dev libglib2.0-dev libpulse-dev libwayland-dev libwayland-bin \
    plasma-wayland-protocols liblayershellqtinterface-dev layer-shell-qt libdbusmenu-lxqt-dev \
    dbus dbus-daemon systemd pulseaudio pulseaudio-utils vlc-bin vlc-plugin-base \
    kwin-wayland kwin-common kglobalacceld libgl1-mesa-dri libegl-mesa0 xkb-data \
    && rm -rf /var/lib/apt/lists/*
# Virtual outputs need no realtime scheduling. Drop Debian's file capability
# in this image so the normal unprivileged Docker bounding set is sufficient.
RUN if [ -n "$(getcap /usr/bin/kwin_wayland)" ]; then setcap -r /usr/bin/kwin_wayland; fi
RUN useradd -m -u 12000 tester
ENV LANG=C.UTF-8 PATH="/opt/rust/bin:${PATH}" CARGO_NET_OFFLINE=true HOME=/home/tester CARGO_HOME=/home/tester/.cargo
USER tester
WORKDIR /home/tester
