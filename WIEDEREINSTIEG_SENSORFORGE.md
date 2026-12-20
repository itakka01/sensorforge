# Aktueller Stand – v88-beta196 (2026-12-20) · Produktname „ExaPan Sensor“ (früher SensorForge)

Dieser Abschnitt ist der gültige Einstieg. Alles darunter ist ältere Historie (neueste zuerst); Details je Version in `CHANGELOG.md`, Architektur in `CLAUDE.md`.

## ⏳ SCHWEBEND: alle Geräte auf das Lizenzsystem IL1 bringen (vermerkt 2026-12-20, Nutzer: „in ca. 3 Monaten“)

Beschlossen mit Lena (Chat licensecare): SensorForge nutzt das gemeinsame Lizenzformat **IL1** (eingebaut ab **v88-beta192**). Noch offen, weil der Nutzer gerade keine Zeit hat:

1. **Alle Kameras ins System holen** (die 10 bekannten + die restlichen), Netz und IPs wie unten klären.
2. **Jedes Gerät auf ≥ beta192 aktualisieren.** Ein gespeicherter alter SF1/SF2-Code, Testphase und Demo-Zähler bleiben dabei erhalten. Geräte vor beta158 kennen das Paketformat 2 nicht → per USB flashen (`tools/flash_board.sh <board>`, nie `erase_flash`).
3. **Hardware-ID ablesen** (Lizenzseite oder Bootlog `License: … hardware_id=SF-…`), in die Liste unten eintragen und an Lena geben (nur die IDs).
4. **Nutzer signiert offline** den IL1-Code je Gerät (`licensecare license --product sensorforge --hardware-id SF-…`), Code auf der Lizenzseite einspielen (ohne Neustart), Anzeige „Signature: IL1“ prüfen.
   **Schneller für das ganze Cluster (ab beta194):** am Coordinator „Lizenzen im Cluster“ → „Hardware-IDs herunterladen“ (`ids.txt`); offline signieren: `licensecare license --key …/full.pem --key-id 1 --product exapan-sensor --hwid-file ids.txt --customer "Firma" --bundle sammel.txt`; `sammel.txt` auf derselben Seite einspielen (Zeilen `IL1:…  # SF-…`, jeder Code geht an sein Gerät).
5. **Erst wenn alle Geräte IL1 haben – und vor dem ersten Verkauf:** Altpfad SF1/SF2 samt DEV-Schlüsselbund (`license_keyring.h`, `license_public_key.h`, SF-Zweig in `license.cpp`) entfernen.

**Kommt später (auch nach Monaten) ein Gerät mit alter Firmware:** Schritte 2–4 genauso. Ist der Altpfad dann schon entfernt, sperrt das nichts: Das Gerät fällt auf die lokale Testphase/Demo zurück (fail-open), bis sein IL1-Code eingespielt ist.

| Gerät | Hardware-ID (SF-…) | Firmware ≥ beta192 | IL1-Code eingespielt |
|---|---|---|---|
| devxiao1 | | | |
| devxiao2 | | | |
| devxiao3 | | | |
| devfreenove1 | | | |
| c001–c006 | | | |
| weitere Kameras | | | |

## ⏳ SCHWEBEND: „ExaPan Sensor“ und erster Verkauf (vermerkt 2026-12-20)

- **Webseite:** SensorForge soll als **ExaPan Sensor** auf der ExaPan-Seite als fertiges Produkt erscheinen (zuerst nur Information, Download später). Wer was macht, entscheidet der **Projektmanager**. Dieser Chat liefert bei Bedarf eine Faktenliste (Funktionen, gemessene Werte, gedeckte Formulierungen) an den Marketing-Chat. Kernaussage: „Ihre Daten verlassen Ihr Netz nicht“ (keine Cloud, kein Konto, Lizenz offline) – nicht „keine chinesischen Bauteile“ (ESP32 von Espressif). Messwerte als gemessen angeben („im Test 17–143 µs“), nicht als Garantie.
- **Offen beim Nutzer (Stand 2026-12-20 abends):** (1)+(2) ERLEDIGT: Lenas Plan freigegeben (Testverlängerung per Webseite, Hilfe/Diagnose, Gerätelizenzen im Server, Sammelcode als Textdatei – IL1-Format unverändert; Reihenfolge 2+3 → 5 → 4 → 6), Testverlängerung **14 Tage**, eine je Hardware-ID; (3) ERLEDIGT in beta195: Signierschlüssel PROD + kein Werks-Passwort beim Zugriffsschutz; (4) ERLEDIGT: Sketchbook-Pfad in `~/.arduinoIDE/arduino-cli.yaml` auf `exapan/sensor/_umfeld/…` umgestellt (die Bibliothek WireGuard-ESP32 liegt dort). **Produktvideo (Viktor) verschoben** auf „in 1–2 Tagen“: braucht mindestens eine Kamera im Netz (am 20.12. keine erreichbar, kein Board am USB) – dann Hardwaretest beta191–193, Screenshots + Fotos an den Projektmanager, Meldung an ihn. Firmware-Teil ERLEDIGT in **v88-beta194** (gebaut, ohne Hardwaretest, nicht im Manifest): „?“ → Hilfe & Support mit Diagnosepaket, Links Testverlängerung/Angebot auf der Lizenzseite, „Lizenzen im Cluster“ (Hardware-IDs herunterladen, Sammeldatei verteilen). Hardwaretest zusammen mit beta191–193, danach Kundenfassung als `v88`. **Beim Hardwaretest zuerst beta195 auf alle Geräte, danach beta196** (Schlüsselwechsel: es ist die letzte DEV-signierte Version, danach ist alles PROD-signiert). Die Hardware-ID-Liste aller Geräte (Tabelle oben) liefert künftig der Coordinator unter „Lizenzen im Cluster“.
- **Kein „Beta“ nach außen (Vorgabe Nutzer 2026-12-20, dauerhaft):** ExaPan Sensor gilt als verkaufsfertiges Produkt („heute bestellt, morgen geliefert“). Weder in Webseite, WebConfig, Doku für Kunden noch gegenüber anderen Chats von „Beta“ sprechen. Technisch: Release-Kennung `vNN` (ohne -beta) ist im Paketformat vorgesehen und gilt als neuer als jede Beta derselben Nummer.
- **Webseite ONLINE (2026-12-20):** https://www.exapan.net/sensor/ (Menü „ExaPan Sensor“, Karte in /family/, 8 Kacheln, Knöpfe „Request a quote“/„Request a demo“ über LicenseCare `product=exapan-sensor`; Texte von diesem Chat, unverändert übernommen; Domain noch nicht für Suchmaschinen freigegeben). Statt Bildern vorerst eine Illustration (6 Kameras). **Offen:** Fotos der Geräte und Screenshots der Bedienoberfläche an den Projektmanager liefern (mit Pfad), sobald die Kameras wieder im Netz sind; gleiches Material fürs Video (Viktor). Anfrageformular: Manager hat bei Lena `product=exapan-sensor` beantragt.
- **Volle Integration ins Lizenzsystem (Auftrag Nutzer 2026-12-20, bei Lena angefragt):** Produkt im Server + Anfrageformular, Kauflizenzen je Hardware-ID im Server erfasst (Signieren weiter offline), Testverlängerung per Webseite (Hardware-ID + E-Mail → EVAL-Code), Geräte-Umzug, Sammelcode fürs Cluster, Hilfe-Knopf + Diagnosepaket, später Bezahlung. Gerät verbindet sich weiterhin nie mit dem Server. Antwort von Lena ausstehend.
- **Umbenennung Stufe 1 ERLEDIGT (v88-beta193, 2026-12-20):** sichtbarer Name ist „ExaPan Sensor“. Offen Stufe 2 (Ordner/Repo/`sensorforge.ino`, optional; **vorher Backup-Chat „backup“ verständigen**, der sichert seit 2026-12-20 `exapan/sensor` inkl. `*.pem`, ZIPARCHIVES, `_umfeld`-Altstände, dazu `~/build/sensorforge_builds/{ota,logs}` und `~/.config/sensorforge/keys`). Regel: nur der **sichtbare Name** (`branding.h`, UI-/Sprachtexte, Logs, ONVIF-Name, Doku). **Nie ändern:** interne Kennungen wie `SENSORFORGE-HWID-V1` (Hardware-ID/Lizenzen), `SENSORFORGE-STORAGE-*`, `SENSORFORGE-SD-ENC-V1`, `SENSORFORGE-CONFIG-SECRETS-V1` (verschlüsselte Daten), `SensorForge/ESP-NOW/time/HMAC/v1` (Cluster); Ordner, Repo, `sensorforge.ino`, Werkzeuge bleiben. Aufwand ca. ½ Tag + Build.
- **Notbremse für fehlerhafte Versionen (mit Lena abgestimmt 2026-12-20; Reihenfolge vom Nutzer freigegeben 2026-12-20: Hardwaretest beta195/196 → Notbremse → v88):** eigene Datei `advisories.json` neben `manifest.json`, signiert mit dem Firmware-PROD-Schlüssel (ECDSA P-256), unsigniert/ungültig = ignoriert. Einträge `{id, issued, board|"*", versions[] oder max_version, level none|hint|urgent|stop, replacement, min_version, message{de,en}, recording?:"stop"}`. hint/urgent = Banner, stop = WebConfig-Sperrseite mit Update-Knopf auf `replacement` (auch älter, Downgrade nur über diesen Weg); Aufnahme, Stream, Download der Aufnahmen, Lizenz und Support bleiben, Aufnahme stoppt nur bei `recording:"stop"`. Schutz gegen Wiedereinspielen: Gerät merkt sich je `id` das höchste `issued` (NVS) und nimmt nur neuere an; aufheben = neuer Eintrag gleicher id mit `level:"none"` (Fehlen einer id hebt nichts auf). Abruf nur mit Auto-Update/„Jetzt prüfen“; Coordinator zeigt Warnungen für alle Nodes. Werkzeug: `sf_firmware_publish.py --advisory`. PC-Programme: care.exapan.net SCHNITTSTELLE §4.10. **Beschluss Nutzer (über Lena, 20.12.): „Solche Programmversionen sind Tabu. Ein für allemal. Die müssen überall raus.“** Eine mit `stop` zurückgezogene Version: (a) `--advisory … stop` nimmt sie in einem Schritt aus Manifest und Paketablage, `publish` verweigert sie danach (Sperrliste aus advisories.json); (b) das Gerät lehnt sie auf jedem Installationsweg ab (Browser-Upload, SD `/firmware`, Manifest, Cluster), auch als Downgrade, und löscht vorgehaltene Kopien (Coordinator-Zwischenspeicher, SD `/firmware/*.sfw`); (c) ein „Zurück zur vorherigen Version“ über den zweiten App-Slot ist gesperrt, wenn dort eine zurückgezogene Version liegt; (d) der Coordinator verteilt sie nie. Git-Tags bleiben als Historie. Abgleich: `GET https://care.exapan.net/v1/withdrawn?product=exapan-sensor` (nur PC-Werkzeug; am Gerät zählt die signierte advisories.json).
- **Vor dem ersten Verkauf (ca. 1–2 Tage):** (1) ERLEDIGT beta195: Produktions-Signierschlüssel (PROD) erzeugt, Firmware vertraut PROD + übergangsweise DEV; **offen:** alle Geräte auf beta195 bringen, dann `SENSORFORGE_FIRMWARE_TRUST_DEV_KEY 0` für die Verkaufsversion, Nutzer kopiert `~/.config/sensorforge/keys/sensorforge_firmware_private_PROD.pem` auf USB; (2) Lizenz-Altpfad SF1/SF2 + DEV-Schlüsselbund raus (siehe Abschnitt IL1 oben), Produktionsschlüssel des Lizenzsystems auf USB sichern und von ai1 löschen (`itakka_licensecare/TODO_NUTZER.md`); (3) ERLEDIGT beta195: Zugriffsschutz nur mit eigenem Passwort einschaltbar, Warnbalken bei Geräten mit Werks-Passwort; (4) ERLEDIGT beta196: Zeitserver einstellbar (`ntp_servers`, WLAN-Seite „Systemzeit“, bis 3, Standard `pool.ntp.org,time.google.com`, leer = keine Netzzeit); (5) Verkaufsversion auf Hardware getestet (beta191–196 sind es noch nicht).
- **Rechtlich (Nutzer):** Wortmarke „ExaPan“ eintragen lassen; Lizenzbedingungen/Datenschutz/Impressum prüfen lassen. Verkauft wird derzeit **nur Firmware/Lizenzen, keine Hardware** (Nutzer 2026-12-20) → CE/RED entfällt; das wird auf der Webseite aber **nicht herausgestrichen**.
- **Webseite, Vorgabe Nutzer:** nur die Möglichkeiten des Systems bewerben, keine Installations-/Umsetzungsdetails. Standards nur konkret nennen, was belegt ist (RTSP, MJPEG, ONVIF-kompatibel – nicht „ONVIF-zertifiziert“, AVI/MKV, AES-256-GCM, ECDSA-signierte Updates), kein pauschales „alle Industriestandards“.

