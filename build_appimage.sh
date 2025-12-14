#!/bin/bash
set -e

VERSION=$(git describe --tags --always)
ARCH=$(uname -m)

# Create AppDir
mkdir -p PassManager.AppDir/usr/bin
mkdir -p PassManager.AppDir/usr/share/applications
mkdir -p PassManager.AppDir/usr/share/icons

# Build if needed
if [ ! -f "build/passmanager" ]; then
    echo "Building PassManager..."
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j$(nproc)
fi

# Copy application
cp build/passmanager PassManager.AppDir/usr/bin/

if [ ! -f "packaging/passmanager.desktop" ]; then
    echo "Creating temporary desktop file"
    cat > PassManager.AppDir/usr/share/applications/passmanager.desktop <<EOF
[Desktop Entry]
Type=Application
Name=PassManager
Exec=passmanager
Icon=passmanager
Categories=Utility;Security;
EOF
else
    cp packaging/passmanager.desktop PassManager.AppDir/usr/share/applications/
fi

# Dummy icon
if [ ! -f "packaging/passmanager.png" ]; then
    touch PassManager.AppDir/usr/share/icons/passmanager.png 
else
    cp packaging/passmanager.png PassManager.AppDir/usr/share/icons/
fi

# Download and run linuxdeploy
if [ ! -f "linuxdeploy-$ARCH.AppImage" ]; then
    wget https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-"$ARCH".AppImage
    chmod +x linuxdeploy-"$ARCH".AppImage
fi

# Create AppImage
./linuxdeploy-"$ARCH".AppImage --appdir PassManager.AppDir \
    --output appimage \
    --create-desktop-file \
    --icon-file PassManager.AppDir/usr/share/icons/passmanager.png \
    --executable PassManager.AppDir/usr/bin/passmanager \
    -u "gh-releases-zsync|passmanager|passmanager|latest|PassManager-*-x86_64.AppImage.zsync"

# Rename with version
mv PassManager-*.AppImage PassManager-$VERSION-"$ARCH".AppImage
echo "AppImage created: PassManager-$VERSION-$ARCH.AppImage"
