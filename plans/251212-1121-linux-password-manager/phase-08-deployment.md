# Phase 8: Deployment & Distribution
**Duration**: Weeks 15-16
**Objective**: Prepare and distribute the application

## Tasks Breakdown

### Week 15: Package Creation & Distribution Setup

#### Day 1-2: Ubuntu PPA Setup
- [ ] Create Launchpad account and team (External)
- [ ] Set up PPA (Personal Package Archive) (External)
- [x] Create Debian packaging files (control, rules, copyright)
- [ ] Configure GPG signing keys
- [x] Set up automated build pipeline (GitHub Actions release.yml)

**Debian Package Structure**:
```
passmanager/
├── debian/
│   ├── control
│   ├── rules
│   ├── changelog
│   ├── copyright
│   ├── compat
│   ├── install
│   └── postinst
├── usr/
│   ├── bin/
│   ├── share/
│   │   ├── applications/
│   │   ├── doc/
│   │   ├── icons/
│   │   └── man/
│   └── lib/
```

**debian/control example**:
```
Source: passmanager
Section: utils
Priority: optional
Maintainer: PassManager Team <team@passmanager.org>
Build-Depends: debhelper-compat (=13), cmake (>=3.20), qt6-base-dev,
 libsqlcipher-dev, libsodium-dev, libsecret-1-dev, qrencode-dev,
 libzbar-dev, pkg-config
Standards-Version: 4.6.0

Package: passmanager
Architecture: any
Depends: ${shlibs:Depends}, ${misc:Depends}
Description: Secure password manager for Linux
 A secure, feature-rich password manager with TOTP support,
 encrypted storage, and system integration.
```

#### Day 3-4: Flatpak Package
- [x] Create Flatpak manifest
- [x] Set up Freedesktop runtime (Defined in manifest)
- [x] Configure permissions and portals (Defined in manifest)
- [x] Create application metadata (Desktop file exists)
- [ ] Submit to Flathub (External)

**Flatpak Manifest Example**:
```json
{
    "app-id": "org.passmanager.PassManager",
    "runtime": "org.freedesktop.Platform",
    "runtime-version": "22.08",
    "sdk": "org.freedesktop.Sdk",
    "command": "passmanager",
    "finish-args": [
        "--share=ipc",
        "--socket=x11",
        "--socket=wayland",
        "--device=dri",
        "--talk-name=org.freedesktop.secrets",
        "--filesystem=home",
        "--talk-name=org.kde.kwalletd5"
    ],
    "modules": [
        {
            "name": "sqlcipher",
            "buildsystem": "cmake-ninja",
            "sources": [
                {
                    "type": "archive",
                    "url": "https://github.com/sqlcipher/sqlcipher/archive/v4.5.3.tar.gz",
                    "sha256": "..."
                }
            ]
        },
        {
            "name": "passmanager",
            "buildsystem": "cmake-ninja",
            "sources": [
                {
                    "type": "dir",
                    "path": "."
                }
            ]
        }
    ]
}
```

#### Day 5: AppImage Creation
- [x] Install linuxdeploy toolchain (Script handles this)
- [x] Create AppImage script
- [x] Bundle all dependencies (Script handles this)
- [x] Create desktop integration (Script handles this)
- [x] Set up update mechanism (AppImageUpdate zsync)

**AppImage Build Script**:
```bash
#!/bin/bash
set -e

VERSION=$(git describe --tags)
ARCH=$(uname -m)

# Create AppDir
mkdir -p PassManager.AppDir/usr/bin
mkdir -p PassManager.AppDir/usr/share/applications
mkdir -p PassManager.AppDir/usr/share/icons

# Copy application
cp build/src/passmanager PassManager.AppDir/usr/bin/
cp packaging/passmanager.desktop PassManager.AppDir/usr/share/applications/
cp packaging/passmanager.png PassManager.AppDir/usr/share/icons/

# Download and run linuxdeploy
wget https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-"$ARCH".AppImage
chmod +x linuxdeploy-"$ARCH".AppImage

# Create AppImage
./linuxdeploy-"$ARCH".AppImage --appdir PassManager.AppDir \
    --output appimage \
    --create-desktop-file \
    --icon-file packaging/passmanager.png \
    --executable PassManager.AppDir/usr/bin/passmanager

# Rename with version
mv PassManager-"$ARCH".AppImage PassManager-$VERSION-"$ARCH".AppImage
```

### Week 16: Release Preparation & Distribution

#### Day 1-2: Website & Documentation
- [ ] Create project website
- [ ] Write user documentation
- [ ] Create API documentation
- [ ] Set up download page
- [ ] Prepare release notes

**Website Structure**:
```
website/
├── index.html          # Landing page
├── download.html       # Download options
├── docs/
│   ├── user-guide/
│   ├── installation/
│   ├── security/
│   └── api/
├── blog/
├── support/
└── contribute/
```

#### Day 3: Code Signing & Security
- [ ] Generate code signing certificates
- [ ] Sign all binaries (Script created)
- [ ] Create GPG signatures (Script created)
- [x] Set up checksums (Script created)
- [ ] Prepare security statement