## Geräte (IPs Stand 2026-10, WLAN damals 192.168.0.x)

Seit 2026-12: Repo auf dem NAS (`/mnt/nas1data/itakka/exapan/sensor`, bis 2026-12-20 `exapan/sensorforge`; Ordner nur umbenannt, Git-Remote unverändert), Builds in `~/build/sensorforge_builds`. Der OTA-Server ist ai1 im Büro-Netz **172.16.254.130** (fest eingestellt in `tools/sf_firmware_publish.py`, `SF_OTA_HOST`). Die Boards müssen diese Adresse erreichen; am Coordinator unter „Firmware im Cluster“ die neue Manifest-URL eintragen. Die Geräte-IPs unten sind noch die alten und müssen nach dem Netzwechsel neu erfasst werden.

| Gerät | IP | Board | Rolle / Besonderheit |
|---|---|---|---|
| devxiao1 | .3 | XIAO | **Coordinator**, SPI-SD, DS3231-RTC |
| devxiao2 | .206 | XIAO | Node |
| devxiao3 | .219 | XIAO | Node |
| devfreenove1 | .122 | Freenove | Node, SD_MMC (32-GB-Testkarte, darf gelöscht werden) |
| c001–c006 | .201, .106, .35, .207, .182, .105 | diymore OV5640 | Nodes, SD_MMC, Kameras eingebaut „Links und rechts vertauscht“ |

Alle 10 Geräte laufen mit v88-beta190. v88-beta191 (synchrone Videoclips) ist gebaut und im Manifest, aber noch auf keinem Gerät und ohne Hardwaretest.

**v88-beta192 (2026-12-20): Lizenzcodes IL1** (gemeinsames Format von itakka LicenseCare, Chat „Lena – licensecare“). Gebaut, **nicht im Manifest**, ohne Hardwaretest. Schon gespeicherte SF1/SF2-Codes, Testphase und Demo-Zähler bleiben beim Update erhalten; neu eingespielt werden nur IL1-Codes. Testcodes (Staging) stellt Lena gegen die Hardware-ID aus; dafür mit `SENSORFORGE_IL1_STAGING_KEYS=1` bauen und diesen Build nie ausrollen. Details: CHANGELOG.

## Arbeitsweise

- Bauen: `tools/flash_board.sh --compileall` (alle Boards) oder `tools/flash_board.sh <board> [--ota-only]`; legt das signierte WLAN-Paket an und aktualisiert das Manifest `http://172.16.254.130/sensorforge-ota/manifest.json` (lokaler Apache).
- Verteilen: Seite „Firmware im Cluster“ am Coordinator (Nodes nacheinander, aktuelle werden übersprungen, danach „Coordinator aktualisieren“), einzelnes Gerät per Browser-Upload, oder USB über `flash_board.sh` (ohne Löschen). Nie `merged.bin` oder `erase_flash`.
- Version: `sensorforge_version.h` (Schema vNN-betaMM, jede Änderung neue Beta), Eintrag oben in `CHANGELOG.md`, Sichern mit `./push.sh "<version>_<stichwort>"`.
- Signierschlüssel: bis v88-beta195 der DEV-Schlüssel im Repo-Ordner, ab beta196 der Produktionsschlüssel PROD (siehe unten). Die `*.pem` sind git-ignoriert, also **nicht auf GitHub**; Original nur im Repo-Ordner am NAS (nächtliches ai1-Backup, Archiv auf demselben NAS). **Nur eine Kopie** liegt zusätzlich in `~/.config/sensorforge/keys/` auf ai1 (2026-12-19, chmod 600). **Seit 2026-12-20 liegt dort das ORIGINAL des Produktionsschlüssels** `sensorforge_firmware_private_PROD.pem` (signiert ab beta196); Kopie außer Haus (USB-Stick/Tresor) legt der Nutzer selbst an, noch offen.

## Was seit beta153 dazugekommen ist

- **Firmware übers Cluster** (beta158–165): Paketformat 2 (Board + Release signiert, Downgrade-Schutz), Rollout vom PC per WLAN, Rückfall bei nicht bestätigtem Image.
- **Kamera** (beta155–160): Bildabstimmung, Kamera-Übersicht, Kameraprofil je Sensortyp (Referenzkamera), Kamera-Standby im Drone Mode.
- **Synchrone Aufnahme** (beta161–184, stabil als **v87**): Scharfschalten + Sofortaufnahme (200 ms), Aufnahme am Sensor-Bildtakt, ZIP aller Bilder eines Shots. Dauertest beta184: 41 Shots × 6 diymore alle erfolgreich, Bildanfang-Streuung 17–143 µs.
- **v88** (beta186–190): Gerätedetails als Popup, Shot-Archiv als ZIP auf der SD des Coordinators (beta188), Häkchen-Layout (beta189), **SD Secure Erase mit dem Löschbefehl der Karte** (beta190: 32 GB in 2–5 s mit Nachweis über 64 Markierungssektoren, Rückfall Überschreiben; SD Format auch ohne Dateisystem). Getestet auf devxiao2, devxiao1 (SPI) und devfreenove1 (SD_MMC).

