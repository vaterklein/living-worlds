# Living Worlds

**[Kostenlosen Player für Windows und Linux herunterladen](https://github.com/vaterklein/living-worlds/releases/latest/download/LivingWorlds_Free.zip)** · [Alle Releases und Prüfsummen](https://github.com/vaterklein/living-worlds/releases/latest)

![Aurora – kostenlose Demo](Demo/Cover.jpg)

ZIP vollständig entpacken und [START.txt](START.txt) lesen. Für Windows die EXE mit dem danebenliegenden Ordner Demo verwenden. Für Zorin OS die DEB und für openSUSE die RPM auswählen. Die Software ist unsigniert. Bitte keine Schutzfunktionen abschalten.

**Free download** · [Windows 11, Zorin OS and openSUSE](https://github.com/vaterklein/living-worlds/releases/latest/download/LivingWorlds_Free.zip). Extract the complete ZIP and see [START.txt](START.txt) for English instructions. The interface is German. The Aurora demo is included. No account or purchase required.

Kostenloser lokaler Desktop-Player für animierte Hintergründe. Windows 11 x64 1.2.3 und Linux 1.2.0 für Zorin OS 18.2 Core mit GNOME 46 sowie openSUSE Tumbleweed mit Plasma 6 unter Wayland. Die Oberfläche ist deutsch. Die Aurora-Demo funktioniert ohne Konto und ohne Kauf.

Die beiden Implementierungen verwenden dieselben Profilnamen. Wähle die Motivdatei für dein Betriebssystem. Der Import akzeptiert die zehn im Katalog hinterlegten Motivpakete der zweiten Kollektion. Die Kataloge enthalten Namen, Dateigrößen und Prüfsummen. Das Projekt ist kein allgemeiner Videoplayer. Die separaten Kaufmotive sind nicht Teil dieses Repositorys. Sie sind zum Bauen und Testen der Aurora-Demo nicht erforderlich.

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

Free local wallpaper player with a German interface and the free Aurora demo. No purchase is required. Code and demo are licensed under GPL-2.0-or-later. Paid Collection 02 artwork is separate. Only catalogued scenes in the platform-specific format are supported. Build commands above require MinGW-w64 POSIX for Windows or dpkg-deb and rpmbuild for Linux. See START.txt for installation, limitations and removal.
