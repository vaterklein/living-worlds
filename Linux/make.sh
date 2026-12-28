#!/bin/bash
set -eu
cd "$(dirname "$0")"
pkg=$PWD/pkg
mkdir -p "$pkg/usr/share/"{applications,mime/packages,livingworlds,icons/hicolor/256x256/apps}
cp livingworlds.desktop "$pkg/usr/share/applications/"
cp livingworlds.xml "$pkg/usr/share/mime/packages/"
cp 256.png "$pkg/usr/share/icons/hicolor/256x256/apps/livingworlds.png"
cp -r Aurora player.py linux.json catalog.json COPYING NOTICE "$pkg/usr/share/livingworlds/"
mkdir -p "$pkg/usr/share/gnome-shell/extensions/livingworlds@flo.local" "$pkg/DEBIAN"
cp decode.py "$pkg/usr/share/livingworlds/"
cp -r vendor/gnome/* "$pkg/usr/share/gnome-shell/extensions/livingworlds@flo.local/"
cat >"$pkg/DEBIAN/control" <<'CTRL'
Package: livingworlds
Version: 1.3.0
Architecture: all
Maintainer: Living Worlds <build@localhost.localdomain>
Depends: python3, python3-gi, zenity, shared-mime-info, desktop-file-utils, gnome-shell (>= 46), gnome-shell (<< 47), gir1.2-gstreamer-1.0, gir1.2-gst-plugins-base-1.0, gstreamer1.0-plugins-good, gstreamer1.0-plugins-base
Description: Living Worlds wallpaper importer for GNOME 46
CTRL
chmod -R a+rX "$pkg"
dpkg-deb --root-owner-group -Zxz -b "$pkg" ../LW-Zorin-GNOME46.deb
mkdir -p "$PWD/rpmfiles/usr/share/plasma/wallpapers/flo.livingworlds.plasma6"
for sub in livingworlds applications mime icons;do cp -r "$pkg/usr/share/$sub" "$PWD/rpmfiles/usr/share/";done
cp player-rpm.py "$PWD/rpmfiles/usr/share/livingworlds/player.py"
cp NOTICE-rpm "$PWD/rpmfiles/usr/share/livingworlds/NOTICE"
cp -r vendor/plasma/* "$PWD/rpmfiles/usr/share/plasma/wallpapers/flo.livingworlds.plasma6/"
chmod -R a+rX "$PWD/rpmfiles"
rpmbuild -bb --define "_topdir $PWD/rpmbuild" --define "_src $PWD/rpmfiles" --define "__os_install_post %{nil}" --define "_build_id_links none" livingworlds.spec
cp rpmbuild/RPMS/noarch/livingworlds-1.3.0-5.noarch.rpm ../LW-openSUSE-Plasma6.rpm