## Beim nächsten Hochfahren zuerst (nach dem Umzug, Stand 2026-12-19)

Am 19.12.2026 ist SensorForge aufs NAS umgezogen; seither lief kein Gerät. In dieser Reihenfolge prüfen:

1. **Netz der Boards klären:** Sendet das alte WLAN (192.168.0.x) noch, oder hängen die Boards jetzt im Büro-Netz 172.16.254.x bzw. an einem eigenen Router? Von ai1 aus war am 19.12. kein Board erreichbar (auch nicht der Coordinator 192.168.0.3), ai1 hat keine Route nach 192.168.0.x.
2. **Router:** Ist 172.16.254.130 für ai1 fest vergeben? (Projektmanager hat beim Nutzer nachgefragt.)
3. **Erreichbarkeit:** Kommen die Boards an `http://172.16.254.130/sensorforge-ota/manifest.json`? (Von ai1 selbst: HTTP 200.)
4. **Coordinator:** Unter „Cluster koordinieren → Firmware im Cluster“ die neue Manifest-URL `http://172.16.254.130/sensorforge-ota/manifest.json` eintragen (alt: 192.168.0.200).
5. **Geräte-IPs neu erfassen** und die Gerätetabelle oben aktualisieren.
6. **Bauen und Flashen vom NAS aus prüfen:** `tools/flash_board.sh` (Builds in `~/build/sensorforge_builds`; XIAO-Testbau am 19.12. ok, 91 s). Ein Board per USB flashen, eines per „Firmware im Cluster“ (WLAN-Update), damit beide Wege nach dem Umzug einmal belegt sind.
7. **Arduino IDE** einmal über `./start_ide.sh` starten (AppImage jetzt in `_umfeld/`, Sketchbook auf `_umfeld/Freenove_ESP32_S3_WROOM_Board-main/C/Sketches`); die Listen „Zuletzt geöffnet“ zeigen noch auf das gelöschte `~/ESP32_Board`.
8. Danach weiter mit den offenen Punkten unten, zuerst beta191.

Hinweis ai1: Builds und große Kopien mit `nice -n 19 ionice -c3` und höchstens 12 Kernen; Live-Sendung hat Vorrang.

## Offene Punkte

- **beta191 Videoclips auf Hardware testen** (Ausrollen, 2-s-Video mit den diymore, Gleichlauf über `_frames.csv`, SD-Archiv, Wiedergabe) – siehe CHANGELOG.
- GPIO-Nachweis der Auslösegenauigkeit (bisher nur Treiber-Zeitstempel).
- Selten ein Bild eine Bildperiode zu spät (c002, 1 von 246); Diagnose hält nur den letzten Shot.
- c006 zeitweise schwaches WLAN (Antennenkabel prüfen, wie bei c004); c001/c004 hingen früher nach Software-Neustart (Verdacht Netzteil/USB).
- Shot-Archiv: Abruf bei eingeschalteter Anmeldung (Token-Weg) ungetestet; kein Löschknopf für Archive.
- Coordinator nach Neustart rund 5 min träge (Statusabfrage 6–10 s), Ursache nicht belegt.
- RTC-Batterie devxiao1: LIR2032 lädt an 3,3 V nicht → CR2032, Stromlos-Test offen.
- Neuer Signierschlüssel vor öffentlichem Einsatz.
- **Lizenz IL1 (beta192):** Sobald die Boards erreichbar sind, die 10 Hardware-IDs (`SF-…`, Lizenzseite bzw. Bootlog „License: … hardware_id=…“) sammeln und an Lena (Chat licensecare) geben – nur die IDs, keine Codes. Der Nutzer signiert die IL1-Codes offline (`licensecare license --product sensorforge --hardware-id SF-…`). Danach, **vor dem ersten Verkauf**: Altpfad SF1/SF2 samt DEV-Schlüsselbund (`license_keyring.h`, `license_public_key.h`) aus der Firmware entfernen.

---

# Historie

## SD-Sperren über Besitzer-Bits, Punkt-5-Prüfung (2026-10-25) – v87-beta153

- `g_storageLocked`/`g_recordingStartBlocked` nur noch über `sdGateAcquire/sdGateRelease` mit eigenem Bit je Nutzer (15 Besitzer + Remount-Fehler). Die alten RAII-Guards und Tiefenzähler sind entfernt.
- Behoben: SD-Benchmark und Mikrofontest konnten die Speichersperre anderer Abläufe aufheben; jede Save/Restore-Stelle konnte das bei Überlappung.
- Geprüft ohne Änderung: Schreibpuffer-Task (kein Use-After-Free, hängender Task → Watchdog-Neustart), Kamera-Zugriff (alles im loopTask, kein Dienstaufruf bei gehaltenem Frame).
- Hardwaretest offen: SD-Wartung, Benchmark, Firmware-Upload, Mikrofontest, Wiedergabe-Löschen auf einem Board mit SD.

## Fix verschobene erste Einmessung (2026-10-25) – v87-beta152

- Einmessung > 400 µs neben der Cluster-Laufzeit wird verworfen und wiederholt (c005 3469 µs, c001 3416 µs im dichten Gehäuse-Aufbau).
- Laufend: Vergleich Sendeleistung 13 dBm / 8,5 dBm mit Antennen 5 cm auseinander; abgelehnte Serien dort alle wegen Streuung.

## Zeitansicht: fehlende Berichte, Einmess-Runde (2026-10-25) – v87-beta151

- 5-h-Lauf beta150: 10 Boards ohne Neustart, 99,8 % präzise, keine echten Ausfälle; der Filter-Fix wirkt (6,4 % statt 22 % verworfen).
- Fehlende Berichte zählen getrennt („fehlte“), nicht mehr als Ausfall.
- Einmess-Runde misst jetzt die Kapazität (Slotzeit je angenommener Serie) statt des Bedarfs.
- Neue Node-Zähler für den Grund abgelehnter Serien; offen: Auswertung für c006/c004 nach dem nächsten Lauf.
- Temperaturschutz über CPU-Sensor existiert bereits (CLAUDE.md korrigiert).

## Fix gleichzeitige Ausfälle (2026-10-24) – v87-beta150
TX-Pfad-Filter des Zeitsignal-Modells nutzt das untere Viertel statt des Minimums der letzten 32 Sendewege; ein einzelner schneller Wert ließ vorher ~30 s lang alle Signale verwerfen. Hardwaretest offen.

## Alter Zeit-Code entfernt (2026-10-24) – v87-beta149
Nur noch ein Zeitverfahren im Projekt: SFHT1-Hardwaremessung, alte Zwei-Wege-Diagnosepakete (`NodeDriftReport`), ungenutzte Funkdiagnose, `sensorforge_monitor`, 67 alte Notizen und 3 veraltete Tests entfernt. `ESPNOW_TIME_ARCHITECTURE.md` neu geschrieben. GPIO-Testimpuls und Freenove-Messgerät bleiben. Hardwaretest nach Flash offen.

## Eine Zeitansicht (2026-10-24) – v87-beta148
Coordinator-Seite: Geräteliste mit Spalte „Zeit“, Sortierung (Probleme zuerst/Name/Gruppe), „nur Probleme“, Laden nur per „Aktualisieren“ (optional 30 s) statt Dauerabfrage. Abschnitt „Zeitsynchronisation“ mit Langzeitwerten je Node (Anteil präzise, Ausfälle, größte Streuung) aus den Zeitberichten, CSV `/cluster_time_csv`. Manueller Zeitabgleich und alte Zeittabellen entfernt. `sensorforge_monitor` in beta149 gelöscht.

## Zeitsignal-Verfahren (2026-10-24) – v87-beta147

Präzisionszeit kommt jetzt aus einem Zeitsignal des Coordinators (jede Sekunde Beacon + Folgepaket mit echtem Sendezeitpunkt); jeder Node führt Versatz und Gangabweichung über die letzten 64 Signale (obere Hüllkurve, `cluster_beacon_sync.*`). Hin-und-zurück-Serien messen nur noch die Funklaufzeit ein (alle 10 min, Neulinge zuerst; bis dahin Cluster-Mittelwert). Gültig, solange das letzte Signal ≤ 15 s alt ist. Ausgelegt für 100 Nodes; Simulation: alle nach ~14 s synchron, Node-zu-Node 95 % < 20–33 µs. Zeit-Broadcaster/Grant/Lease, Beacon-Intervalltest und NVS-Drift entfernt; Paketformat V3 (88 Byte) – alle Boards neu flashen. Offen: Hardwaretest, danach GPIO-Abnahme. Details: `ESPNOW_TIME_ARCHITECTURE.md` Abschnitt 0, `CHANGELOG.md`.

## Zentrale WLAN-Sendeleistung (2026-10-24) – v87-beta145
- Coordinator-Seite „Sendeleistung (WLAN)“ und API `/api/v1/cluster/wifi_tx_power`: alle Nodes auf einen dBm-Wert, nur Sitzung oder dauerhaft (30 s Probezeit mit Kontaktnachweis, sonst Selbst-Rücksetzung). Ziel: prüfen, ob niedrigere Sendeleistung das unruhige WLAN (c002/c004) beruhigt; danach Schritt 2 (Broadcast-Zeitverfahren).
- Alle Boards brauchen beta145. Freenove-Image ist mit 3,35 MB über der Grenze des IDE-Schemas `default_8MB` (3,34 MB) – nur mit Schema `sensorforge` bauen (`tools/flash_board.sh` tut das).

