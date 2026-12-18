# Maintainer: Z3r[0x30]
pkgname=aetherion-welcome
pkgver=1.0.11
pkgrel=1
pkgdesc="Welcome Center for Aetherion Linux"
arch=('x86_64')
url="https://github.com/tr9xpl"
license=('custom')
depends=('qt6-base' 'qt6-svg' 'breeze-icons' 'polkit' 'pacman-contrib' 'reflector' 'bash' 'procps-ng' 'hicolor-icon-theme')
makedepends=('cmake' 'ninja' 'gcc')
optdepends=('systemsettings: KDE System Settings shortcut'
            'plasma-workspace: desktop refresh, colour scheme and wallpaper'
            'timeshift: snapshots before upgrades and from the Health page'
            'pciutils: GPU model in the diagnostic report')
source=()
sha256sums=()

build() {
    cmake -S "$startdir" -B "$srcdir/build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -Wno-dev
    cmake --build "$srcdir/build"
}

check() {
    ctest --test-dir "$srcdir/build" --output-on-failure
}

package() {
    DESTDIR="$pkgdir" cmake --install "$srcdir/build"
}
