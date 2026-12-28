# Living Worlds

Animierte Desktop-Hintergründe für einen oder zwei Monitore. Der kostenlose Open-Source-Player enthält die Aurora-Demo. Die Oberfläche ist deutsch. Kein Konto erforderlich.

![Aurora – kostenlose Demo](Demo/Cover.jpg)

## 1.3.0 RC2 · Plasma RPM 1.3.0-5 · Kollektionen 02 und 03

**Öffentliche Testversion / Public test build.** Die vollständige Desktop-Prüfung steht noch aus. Bitte die Demo vor dem Einsatz ausprobieren. Alle Pakete sind unsigniert. Sicherheitsfunktionen eingeschaltet lassen.

| Zielsystem | Download | Erste Schritte |
| --- | --- | --- |
| Windows 11 x64 | [Windows ZIP](https://github.com/vaterklein/living-worlds/raw/refs/heads/main/Downloads/LivingWorlds-Windows-1.3.0-RC2.zip) | Komplett entpacken. Living Worlds.exe und Demo zusammen lassen. |
| Zorin OS 18.2 Core · GNOME 46 | [Zorin DEB](https://github.com/vaterklein/living-worlds/raw/refs/heads/main/Downloads/LW-Zorin-GNOME46.deb) | Wayland und freigegebene GNOME-Erweiterungen erforderlich. |
| openSUSE Tumbleweed · Plasma 6 | [openSUSE RPM](https://github.com/vaterklein/living-worlds/raw/refs/heads/main/Downloads/LW-openSUSE-Plasma6.rpm) | Wayland, Qt Multimedia mit VP9 und OpenGL erforderlich. |

[Anleitung / Instructions](START.txt) · [SHA-256](SHA256.txt) · [Quellcode / Source](https://github.com/vaterklein/living-worlds/archive/refs/heads/main.zip) · [Bisherige Releases](https://github.com/vaterklein/living-worlds/releases)

**Plasma 6** · Bei verzögerten D-Bus-Antworten fragt der Player den Zustand der Bildschirme erneut ab. Ein Motivwechsel wird nicht blind wiederholt. Beim Zurücksetzen prüft der Player den vorherigen Bildpfad. Wenn Plasma nicht antwortet, die ursprüngliche Aktivität und Monitoranordnung wiederherstellen und nach dem vollständigen Desktopstart erneut zurücksetzen.

**Plasma 6** · The player retries read-only queries after delayed D-Bus replies. If a change times out, it checks the applied state before reporting success. Restore checks the original image path. If Plasma is unavailable, return to the original activity and monitor layout, wait for the desktop to load, then retry Restore.

Version 1.3.0 ergänzt die neuen Motivkataloge. Das Plasma-Paket 1.3.0-5 unterscheidet beim Einzelmonitor zwischen Vollbild auf dem aktiven Bildschirm und auf dem Nachbarbildschirm. Version 1.2.x kann Kollektion 03 nicht importieren.

**English** · Select your platform above. These unsigned test builds include Aurora. Extract the Windows ZIP completely or install the matching Linux package and sign out and back in. Read START.txt before importing a scene. Desktop validation is ongoing.

Die beiden Implementierungen verwenden dieselben Profilnamen. Wähle die Motivdatei für dein Betriebssystem. Der Import akzeptiert die 20 Pakete der Kollektionen 02 und 03. Die Kataloge enthalten Namen, Dateigrößen und Prüfsummen. Das Projekt ist kein allgemeiner Videoplayer. Die separaten Kaufmotive sind nicht Teil dieses Repositorys. Sie sind zum Bauen und Testen der Aurora-Demo nicht erforderlich.

## Lizenz

Die hier bereitgestellten Projektquellen, Windows- und Linux-Player sowie Aurora stehen unter der GNU General Public License, Version 2 oder jeder späteren Version (GPL-2.0-or-later). Die Lizenz erlaubt auch Änderungen und kommerzielle Weitergabe unter ihren Bedingungen. Siehe LICENSE, Linux/NOTICE und Linux/NOTICE-rpm. Bei Weitergabe der Programmdateien den passenden vollständigen Quelltext und die Lizenz mitliefern. Kein Gewährleistungsversprechen. Rechte Dritter an Systemkomponenten und Werkzeugen bleiben unberührt. Die getrennt verkauften Wallpaper gehören nicht zum Programm und haben eigene Nutzungsbedingungen.

## Build in einer frischen Arbeitskopie

Windows benötigt Bash und MinGW-w64 mit POSIX-Threads, C++17 und windres. Im Projektstamm ausführen

    bash Windows/build.sh
    cp -R Demo Windows/
    g++ -std=c++17 Windows/test.cpp -o policy-test
    ./policy-test

Die Anwendung liegt in Windows/Living Worlds.exe. Der optionale Importtest unter Linux benötigt OpenSSL-Entwicklungsdateien und einen eigenen, gültigen Windows-Motivsatz.

    g++ -std=c++17 Windows/verify.cpp -lcrypto -o verify
    ./verify ./test-import ./pfad/zum/Motiv_Windows.lworld

Linux benötigt Bash, dpkg-deb, rpmbuild und die üblichen Unix-Bauwerkzeuge. Im Projektstamm ausführen

    bash Linux/make.sh

Die DEB- und RPM-Datei entstehen im Projektstamm. Das Skript legt temporäre Ordner unter Linux an. Für weitere Builds eine frische Arbeitskopie verwenden. Demo und Linux/Aurora enthalten die fertigen freien Demodateien. Optional erzeugt Aurora.py mit Python 3, NumPy und FFmpeg mit libx264 und libvpx-vp9 die Demo neu.

    mkdir -p fixes/Demo fixes/Aurora
    python3 Aurora.py

Die neu generierten Dateien liegen unter fixes. Vor dem Bauen bei Bedarf in die entsprechenden Demo-Ordner übernehmen.

## Grenzen

Die Anwendung verwendet unter Windows Media Foundation und Explorer einschließlich der nicht dokumentierten Nachricht 0x052C. Windows-Updates können das Verhalten verändern. Die Linux-Ausgabe hängt von Desktop, Decoder und Grafiktreiber ab. Vollbildpause und Wiederaufnahme können verzögert sein. Keine generelle Verbrauchszusage. Bei Problemen Betriebssystem, Desktop, Profil und Bildschirmkonfiguration angeben. Keine privaten Daten oder gekauften Motivdateien öffentlich anhängen.

## English

Free local wallpaper player with a German interface and the free Aurora demo. No purchase is required. Code and demo are licensed under GPL-2.0-or-later. Paid Collections 02 + 03 artwork is separate. Only catalogued scenes in the platform-specific format are supported. Build commands above require MinGW-w64 POSIX for Windows or dpkg-deb and rpmbuild for Linux. See START.txt for installation, limitations and removal.