## Cluster für 100 Geräte (2026-10-24) – v87-beta144
- Alle Cluster-Tabellen für 100 Geräte im PSRAM; volle Mitgliederliste weist ab (rote Warnung mit Geräteliste auf `/cluster` und `/cluster_coordinate`); `/cluster_status` gestreamt. Details: `CHANGELOG.md`, Grenzen: `ESPNOW_TIME_ARCHITECTURE.md` 8.1.
- Präzisionszeit weiter nur bis ~24 Nodes lückenlos. **Nächster Schritt (Schritt 2):** Broadcast-Zeitverfahren (Coordinator sendet ~1/s Zeitsignal + Folgepaket mit echtem Sendezeitpunkt, Zwei-Wege-Messung nur zum Einmessen der Laufzeit), erst Konzept, dann Messung mit den vorhandenen Beacon-Experimenten.
- beta143 committet als `v87-beta143_slotplanung_lastdiagnose`; beta144 noch nicht.

## Last-Diagnose über das Netzwerk (2026-10-24) – v87-beta142
- `GET /load_diag`: CPU-Anteil je Loop-Abschnitt (10-s-Fenster) und die 10 busiest FreeRTOS-Tasks; Ziel: Ursache der ~30 % loopTask-Last auf dem Coordinator devxiao3 finden, ohne den seriellen Port zu öffnen. Details: `CHANGELOG.md`.
- beta141 (Slot-Planung) läuft seit 24.10. auf allen diymore-Boards und devxiao3; im ersten Hardwaretest 9/9 Nodes auf Präzisionszeit, Ø-Slot 3,3 s, Zyklus ~45–55 s.

## Slot-Planung der Präzisionsserien (2026-10-24) – v87-beta141
- Feste Rotation (N × 17,5 s, bei 9 Nodes 157,5 s > 120 s Gültigkeit) ersetzt durch `cluster_slot_scheduler.h`: Slot endet mit der Serie (~3,6 s), dann der dringendste fällige Node. Details, Kapazität, Diagnosefelder: `ESPNOW_TIME_ARCHITECTURE.md` Abschnitt 8.1.
- Simulation: lückenlos bis ~24 Nodes, 32 Nodes 98 % (gesättigt, fair). Tabellen auf 32 Nodes. Engste Grenze jetzt `CLUSTER_MAX_PEERS = 16` (Mitgliederliste).
- Nur Coordinator geändert; Node-Firmware, Pakete, Messverfahren unverändert. Hardwaretest ausstehend.

## Stabilitätstest 6 h (2026-10-23) – v87-beta139
- Details: `STABILITY_TEST_2026-10-23.md`. Alle 5 Geräte 100 % HTTP, keine Neustarts/Epochenwechsel, interner Heap stabil ca. 82–87 KiB.
- XIAO 1/2 und diymore c001 durchgehend ESP-NOW-Präzisionszeit. **Freenove nur ca. 64 %** (235 verworfene Serien, 57 Fallbacks) – wichtigste offene Sync-Baustelle.
- Recovery-Slots: 97 vergeben, 40 erfolgreich, 57 fehlgeschlagen. Interne Streuung ist keine gemessene GPIO-Genauigkeit.

## Audit-Paket 5p (2026-10-11) – SPI-Remount-Admission
- Der Sync-API-SPI-Remount (exklusiver Clock-Wechsel und Diagnose) reserviert jetzt die gemeinsame atomare `SdAdmissionController::SpiRemount`-Lease; Cluster-Wipe, Secure Erase, Formatierung und Benchmark können während der Lease keine eigene Wartungs-Lease erhalten.
- Exklusivmodus-Aktivierung/-Deaktivierung und Lease-Ablauf prüfen auch die aktive SD-Admission. Diagnose reserviert vor dem ersten Dateizugriff und hält die Lease bis nach dem Restore. Die bestehenden kooperativen SD-/Recording-Sperren bleiben erhalten.
- Restgefahr: Bereits laufende Recorder-/SD-I/O nutzt noch keine gemeinsame Lease; nicht vollständig atomare globale Sperrflags. ESP32-Compile und Hardwarevalidierung ausstehend.

## Audit-Paket 5l – vorbereiteter SD-Besitzmechanismus (2026-10-11)
- Neu: `sd_admission_controller.h` und `tests/sd_admission_controller_test.cpp` als isolierter Host-Prototyp, ohne Abhängigkeit zu Arduino.
- Bewusst **keine produktive Integration**: Die zentralen Gates `g_storageLocked` und `g_recordingStartBlocked` sind weiterhin ungeschützt und benötigen vollständige Migration; die neue Reservierung verhindert keine bereits laufende SD-I/O.
- Host-Kompilierung und Tests sind separat nachgewiesen; vollständiger ESP32-Compile und Hardwaretests stehen aus.

## Audit-Paket 5j – Sync-API-SD-Eintrittspunkte (2026-10-11)

- **P1:** Die Sync-API blockiert jetzt `handleTestSdSpi`, `handleConfigPost`, `handleTransportControl` und `handleConfigStoragePost` auch bei `g_recordingStartBlocked`. So kann eine allein durch eine Cluster-Wipe-Reservierung aktive Recording-Startsperre diese SD-/Konfigurationsaktionen abweisen, bevor der eigentliche Storage-Lock gesetzt wird.
- **Grenzen:** Die globalen Flags bleiben kooperativ und nicht atomar als gemeinsamer Besitzmechanismus. Kein Ersatz für eine zentrale SD-Arbitrierung. Keine Hardwaretests oder vollständiger ESP32-Compile; Prüfung der vier Guard-Stellen und ZIP-Integrität.

## Audit-Paket 5c – Power Shooter und SD-Wipe-Reservierung (2026-10-11)

- **Behobener P1-Konflikt:** Vier Power-Shooter-Einstiegspfade beachten ab jetzt zusätzlich `g_recordingStartBlocked`: Capture, JPEG-Schreiben, Sparse-MKV-Schreiben und PSRAM-Flush. Ein bereits angenommener Cluster-Wipe blockiert so auch neue Shooter-Medienzugriffe, bevor `g_storageLocked` für den eigentlichen Wipe gesetzt ist.
- Weiter offen: vollständige SD-Client-Inventur, Power-Shooter-Zustands-/Sleep-Regression, ESP32-S3-Compile, Tests mit paralleler Last und Hardware. **Keine stabile Freigabe**.

## Audit-Paket 5a – Destruktor-Lifecycle / Recording (2026-10-11)

- **Hoch:** `RecordingWriteBufferedFile` kann beim SD-Benchmark als lokales Objekt existieren. Nach einem zeitlich begrenzten `closeChecked()`-Fehler darf der Stack-Destruktor nicht zurückkehren, solange der Drain-Task noch auf `this` zugreift. Der Destruktor wartet jetzt in diesem Sonderfall ohne Timeout auf die Fertigmeldung, beendet den Worker und versucht das Schließen erneut. Dies verhindert den Use-after-free-Pfad beim Verlassen des Scopes.
- **Bewusster Trade-off:** Ein auf Dauer blockierter SD-Treiber kann den betroffenen Task dadurch auf Dauer blockieren. Das ist kein allgemeiner Hang-Fix. Für Produktionsfreigabe bleiben Watchdog-/Recovery-Konzept und Hardware-Störtests erforderlich; keine unkontrollierte Task-Terminierung während `file_.write()`.
- Keine Änderungen an Recordingformat, Power Shooter, Drone, Zeitbasis oder Clusterprotokoll. Statische Prüfung; kein vollständiger ESP32-Build oder Hardwaretest.

## Audit-Korrekturpaket 4b – Recording-Task-Lifecycle (2026-10-11)

- `recording_write_buffer.cpp/.h`: Die Drain-Task-Beendigung wird jetzt über eine binäre Fertigmeldung synchronisiert. Der Worker meldet das Ende **nach** seinen letzten Storage-/Mutex-Zugriffen, parkt sich; anschließend löscht der schließende Task den Worker explizit mittels `vTaskDelete(handle)` und gibt erst danach Speicher und Semaphore frei. `taskHandle_` wird nicht mehr vorzeitig aus dem Worker gelöscht.
- Timeout bleibt ein harter Fehler: kein Löschen des Workers und keine Freigabe seiner Ressourcen während möglicher SD-Operationen. Kein neuer Capture-Trigger, keine Änderung an UTC, Drone Mode oder Recordingformat.
- **Restgefahr:** Wenn ein SD-Treiber dauerhaft blockiert und der besitzende C++-Objektträger trotz fehlgeschlagenem `closeChecked()` zerstört wird, braucht es eine höhere Lifecycle-Sperre. Kein vollständiger ESP32-Build oder Hardwaretest; statische Prüfung und ZIP-Integritätsprüfung. SD-Wipe-/Power-Shooter-/PSRAM-Lasttests sind noch nicht abgeschlossen.


