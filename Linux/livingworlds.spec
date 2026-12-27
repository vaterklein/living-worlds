Name: livingworlds
Version: 1.2.0
Release: 1
Summary: Local wallpaper player for Plasma 6
License: GPL-2.0-or-later
BuildArch: noarch
Requires: /usr/bin/python3, /usr/bin/gdbus, /usr/bin/kdialog, qt6-multimedia-imports, shared-mime-info
AutoReqProv: no
%description
Living Worlds wallpaper importer and desktop plugin.
%install
mkdir -p "%{buildroot}"
cp -r "%{_src}/usr" "%{buildroot}/"
%files
/usr/share/livingworlds
/usr/share/applications/livingworlds.desktop
/usr/share/mime/packages/livingworlds.xml
/usr/share/icons/hicolor/256x256/apps/livingworlds.png
/usr/share/plasma/wallpapers/flo.livingworlds.plasma6
