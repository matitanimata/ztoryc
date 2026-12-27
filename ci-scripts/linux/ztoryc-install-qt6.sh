#!/bin/bash
# Qt 6 for the Linux build: Ubuntu 22.04 only has 6.2, too old for us.
# Installs into thirdparty/qt and exports the paths to the next CI steps.
set -euo pipefail
VERSION=6.10.2
sudo apt-get install -y libxkbcommon-dev libxkbcommon-x11-0 libxcb-cursor0 \
  libxcb-icccm4 libxcb-image0 libxcb-keysyms1 libxcb-render-util0 \
  libxcb-shape0 libxcb-xinerama0 libxcb-xkb1 libpulse0 libva2 libva-drm2 \
  libva-x11-2 libvdpau1 libgl-dev
python3 -m venv "$HOME/aqt"
"$HOME/aqt/bin/pip" install -q aqtinstall==3.3.0
"$HOME/aqt/bin/python" -m aqt install-qt linux desktop $VERSION linux_gcc_64 \
  -m qt5compat qtmultimedia qtserialport -O "$PWD/thirdparty/qt"
QT_ROOT_DIR="$PWD/thirdparty/qt/$VERSION/gcc_64"
test -x "$QT_ROOT_DIR/bin/qmake"
if [ -n "${GITHUB_ENV:-}" ]; then
  echo "QT_ROOT_DIR=$QT_ROOT_DIR" >> "$GITHUB_ENV"
  echo "CMAKE_PREFIX_PATH=$QT_ROOT_DIR" >> "$GITHUB_ENV"
fi