## Audit-Korrekturpaket 3 – Capture-Scheduler / Kamerapriorität (2026-10-10)

- `clusterLoop()` prüft bereits angenommene UTC-Capture-Jobs jetzt **vor** dem Empfang und der kryptografischen Verarbeitung von UDP-Paketen, Peer-Ablaufprüfungen, Heartbeats und Zeitabgleich. Die **bereits eingefrorene monotone Deadline** wird dabei nicht neu berechnet.
- Bei bereits vorgewärmter/armierter Kamera werden in den letzten **50 ms** vor der Deadline nichtkritische Cluster-Aufgaben bis nach dem Auslösen verschoben. Der ESP32-Loop bleibt kooperativ (`delay(1)` in `sensorforge.ino`), kein Busy-Spin und kein zusätzlicher Task oder ungeschützter Kamerazugriff.
- Der ehemalige zweite Scheduler-Aufruf am Ende von `clusterLoop()` entfällt, sodass ein Job pro Loop-Durchlauf nur an einer Stelle geprüft wird. Neu empfangene Jobs werden ab dem nächsten Durchlauf behandelt. Aufnahme-/SD-/Recorder-/Power-Shooter-Code, Signaturprotokolle und PSRAM-Jobregeln bleiben unverändert. Dreifacher `esp_timer.h`-Include bereinigt.
- **Grenze:** Ein Aufruf von `esp_camera_fb_get()` misst *nicht* den realen Sensor-Belichtungsbeginn. Auch hoher Scheduling-Vorrang bietet keine harte Echtzeitgarantie bei Interrupts, WiFi-Tasks, Kamera-Treiberwartezeiten oder anderen Threads. Die Kamera wird erst in den letzten 2 Sekunden vorbereitet; echtes Kamera-Owner-/Ressourcen-Reservieren und passende Task-Prioritäten sind **noch offen**.
- **Verifikation:** Quelltext- und strukturelle Assertions; kein vollständiger Arduino-/ESP32-Compile, keine Messung auf beiden Geräten. Hardwaretests: 10/30-Minuten-Termine, UDP-Last unmittelbar vor Auslösung, parallel aktive Vorschau/Recorder/Streamer, Auslöseoffset und Result-Retry-Verhalten.

## Audit-Korrekturpaket 2 auf Basis v87-beta105 (2026-10-10)

- Paket 1 ist enthalten; Delta 2 wird **auf den Originalstand plus Paket 1** angewendet, nicht auf eine veraltete beta105-Datei. Firmware-Version unverändert.
- Node sendet **nur terminale** Capture-Ergebnisse (`SFJCR1`, Status 2/3) maximal 10-mal, anfänglich sofort, danach in 2-s-Abständen, sofern keine signierte `SFJCA1`-Bestätigung eintrifft. Retries führen **nie** `SFJC1` oder einen Kameratrigger erneut aus.
- Coordinator sendet eine signierte Empfangsbestätigung für einen erfolgreichen oder fehlgeschlagenen Capture-Job nur dann, wenn das gespeicherte terminale Ergebnis zu Job-/Medienmetadaten bzw. Fehlercode passt. Gleiche spätere Meldungen erzeugen nur ein erneutes Receipt, keine Metadatenänderung.
- Receipt-Verifikation am Node: HMAC-Transport plus aktuelle Coordinator-ID/IP, Boot, Epoch, Job-Sequenz und Status. RAM-only, Stop/Epoch-Wechsel invalidieren Retries. Zusatzdiagnostik unter `capture_diagnostics`: `result_retry_pending`, `result_retry_attempts`, `result_retransmissions`, `result_receipts`, `result_retry_exhausted`.
- **Grenzen:** Bei 10 verlorenen Meldungen/ACKs bleibt der Auftrag ggf. `TimedOut`; kein Exactly-once-Netzversprechen. Bei einem später neu akzeptierten Capture-Job wird der alte Retry verworfen (ein RAM-Retry-Slot pro Node, passend zur PSRAM-Job-Lebensdauer). Ablehnung bereits bei der Annahme wird weiterhin nur einmal gesendet. Rollenwechsel/Neustart können Ergebnisse verlieren. `SFJCA1` verlangt die aktualisierte Coordinator-Firmware; gemischte Versionen funktionieren für Captures weiter, aber bestätigen Retries nicht.
- **Prüfstatus:** statische Code- und Protokollprüfung; kein kompletter Arduino-ESP32-Build und keine reale Verlustsimulation auf zwei Boards. Vor Nutzung: OTA beider Boards, Test mit 0/1/mehreren absichtlich verlorenen Ergebnis-/Receipt-Paketen, Epoch-/Node-Neustart und 30-Minuten-Deadline-Grenze.

## Audit-Korrekturpaket 1 auf Basis v87-beta105 (2026-10-10)

- **Delta, Versionskennung weiterhin beta105:** `cluster.cpp`, `cluster_jobs.cpp` und die drei Pflichtdokumente. Nicht als vollständigen Sketch installieren.
- Expliziter Cluster-Runtime-Stopp storniert einen ausstehenden Capture-Auftrag und entfernt dessen Armierung. Ein Cluster-Neustart kann dadurch keinen alten lokalen Fototermin ausführen. Bereits erzeugte PSRAM-Bilder bleiben bis zur nächsten **akzeptierten** Capture-Aufgabe abrufbar.
- Signierte Capture-Abschlussmeldung: Nur ein offener, noch nicht abgelaufener Job darf Medienfelder übernehmen; abgeschlossenes Ergebnis ist unveränderlich. Replay- und Signaturprüfung sowie 30-Minuten-Deadline-Vertrag bleiben erhalten.
- **Nicht nachgewiesen:** kompletter Arduino/ESP32-S3-Build, reale Cluster-Neustarttests, Kamerahardware und verlorene UDP-Meldungen. Nächstes Paket: zuverlässige Completion-Kommunikation und Fehler-/Timeoutpfade.

# SensorForge – Wiedereinstieg und technischer Übergabestand

**Historischer Stand:** 2026-10-16 · v87-beta126 + Safety Fixes V3 (aktueller Stand: Abschnitt ganz oben). Geräte und Rollen in den Abschnitten 2 und 9 sind veraltet (Coordinator ist inzwischen devxiao1).

## 🛡️ CRITICAL SAFETY FIXES (NEU - 2026-10-16)

**Vollständiger Report:** [`FIX_REPORT_V3.md`](FIX_REPORT_V3.md)

### Implementierte Fixes (V1+V2+V3):
1. ✅ **g_storageLocked → std::atomic** (V1)
2. ✅ **g_recordingStartBlocked → std::atomic** (V2)
3. ✅ **Heap Monitoring System** (V2)
4. ✅ **tr() NULL-Safety** (V1)
5. ✅ **StorageLockGuard RAII Class** (V2)
6. ✅ **RecordingBlockGuard RAII Class** (V2)
7. ✅ **Reference Counter Implementation** (V2)
8. ✅ **Migration Guide** (V2)
9. ✅ **Timer Overflow Protection - streamer.cpp** (V3)
10. ✅ **Array Bounds Check - cluster_capture.cpp** (V3)
11. ✅ **Division by Zero Protection - mkv_writer.cpp** (V3)
12. ✅ **Mutex Deadlock Prevention - recording_write_buffer.cpp** (V3)
13. ✅ **Integer Overflow Protection - sync_api.cpp** (V3)

**Gesamtrisiko:** HOCH → NIEDRIG

**Neue Dateien:**
- `heap_monitor.h` / `heap_monitor.cpp` (V2)
- `FIX_REPORT_V3.md` (Dieser Report)

**Geänderte Dateien:**
- `storage_guard.h/cpp` (V1+V2: atomic + RAII)
- `recorder.h/cpp` (V2: atomic + RAII)
- `sensorforge.ino` (V2: Heap Monitoring Integration)
- `language.cpp` (V1: tr() NULL-Safety)
- `sync_api.cpp` (V1+V3: Kommentare + Timer Overflow)
- `streamer.cpp` (V3: Timer Overflow)
- `cluster_capture.cpp` (V3: Array Bounds)
- `mkv_writer.cpp` (V3: Division by Zero)
- `recording_write_buffer.cpp` (V3: Mutex Deadlock)

---

## 1. Zweck und wichtigste Entscheidung

SensorForge wird als verteilter Multi-Kamera-Cluster auf ESP32-S3 weiterentwickelt. Ein Coordinator verteilt signierte Einzelaufträge an auswählbare Nodes. Kernziel: synchronisierte Einzelbilder, später Sequenzen, Video und generisch UTC-terminierte Aktionen (z. B. GPIO). Die Synchronisation hat **eine einzige Cluster-UTC-Zeitbasis**; aktuelle WLAN-Synchronisation und künftig präzisere IR-Synchronisation sind nur unterschiedliche Quellen zur Verbesserung **derselben** Zeitbasis. Capture-Befehle werden **im Voraus** verschickt, nicht zum Soll-Zeitpunkt per Netz ausgelöst. Ziel ist der reale **Belichtungsbeginn**; derzeit ist jedoch nur der Software-Auslösezeitpunkt messbar. Niemals beide gleichsetzen.