**Signing Script**:
```bash
#!/bin/bash
# Sign all release files
KEY_ID="team@passmanager.org"

for file in *.tar.gz *.AppImage *.deb *.flatpak; do
    gpg --default-key $KEY_ID --detach-sign --armor $file
    sha256sum $file > ${file}.sha256
done

# Create checksums file
sha256sum *.tar.gz *.AppImage *.deb *.flatpak > SHA256SUMS
gpg --default-key $KEY_ID --clear-sign SHA256SUMS
```

#### Day 4-5: Release & Distribution
- [ ] Tag release in Git
- [ ] Build all packages
- [ ] Upload to distribution channels
- [ ] Update package repositories
- [ ] Announce release

**Release Checklist**:
```markdown
- [ ] Version number updated
- [ ] Release notes written
- [ ] All packages built successfully
- [ ] Packages signed and verified
- [ ] Documentation updated
- [ ] Website updated
- [ ] PPA uploaded
- [ ] Flathub submission created
- [ ] GitHub release created
- [ ] Security audit report attached
```

## Distribution Channels

### 1. Ubuntu PPA
```
ppa:passmanager/stable
ppa:passmanager/weekly
```

### 2. Flatpak (Flathub)
```
flatpak install flathub org.passmanager.PassManager
```

### 3. AppImage
```
Direct download from website
```

### 4. AUR (Arch Linux)
```
passmanager-git package maintained by community
```

### 5. Third-party Repositories
- Fedora Copr
- openSUSE Build Service
- Debian backports

## Build Infrastructure

### CI/CD Pipeline (GitHub Actions)
```yaml
name: Build and Release
on:
  push:
    tags: ['v*']
  pull_request:

jobs:
  build:
    strategy:
      matrix:
        os: [ubuntu-20.04, ubuntu-22.04, fedora-37, debian-11]

    steps:
      - uses: actions/checkout@v3
      - name: Install dependencies
        run: |
          sudo apt-get update
          sudo apt-get install -y qt6-base-dev libsqlcipher-dev libsodium-dev
      - name: Configure
        run: cmake -B build -DCMAKE_BUILD_TYPE=Release
      - name: Build
        run: cmake --build build -j$(nproc)
      - name: Test
        run: ctest --test-dir build --output-on-failure
      - name: Package
        run: cpack --config build/CPackConfig.cmake
      - name: Upload artifacts
        uses: actions/upload-artifact@v3
```

## Security Considerations for Deployment

### 1. Supply Chain Security
- Reproduducible builds
- Dependency pinning
- Code signing
- Transparency log

### 2. Update Security
- GPG signature verification
- Incremental updates
- Rollback protection
- Update notification system

### 3. Installation Security
- Package integrity checks
- Trusted repositories
- Sandboxing (Flatpak)
- User permission requests

## Release Process Documentation

### Version Numbering
```
Major.Minor.Patch
Major: Breaking changes
Minor: New features
Patch: Bug fixes
```

### Release Cadence
- Stable releases: Every 3 months
- Patch releases: As needed
- Beta releases: Between stable releases

### Communication Channels
- Website announcement
- GitHub release notes
- Mailing list
- Social media
- Linux distribution news

## Metrics & Analytics

### Download Tracking
- Package manager statistics
- Website downloads
- AppImage downloads
- Geographic distribution

### Usage Analytics (Opt-in)
- Feature usage statistics
- Performance metrics
- Error reports
- System information

## Deliverables

1. Ubuntu PPA with packages for supported distributions
2. Flatpak package on Flathub
3. AppImage for universal distribution
4. Project website with documentation
5. Code-signed binaries with verification
6. Release announcement and marketing materials

## Acceptance Criteria

- [ ] All packages install without dependency errors
- [ ] Applications run correctly on all supported distributions
- [ ] Code signatures validate correctly
- [ ] Documentation is complete and accurate
- [ ] Update mechanism works
- [ ] Security audit is completed and passed

## Post-Release Activities

1. **Monitoring**:
   - Crash reports
   - Bug reports
   - User feedback
   - Security reports

2. **Support**:
   - Issue triage
   - User assistance
   - FAQ updates
   - Community engagement

3. **Maintenance**:
   - Regular patch releases
   - Dependency updates
   - Security patches
   - Performance optimizations

## Risks & Mitigations

| Risk | Probability | Impact | Mitigation |
|------|-------------|--------|------------|
| Build failures on some distributions | Medium | High | Test on all distributions |
| Code signing issues | Low | Critical | Test signing process early |
| Package repository rejection | Medium | Medium | Follow guidelines, communicate early |
| User installation issues | High | Medium | Clear documentation, support channels |

## Long-term Maintenance Plan

1. **Regular Updates**:
   - Security patches within 7 days
   - Dependency updates monthly
   - Feature releases quarterly

2. **Community Building**:
   - Contributor guidelines
   - Code of conduct
   - Developer documentation
   - Community forums

3. **Sustainability**:
   - Donation options
   - Corporate sponsorship
   - Paid support options
   - Feature bounty system