## 2. Geräte und reale Beobachtungen

- `devxiao2` – Coordinator, zuletzt unter `http://192.168.0.206/`, **absichtlich ohne SD-Karte**; optionaler SD-loser Betrieb seit beta88.
- `devxiao1` – Node, zuletzt unter `http://192.168.0.3/`, **SD vorhanden**.
- Adressen sind historische Testwerte, keine festen Geräteidentitäten. Für Aufträge Node-ID/Boot-ID/Job-Sequenz verwenden.
- Vergangene Messung: 15/15 signierte Verbindungs-Probes erfolgreich, 0 Retry, HTTP-Fehler 0 (damaliger beta88-Stand); damit **kein** Nachweis aller späteren Änderungen.
- Zentraler SD-Wipe wurde einmal als erfolgreich gemeldet; korrekte frische Kapazitätsmessung und Wipe während einer aktiven Aufnahme wurden danach nicht abschließend nachgewiesen.
- Compilerfehler beta98 (isoliertes `"` in webconfig.cpp), beta102 (falsches `Content-Disposition`-Quoting) sind in beta99 bzw. beta103 behoben worden. Die `SD.h`-Mehrfachbibliothek-Ausgabe der Arduino-IDE ist lediglich informativ.

## 3. Wo liegt was?

### Safety & Security (NEU - 2026-10-16)
- **`CLAUDE.md`** – **KI-Entwickler-Referenz** - Vollständige Architektur, alle Module, Risiken
- **`FIX_REPORT_V3.md`** – Vollständiger Safety-Fixes-Report (13 Fixes V1+V2+V3)
- `FIX_REPORT_V2.md` – V2-Fixes-Report (Option A + Option B)
- `FIX_REPORT.md` – V1-Fixes-Report (Quick Wins)
- `heap_monitor.h/.cpp` – Heap-Fragmentierungs-Monitoring (alle 60s)

### Core Documentation
- `CHANGELOG.md` – versionsbezogene Historie und Fehlerkorrekturen.
- `CLUSTER_ARCHITECTURE.md` – Protokolle, Rollen und Entscheidungen (lange technische Historie).
- `WIEDEREINSTIEG_SENSORFORGE.md` – **diese** schnelle und verbindliche Übergabe.
- `README.md` – Features, Entwicklungsregeln, Safety-Status

### Code-Module (mit V3-Verbesserungen)
- `storage_guard.h/.cpp` – SD-Zugriffskontrolle, SD-Sperren über Besitzer-Bits (beta153)
- `recorder.h/.cpp` – Recording-Interface
- `cluster.cpp`, `cluster_jobs.*` – Cluster-Runtime, signierte Befehle, Jobzustände, Statusmeldungen.
- `cluster_capture.h/.cpp` – zeitgesteuerter Capture-/PSRAM-Medienpfad + **Array Bounds Defense** (V3)
- `streamer.cpp` – RTSP/HTTP-Streaming + **Timer Overflow Protection** (V3)
- `sync_api.cpp` – REST API + **Integer Overflow Protection** (V3)
- `mkv_writer.cpp` – MKV Container + **Division by Zero Protection** (V3)
- `recording_write_buffer.cpp` – Write-Behind + **Mutex Deadlock Prevention** (V3)
- `webconfig_cluster.cpp` – Coordinator-Aktionen, Capture-Countdown, Fertigstellungsbericht und Medienlinks.
- `webconfig.cpp` – Node-Weboberfläche, Betriebsmodus-Banner, JPEG-Download `/capture_media`.
- `sensorforge_version.h` – Versionskennung; bleibt bei diesem reinen Dokumentationsnachtrag unverändert.

## 4. Funktionsstand und Grenzen

| Bereich | Stand beta103 | Was noch nachzuweisen/zu bauen ist |
|---|---|---|
| Coordinator / Nodes | Discovery, Rollen, signierte Unicast-Aufträge, ACK-/Jobstatus vorhanden | Langzeit-/Lasttest, Neustart-/Ausfallverhalten |
| Sammelaktionen | Probe, Sync, Reboot, Shutdown, Drone-Umschaltung, SD-Wipe in Node-Auswahl | Einzelergebnis unter allen Fehlerfällen überprüfen |
| Betriebsmodus | Aus, Recording, Power Shooter, Kombination, Streamer, Drone; Status-Banner mit 5-s-Polling | UI/Moduswechsel am Gerät vollständig verifizieren |
| Drone | passiver Bereitschaftsmodus, ohne autonome Aufnahmen/Motion/Powershooter, Sleep-Sperre | Kamera-Owner/Priorität gegenüber Stream/Vorschau |
| Zeit-Capture | Signierter UTC-Einzelfotojob, Standard „in 10 s“, optional fester UTC-Termin | Browser-Zeitbasis statt Coordinator-Zeit für relative Planung; tatsächlicher Belichtungsbeginn |
| Countdown | rot pulsierend bis Solltermin, längerer grüner Sollzeitpunkt-Impuls | Grün ist **keine** Node-Erfolgsmeldung |
| Fertigstellungsbericht | Auftragsbezogene Node-Zustände; UUID, Software-Zeitstempel, Größe, Link nach erfolgreichem Abschluss | Begrenzter RAM-Jobverlauf (16), Browser-Sitzung flüchtig, Fehlerfälle testen |
| Medien | Bis zu drei JPEG-RAM-Slots derzeit, jede Aufnahme eigene UUID, Abruf per Node-HTTP | Speicherkapazität dynamisieren, Download-/Authentifizierungs-End-to-End-Test |
| Sequenz/Video/GPIO | Architekturabsicht, keine fertige Ausführung | Scheduler/Executor ergänzen |
| Firmware-Verteilung | Nicht implementiert | Auf später verschoben |

### PSRAM-Medienregel (ausdrücklich verbindlich)

Sobald ein Node **einen neuen Capture-Job akzeptiert**, wird der bisherige PSRAM-Bildbestand **gelöscht**. Danach besitzt dieser Job den Speicher exklusiv: **kein Überschreiben/Rollover** während dieses Jobs. Beim Erreichen der verfügbaren Slot- oder Bytegrenze unterbleiben alle übrigen Bilder dieses Jobs; bereits aufgenommene bleiben erhalten. Nodes dürfen unterschiedliche Speicherkapazitäten besitzen. Der **aktuelle Executor ist aber nur Einzelfoto**, keine Mehrbild-Sequenz. Ein neues akzeptiertes Kommando oder Neustart macht bisherige Links ungültig. Das Löschen vor neuem Job ist **destruktiv** und muss für Wiederholungs-/Fehlerfälle überprüft werden.

### Medienidentität, Zeit und Abruf

- **Capture-Job-ID** identifiziert den gemeinsamen Aufnahmeauftrag; **Media-UUID** identifiziert **jedes** einzelne JPEG (später auch Video). Nicht vermischen.
- Metadaten: Zielnode, Auftragsbezug, geplanter UTC-Zeitpunkt, gemessener **Software-Dispatchzeitpunkt**, ggf. Zeitunsicherheit, JPEG-Größe, Aufnahmestatus und Abrufort.
- Node-URL-Schema: `http://<node-ip>/capture_media?uuid=<media-uuid>`. Die UUID ist **keine Autorisierung**; bestehende Web-Authentifizierung muss gültig sein. Netz-/IP-Änderungen sowie PSRAM-Verlust machen Links ungültig.
- Der Coordinator empfängt authentifizierte Status-/Metadaten, **nicht das JPEG automatisch**. Späterer Organisator/Abrufdienst kann den Download planen. Bisher keine dauerhafte Persistenz des Berichts.
- **Erfolg des Capture-Auftrags** bedeutet erfolgreiches JPEG im Node-RAM laut bestätigter Node-Meldung, **nicht** nachgewiesene Synchronizität des CMOS-Sensors, SD-Persistenz oder erfolgreiche Übertragung.

## 5. Präzisions- und Scheduler-Architektur

- Jede Aktion erhält unabhängig vom Typ einen Sollzeitpunkt in **UTC**. Die Berechnung „in X Sekunden/Minuten“ setzt derzeit an der Browser-Uhr an (beta94); **Verbesserung:** Coordinator-Clusterzeit als Autorität für die Ableitung des Termins.
- Alle Nodes erhalten denselben Sollzeitpunkt **vorher** per signiertem Job und lösen dann autonom anhand ihrer jeweils möglichst gut synchronisierten **einzigen Clusterzeit** aus.
- Für Einzelfoto: `PHOTO`. Später `PHOTO_SEQUENCE`, `VIDEO_START` und `GPIO_SET` als unterschiedliche Executor-Typen auf **derselben** Scheduler-/UTC-Abstraktion.
- Hohe Software-Priorität ersetzt keine sensorinterne Belichtungssteuerung: `esp_camera_fb_get()`-Timing, Frame-Buffering, Sensor-VSYNC und Belichtungsstart sind zu vermessen. Kein Mikrosekunden-Genauigkeitsversprechen.
- Vorhandene Kamera-Konkurrenz durch Recorder, Streamer, Vorschau bleibt als offene Prioritätsintegration; niemals parallele ungeschützte Kameratreiber-Zugriffe einbauen.

### IR-Sync-Dokumente des Projekts

User-Referenzen: `00_SYNC_SENDER_BESCHREIBUNG.txt`, `00_SYNC_CAMS_BESCHREIBUNG(2).txt`. Angedacht sind 10-µs-IR-Pulse bei 10 Hz und Empfänger BPW34/MCP6022/LM393P. **Es wird keine zweite Capture-Zeitbasis eingeführt.** Die spätere IR-Messung verbessert die bereits verwendete gemeinsame Uhr. Der spätere Kurz-Wiedereinstieg nennt für Sender/Empfänger GPIO4; die ausführliche ältere Senderzeichnung an einzelnen Stellen GPIO2: **vor Hardwareanschluss Pinbelegung gegen reale Boardkonfiguration prüfen** (GPIO4 kann anderweitig belegt sein). Diese IR-Hardware ist noch nicht als fertig oder getestet anzunehmen.

## 6. Installations-/Build-Prozedur

1. **Vollständigen Basis-Source und sämtliche nachfolgenden Deltas in Versionsfolge** herstellen. Ein Delta-ZIP allein ist **kein vollständiger Sketch**. Bestehendes Projekt mit beta103 als Ausgangspunkt verwenden; keine Quellstände von unterschiedlichen Betas mischen.
2. Dieses Paket enthält **nur** die drei Dokumentationsdateien, keine Änderung an Firmware/Web/Protokoll/Version.
3. Vor Flashen **Arduino-ESP32 / XIAO ESP32-S3** mit den real verwendeten Einstellungen kompilieren; die vorliegenden Syntax-/ZIP-Checks sind kein Ersatz für den C++-Build.
4. Für Protokoll-/Nodeänderungen Coordinator und Node kompatibel aktualisieren. Für rein Coordinator-UI-Änderungen kann ein einseitiges Update genügen (nur nach expliziter Versions-/Protokollprüfung).
5. Nach Flashen: Versionskennung, Rolle, Boot-ID, SD-Modus, Heap, Cluster-Sichtbarkeit prüfen; dann Auftrags- und Capture-Test.

## 7. Konkreter nächster Testplan (zuerst)

1. **Build:** beta103 vollständig für ESP32-S3 kompilieren; reale Compilerdiagnosen sammeln.
2. **Regression:** Beide Geräte starten; devxiao2 ohne SD bleibt verfügbar und löst keine fortlaufenden SD-Recovery-Schleifen aus. Devxiao1 mit SD wird erkannt.
3. **Drone:** Auf devxiao1 via Betriebsmodus setzen, lokales Status-Banner und Coordinator-Zustand prüfen; keine autonome Aufnahme durch Motion/Power Shooter, kein unbeabsichtigter Sleep; zurückschalten verifiziert Normalmodus.
4. **Capture Single:** Node devxiao1 auswählen; Auftrag „in 10 Sekunden“ (genügend Vorlauf) senden; ACK, Countdown, roten/grünen UI-Impuls, signierte JPEG-Abschlussmeldung, UUID und Software-Zeitstempel kontrollieren.
5. **Download:** Link am Node öffnen **mit gültiger Web-Authentifizierung**, `image/jpeg`/Bildinhalt/Dateiname prüfen, währenddessen Stabilität/Heap beobachten.
6. **No rollover:** Zweiten Job ausführen; altes UUID-Objekt darf nicht mehr als vorheriges JPEG abrufbar sein. **Nicht** als Test einer noch nicht implementierten Bildsequenz interpretieren.
7. **Fehlerfälle:** Node offline, zu wenig PSRAM, Kamera durch Stream/Recorder belegt, Capture zu spät, unzureichend synchronisierte Uhr; UI darf nie „HTTP angenommen“ mit „JPEG fertig“ gleichsetzen.
8. **Abschluss:** Tatsächlichen Hardwaretest samt Logs dokumentieren; erst danach Präzisions-/Prioritäts- und Sequenzfunktionen erweitern.

## 8. Offene Risiken / technische Schulden (Priorität)

**P0 – Vor weiterer komplexer Funktionalität:** vollständiger Compile beider Builds, grundlegender JPEG-Download-/UUID-/No-Rollover-Hardwaretest; SD-Zustand nach Wipe bei devxiao1 überprüfen.

**P1 – Für sichere synchronisierte Aufnahmen:** Kamerabesitz/Kamera-Präemption, Timing-/Versatzmessung einschließlich Sensor-VSYNC, zuverlässige Coordinator-Zeit statt Browser-Uhr für relative Jobtermine, Abbruch/Timeout und Task-Priorisierung.

**P2 – Ausbau:** Sequenzexecutor mit variabler PSRAM-Kapazität und eindeutiger UUID pro Frame; ein Ergebnis **pro Medium** im Bericht, eventuelle mehrteilige Signalmeldung statt nur letzter Job-Metadaten; später Video-/GPIO-Terminierung, Medienabruf-/Transfer-Orchestrierung, Berichtspersistenz, Firmware-Pool.

**Wichtig:** Der derzeitige Jobstatus kann nur begrenzt viele Einträge halten, die Fotodaten sind flüchtig. Es gibt **keine bestätigte End-to-End-Hardware-Abnahme von beta103**; keine stillschweigende Produktivfreigabe.

## 9. Für den nächsten Chat

Neuen Chat mit diesem Paket beginnen; möglichst den **vollen Sketch auf beta103** plus die beiden Original-IR-Sync-Beschreibungen beilegen, damit nicht nur die Historie, sondern der reale Quellcode vorliegt. Als Kurzprompt:

> Wir arbeiten an SensorForge v87-beta105 weiter. Bitte zuerst `WIEDEREINSTIEG_SENSORFORGE.md`, `CLUSTER_ARCHITECTURE.md` und `CHANGELOG.md` lesen. Zwei XIAO ESP32-S3: devxiao2 Coordinator ohne SD, devxiao1 Node mit SD. Signierter Cluster, passiver Drone Mode, UTC-Einzelfotojob, JPEG im PSRAM mit UUID und direktem Node-Link. Ein neuer akzeptierter Capture-Job leert den Bildspeicher, innerhalb eines Jobs kein Rollover. Bevor neue Funktionen ergänzt werden, bestehende Hardwaretests und Risiken beachten. Firmwareänderungen bitte nur als Delta-ZIP geänderter Dateien mit Dokumentationsnachtrag.


### Update beta104: Anzeige der Capture-Zeit
- Der Coordinator-Webclient liest für Zeitplanung die gültige `cluster_time.utc_us` aus `/cluster_status` statt `Date.now()` vom Computer. Gilt für relative Zeiten und die Prüfung fixer UTC-Zeiten. Bei fehlender/ungültiger Clusterzeit wird kein Auftrag verschickt.
- Der Client verankert diese UTC-Zeit anhand der Mitte der HTTP-Laufzeit an `performance.now()`; der Countdown läuft monoton ohne Abhängigkeit von späteren PC-Uhränderungen. HTTP-Transport und ungewisse Abfragephase begrenzen die Anzeigepräzision; dies ist **nur eine Näherung der Coordinator-Clusterzeit**, kein gemessener Auslöse- oder Belichtungszeitpunkt.
- Der Countdown startet bei der ersten erfolgreichen HTTP-Auftragsannahme; Grün markiert weiter nur den Soll-Termin. Der signierte Medienabschlussbericht ist davon unabhängig.
- Kein Wechsel der Capture-Protokollfelder; Node-Firmware und Kamera werden nicht geändert. Auf Coordinator beta104 installieren; Node kann zunächst beta103 bleiben.
- 5 eingebettete JS-Blöcke mit Node.js `--check` geprüft, ZIP-Integrität geprüft. Kein vollständiger Arduino/ESP32-Compile und kein Hardwaretest.


## Nachtrag v87-beta105 – Unveränderliche Capture-Zeiten (2026-10-10)

**Aktueller Stand: v87-beta105** (Delta auf beta104). Annahme eines UTC-Capture-Auftrags: Zeit einmalig aus lokaler Cluster-UTC nach monotonic ESP-Timer umrechnen; danach für diesen Job **keine** Uhr-/Sync-Nachregelung. NTP/SNTP und Cluster-Sync bleiben global unabhängig aktiv, verschieben aber den schon geplanten Shot nicht. Zeitstempel aus eingefrorener Abbildung, kein Belichtungsbeginn. Standard 10 Sekunden; gültiger Vorausbereich 5 Sekunden bis 30 Minuten im Browser, 2 Sekunden bis 30 Minuten Coordinator, 1,5 Sekunden bis 30 Minuten Node (Netzwerklaufzeit berücksichtigt). Job-Timeout 30 Minuten 30 Sekunden. Für einen künftigen gemeinsamen Capture von GPIO/Video/Sequenzen monotone Deadline wiederverwenden.

**Empfohlener Test:** Beide Geräte aktualisieren; 10-Sekunden- und 3-Minuten-Capture testen; während Wartephase kontrolliert NTP-/Cluster-Zeitänderungen beobachten und überprüfen, dass die geplante monotone Triggerzeit nicht springt. Report/JPEG/UUID prüfen. Aufnahme-Zeitgleichheit und Shutter-Genauigkeit sind damit noch nicht physisch nachgewiesen. Vollständiger ESP32-Build offen.

### Audit-Paket 4 – Zwischenstand
- Recording-Write-Behind: Startup-Race zwischen `xTaskCreatePinnedToCore()` und dem Setzen von `taskHandle_` durch einen Start-Handshake behoben (`recording_write_buffer.cpp`).
- Nicht als geprüft markieren: Task-Ende-Freigabe, SD-Wipe unter aktiver Recorder-Last, Power-Shooter-Abläufe und PSRAM-Limits auf Hardware. Weiterer Audit und ESP32-Compile erforderlich.
- Verbindliche Basis: Original v87-beta105 **plus kumulative Pakete 1–3 und Paket 4**; vorhandene Funktionen bleiben erhalten.


### Audit-Paket 5b – SD-Wartungsreservierung (2026-10-11)
- `web_sd_maintenance.cpp`: Ein angenommener Cluster-Wipe reserviert den SD-Wartungspfad nun auch gegenüber lokalem Wipe/Format, Secure-Erase und SD-Benchmark. Zuvor sperrte `g_recordingStartBlocked` lediglich neue Aufnahmen, aber nicht die lokalen Wartungsstarts.
- Die Cluster-Ausführung räumt `g_clusterWipe.active` vor dem eigenen `performSdMaintenance(SD_MAINT_WIPE)` ab; dadurch blockiert die zusätzliche Admission-Sperre nicht den reservierten Auftrag.
- Statische Prüfung durchgeführt; ein vollständiger ESP32-Build und Hardwaretests sind weiterhin ausständig. Allgemeine Parallelzugriffe, Recovery-Operationen, Power-Shooter-Zustände und PSRAM-Lastverhalten bleiben Prüfgegenstand.


### Audit-Paket 5d – aktueller Stabilisierungsstand (2026-10-11)
- Ausgangsbasis unverändert v87-beta105 + kumuliertes Paket 5c.
- `web_sd_maintenance.cpp`: SD-Benchmark bei gesetzter Wartungssperre **vor** SD-Metadatenzugriff mit HTTP 409 abweisen; Busy-Status berücksichtigt auch `g_storageLocked`.
- Noch offen: vollständiger ESP32-S3-Compile, SD-Parallellast/Power-Shooter-Zustandswechsel, PSRAM-Grenzwerte und echte Hardwaretests. Keine Stable-Freigabe.

### Stabilisierung Audit 5e (2026-10-11)
- `sensorforge.ino`: interner Sparse-MKV-Pufferflush hat jetzt selbst einen SD-/Recording-Startsperren-Guard. Bei Ablehnung bleiben gepufferte Bilder im RAM.
- **Offen:** vollständiger ESP32-Compile; Task-/PSRAM-Stresstests, konkurrierende SD-Leser/Schreiber, Power-Shooter-Moduswechsel, Drone-/API-Sicherheitsprüfung. Keine Stable-Freigabe.

### Fortsetzung Audit Paket 5f (2026-10-11)
- **Korrigiert (P1):** Cluster-Wipe-Reservierung wird während Recorder-Finalisierung und Ausführung nicht mehr vorzeitig gelöscht. Lokale Wartung wird dadurch nicht zwischen Reservierung und `g_storageLocked` zugelassen.
- **Nicht erledigt:** vollständige Analyse paralleler SD-Nutzer und Blockade-Recovery für SD-Drain-Task; danach Power Shooter/PSRAM sowie Cluster/Drone/API prüfen.
- **Validierung:** statische Quelltext- und Archivprüfung; weder vollständiger ESP32-S3-Compile noch Hardwaretest.


### Audit-Paket 5g (2026-10-11)
- `webconfig.cpp`: Schutz gegen pauschales Löschen der SD-Sperre durch den Mikrofon-Test bei zwischenzeitlich gesetzter Cluster-Wipe-Reservierung.
- Offen (P1): atomare Koordination sämtlicher SD-Zugriffe; blockierte Drain-I/O; Power Shooter und PSRAM unter Last.
- Noch nicht durchgeführt: vollständiger ESP32-Compile, Integrations- und Hardwaretests.

### Audit-Paket 5h (2026-10-11)
- `web_sd_maintenance.cpp`: Cluster-Wipe wird nicht mehr angenommen, während `g_recordingStartBlocked` bereits durch andere Abläufe gesetzt ist.
- Weiter offen (P1): atomare SD-Ressourcenkoordination über alle Tasks, begrenzte Recovery bei dauerhaft blockierter SD-I/O. Als nächste Prüfgegenstände Power Shooter/PSRAM sowie API/Drone Mode.
- Auslieferung als kumulatives Delta auf Original v87-beta105; noch keine ESP32-Kompilation/Hardwaretests.


### Paket 5i: Sync-API-SD-SPI-Remount gegen Cluster-Wipe-Reservierung abgesichert. Offen: atomare SD-Ressourcenkoordination, blockierende I/O, Power Shooter/PSRAM, Vollbuild und Hardwaretests.

### Paket 5m (2026-10-11): SD-Besitzmechanismus – erste Anbindung
- Cluster-Wipe nutzt jetzt zusätzlich ein atomisches Lease-Ticket; Freigabe erfolgt erst nach dem Wipe. Die Legacy-Sperren bleiben bestehen.
- Offene P1-Aufgaben: alle SD-Clients migrieren, laufende I/O und blockierte Drain-Tasks absichern; Power-Shooter/PSRAM prüfen.
- Kein vollständiger ESP32-Compile oder Hardwaretest; **keine stabile Freigabe**.


### Stabilisierung Paket 5n (2026-10-11)
Secure Erase und Cluster-Wipe besitzen jetzt konkurrierende atomare Leases; der Secure-Erase-Job gibt sein Ticket bei Abschluss und im Start-Rollback frei. Paket 5n setzt Paket 5m voraus. Offen: alle übrigen SD-Clients migrieren, Race-/Recovery-Tests, Power Shooter, PSRAM, ESP32-Compile und Hardwaretests.

## Paket 5o – Zwischenstand
Lokale Formatierung/Wipe und SD-Benchmark wurden in den Lease-Controller eingebunden. Im Konfliktfall werden Operationen abgelehnt; Scoped-Leases verhindern Leaks auch bei vorzeitigem Rücksprung. Weiter offen: SPI-Remount, übrige SD-Nutzer, Recovery und vollständiger ESP32-Build plus Hardwaretests.

### Audit-Paket 5q – Recorder-Start und SD-Lease (2026-10-11)
- `recorder.cpp`: `recorderStart()` verweigert neue Aufnahmen auch bei aktiver atomarer SD-Wartungslease (`webSdAdmissionController().busy()`). Vorher wurden nur die kooperativen Flags geprüft; die Reihenfolge Lease-vor-Flag ließ ein kurzes Zulassungsfenster.
- Diese Ergänzung ist **Defense-in-Depth**, kein vollständiger Ausschluss laufender Recorder-I/O: der Start prüft die Lease bislang nur einmal vor den Dateisystemzugriffen. Eine atomare Recorder-Besitzerlease bzw. Drain-/Finalize-Quiescence bleibt P1.
- Keine Änderungen an bestehendem Aufnahmeformat, Capture-Timing oder Power Shooter. Nur statische Strukturprüfung; ESP32-Compile und Hardwaretests offen.

### Audit-Paket 5r – atomarer Recorder-Dateistart (2026-10-11)
- `recorderStart()` reserviert jetzt vor jeglichem Dateisystemzugriff eine kurzlebige `RecorderStart`-Lease und hält sie bis zum Ende des Startpfads, auch bei Fehlern. Dadurch kann keine bereits migrierte Wartung/Remount-Operation zwischen Admission-Prüfung und Dateiöffnung reservieren.
- Die bisherigen Flags werden nach Erwerb der Lease erneut geprüft. Bereits laufende Aufnahmen und ihre Schreib-/Finalize-Pfade werden **noch nicht** durch dieselbe Lease geschützt. Die Änderung ist bewusst auf den Start begrenzt; ein atomarer Schutz der gesamten I/O-Lebensdauer und die Migration weiterer SD-Nutzer bleiben P1.
- Host-C++-Test des Admission-Controllers; vollständiger ESP32-Compile und Hardwaretests offen.

### Stand Audit 5s (2026-10-11)
- P1 weiter offen: gemeinsamer atomarer Übergang vom aktiven Recorder zu exklusiver SD-Wartung einschließlich Drain-Task-Quiescence. Die Start-Lease allein reicht nicht. Eine langfristige exklusive Recorder-Lease wäre mit vorab akzeptierten Cluster-Wipes unvereinbar. Ausarbeitung: `SD_RECORDER_HANDOFF_AUDIT.md`.
- Paket 5s enthält ausschließlich Dokumentation, keine Laufzeitänderung. Firmware-Compile/HW-Tests weiter offen.
