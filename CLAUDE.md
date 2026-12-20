# ExaPan Sensor (früher SensorForge) - KI-Entwickler-Referenz

**Name:** Sichtbarer Produktname seit v88-beta193 ist **ExaPan Sensor**. Im Code, in Dateien und Kennungen bleibt `sensorforge`/`SENSORFORGE`; die Krypto-/Protokollkennungen (`SENSORFORGE-HWID-V1`, `SENSORFORGE-STORAGE-*`, `SENSORFORGE-SD-ENC-V1`, `SENSORFORGE-CONFIG-SECRETS-V1`, `SensorForgeCluster*V*`, `SensorForge/ESP-NOW/time/HMAC/v1`, Header `X-SensorForge-*`, ONVIF-Tokens, MJPEG-Boundary) **nie ändern**.

**Version:** v88-beta190 (Stand: 2026-10-27; erste stabile Version v87 am 2026-10-27, seither Release 88)
**Projekt:** ESP32-S3 Kamera/Sensor-Firmware mit Cluster-Betrieb
**Code-Basis:** ~131.000 LOC C++/Arduino in 201 Dateien
**Aktueller Stand, Geräte, offene Punkte:** Kopfabschnitt von `WIEDEREINSTIEG_SENSORFORGE.md`, Details je Version in `CHANGELOG.md`
**Safety Status:** 13 Critical Fixes implementiert (V1+V2+V3)

---

## PROJEKT-ÜBERSICHT

SensorForge ist eine professionelle ESP32-S3 Embedded-Firmware für:
- Autonome Event-Aufnahme (PIR, Radar, Image-Motion)
- RTSP/HTTP-Streaming
- Verteiltes Cluster-System (ESP-NOW basiert)
- WebConfig UI + REST API
- Security: ECDSA-Lizenzen, Firmware-Signierung, AES-Verschlüsselung

**Unterstützte Hardware:**
- Seeed XIAO ESP32S3 Sense (aktiv, Coordinator-fähig)
- Freenove FNK0085 ESP32-S3 WROOM
- diymore ESP32-S3 CAM mit OV5640 (`BOARD_DIYMORE_S3CAM`, Freenove-Pinbelegung, nur Cluster-Node)

**Build-System:** Arduino-ESP32 3.3.12 / ESP-IDF 5.5.5

---

## ARCHITEKTUR-ÜBERSICHT

### Entry-Point
**Datei:** `sensorforge.ino` (443 KB, ~10.500 Zeilen)
- `setup()`: Hardware-Init, Config-Load, Netzwerk-Start
- `loop()`: Kooperatives Multitasking mit `delay(1)` yielding

### Modul-Gruppen (65+ Module)

#### Core-System
- `board_config.h` - Compile-Zeit Board-Auswahl (XIAO/Freenove)
- `config.cpp/h` (268 KB) - Zentrale Konfiguration, Priorität: SD → LittleFS → Defaults
- `logger.cpp/h` - Persistent SD-Logging + Console
- `heap_monitor.cpp/h` - **NEU (V2):** Heap-Fragmentierungs-Monitoring (alle 60s)

#### Storage-Layer (3-stufig)
```
Container (AVI/MKV)
    ↓
PSRAM Write-Behind (RecordingWriteBufferedFile)
    ↓
Encryption (SFENC1: AES-256-GCM)
    ↓
Physical (SD/LittleFS)
```

**Kritische Dateien:**
- `recording_storage.cpp/h` - Verschlüsselte Datei-Abstraktion
- `recording_write_buffer.cpp/h` - Asynchroner Drain-Task (FreeRTOS) + **Mutex Deadlock Protection (V3)**
- `avi_writer.cpp/h`, `mkv_writer.cpp/h` - Container-Formate + **Division-by-Zero Protection (V3)**
- `storage_guard.cpp/h` - SD-Sperren `g_storageLocked`/`g_recordingStartBlocked` über Besitzer-Bits (`sdGateAcquire/Release`, beta153)
- `recorder.cpp/h` - Recording-Interface
- `sd_admission_controller.h` - **PROTOTYP**, atomare Arbitrierung (⚠️ NICHT vollständig integriert)

#### WebConfig & UI (15 Module)
- `webconfig.cpp` (669 KB!) - Haupt-Interface
- `webconfig_wifi.cpp`, `webconfig_audio.cpp`, `webconfig_cluster.cpp`, etc. - Sub-Module
- `webplayer.cpp` (192 KB) - Browser-Player
- `web_sd_maintenance.cpp` (184 KB) - SD-Wartung
- `sd_card_erase.cpp/h` - Secure Erase per Löschbefehl der Karte + Markierungsprüfung, Rückfall Überschreiben (beta190)
- `web_csrf.cpp` - CSRF-Protection
- `webconfig_support.cpp` - Hilfe & Support (`/support`, „?“ im Seitenkopf), Diagnosepaket-ZIP (`zip_stream_writer.h`); Links zu care.exapan.net in `support_links.h` (beta194)

#### Cluster-System (18 Module, **Experimentell**)
- `cluster.cpp` (220 KB) - Coordinator-Wahl, Resource-Announcements
- `cluster_espnow_radio.cpp` (91 KB) - ESP-NOW Transport, Two-Way-Ranging
- `cluster_capture.cpp` - UTC-terminierte Foto-Jobs + **Array Bounds Defense-in-Depth (V3)**
- `cluster_jobs.cpp` - Signierte Remote-Befehle (Ed25519)
- `cluster_beacon_sync.cpp/h` - Zeitsignal-Modell (Hüllkurve, Versatz + Gangabweichung)
- `cluster_hw_time_*` (10 Dateien) - GPIO-Testimpuls bei Capture + passives Freenove-Messgerät
- `cluster_firmware_rollout.cpp` / `firmware_cluster_update.cpp` - Firmware-Update übers Cluster (Coordinator-Rollout, Node-Download, beta158)
- `cluster_shot_archive.cpp` - Coordinator sammelt die Bilder eines Shots als ZIP auf seiner SD (beta188)
- `cluster_groups.cpp` - Gruppen-/Montageverwaltung (SFG1)
- `webconfig_cluster_license.cpp` - Lizenzen im Cluster: Hardware-IDs, Sammeldatei mit IL1-Codes verteilen (beta194)
- `camera_profile_store.cpp`, `camera_power.h`, `camera_thumbnail.cpp` - Kameraprofil je Sensortyp, Kamera-Standby im Drone Mode, Kleinbilder
- `streamer.cpp/h` (105 KB) - RTSP/RTP-JPEG, HTTP-MJPEG + **Timer Overflow Protection (V3)**
- `sync_api.cpp/h` (136 KB) - REST API `/api/v1` + **Integer Overflow Protection (V3)**

#### Sensoren & Motion
- `image_motion.cpp/h` (53 KB) - 20x15 Grid, adaptive Schwellen, State-Machine
- `radar.cpp/h` (87 KB) - LD2410S UART-Treiber, 16-Gate Energie-Monitoring
- `audio_capture.cpp/h` - PDM/I2S Backend-Abstraktion

#### Security & Licensing
- `license.cpp/h` - ECDSA P-256 Board-Bound Activation (TRIAL/DEMO/FULL)
- `license_il1.cpp/h` + `il1.c/h` - Lizenzformat IL1 (itakka LicenseCare, unveränderte Kopie aus `itakka_licensecare/client_c`); gespeicherte SF1/SF2-Codes gelten weiter (beta192)
- `firmware_security.cpp/h` - ECDSA-P256 .sfw-Prüfung (Format 2: Board + Release signiert, Downgrade-Schutz)
- `recording_crypto.cpp/h` - SFENC1-Container (AES-256-GCM)

#### Netzwerk & Streaming
- `streamer.cpp/h` (105 KB) - RTSP/RTP-JPEG, HTTP-MJPEG
- `onvif.cpp/h` (53 KB) - ONVIF Discovery & SOAP Services
- `sync_api.cpp/h` (136 KB) - REST API `/api/v1`

### FreeRTOS-Tasks

| Task | Stack | Prio | Core | Zweck |
|------|-------|------|------|-------|
| loopTask | 8192 | 1 | 1 | Arduino Main-Loop |
| (Audio) | 4096 | - | - | I2S → PSRAM Ring-Buffer |
| sf_recording_io | 8192 | 1 | 0 | PSRAM → SD Write-Behind |
| SyncSDRead | 4096 | 1 | 0 | SD-Download-Pipeline |

### Hardware-Peripherie

| Interface | Verwendung | Status |
|-----------|------------|--------|
| DVP (8-bit) | OV2640/OV3660 Kamera | Produktiv |
| SPI (20 MHz) | SD-Karte | Produktiv |
| WiFi 802.11n | STA/AP, HTTP, RTSP, ESP-NOW | Produktiv |
| UART1 (115200) | LD2410S Radar | Produktiv |
| I2C | DS3231 RTC, AT24C32 EEPROM | Produktiv |
| I2S/PDM | Audio (16 kHz, 16-bit) | Produktiv |
| PSRAM (80 MHz) | Buffers (~4 MB) | Produktiv |
| GPIO | PIR, Magnet-Switch, LED | Produktiv |

### Speicher-Layout

**PSRAM:**
- Camera Framebuffer: 2x ~100-400 KB
- Audio Ring-Buffer: 256 KB - 1 MB
- Recording Write-Behind: 256 KB
- Cluster Capture-Media: bis ~3 MB

**Flash (8 MB):**
- app0/app1: 2x 3,75 MB (0x3C0000, OTA-fähig) aus `partitions.csv` im Sketch-Ordner
- LittleFS: 384 KB, Coredump 64 KB (Details/Limit: `FLASH_BUDGET.md`)
- NVS: 20 KB (WiFi, License, Integration-ID)

---

## KRITISCHE RISIKEN & BEKANNTE PROBLEME

### ✅ BEHOBENE KRITISCHE RISIKEN (V1+V2+V3)

**Gesamtrisiko:** **HOCH → NIEDRIG** (13 Fixes implementiert, siehe `FIX_REPORT_V3.md`)

#### ✅ SD-Sperren (beta153 - BEHOBEN)
**Vorher:** ~40 Stellen setzten `g_storageLocked`/`g_recordingStartBlocked` direkt und stellten den gemerkten Wert wieder her; überlappende Abläufe konnten die Sperre eines anderen aufheben (SD-Benchmark setzte am Ende `false`, Mikrofontest kopierte die Aufnahmesperre in die Speichersperre). RAII-Guards waren nur im OTA-Pfad im Einsatz.
**Nachher:** Jeder Nutzer hat ein Besitzer-Bit (`SdGateOwner`), `sdGateAcquire/sdGateRelease` (storage_guard.h); eine Sperre ist zu, solange irgendein Bit gesetzt ist. Fehlgeschlagenes Remount → `SD_GATE_REMOUNT_FAULT` bis Neustart. Die beiden Flags werden nur noch in `storage_guard.cpp` geschrieben.
- heap_monitor.cpp/h: V2 - Heap-Fragmentierungs-Monitoring

#### ✅ Timer Overflow (V3 - BEHOBEN)
**Problem:** millis() Rollover nach 49 Tagen → Integer-Overflow
**Fixes:**
- streamer.cpp:1907-1918 - Stress-Test Timer-Overflow-Protection
- sync_api.cpp:1816-1833 - MB/s Berechnung Timer-Overflow-Protection
**Status:** ✅ Kritische Stellen geschützt

#### ✅ Array Bounds (V3 - BEHOBEN)
**Problem:** cluster_capture.cpp - 28 Zeilen zwischen Check und Array-Zugriff
**Fix:** cluster_capture.cpp:79-84 - Defense-in-Depth Double-Check
**Status:** ✅ Fixed

#### ✅ Division by Zero (V3 - BEHOBEN)
**Problem:** mkv_writer.cpp - mkvFps kann 0 sein
**Fix:** mkv_writer.cpp:2433-2440 - Fallback bei FPS=0
**Status:** ✅ Fixed

#### ✅ Mutex Deadlock (V3 - BEHOBEN)
**Problem:** recording_write_buffer.cpp - portMAX_DELAY = unbegrenztes Warten
**Fix:** 7x xSemaphoreTake mit 10-Sekunden-Timeout
**Status:** ✅ Fixed

#### ✅ NULL-Pointer (V1 - BEHOBEN)
**Problem:** language.cpp - tr() konnte NULL zurückgeben
**Fix:** tr() immer const char* (nie NULL)
**Status:** ✅ Fixed

### ⚠️ P0 - VERBLEIBENDE BLOCKER

#### 1. SD-Admission-Controller - Prototyp
**Status:** SD-Sperren seit beta153 über Besitzer-Bits (siehe oben); `sd_admission_controller.h` weiter nur teilweise integriert.

#### 2. Task-Lifecycle Schreibpuffer (geprüft 2026-10-25: kein Use-After-Free)
`RecordingWriteBufferedFile`: der Drain-Task meldet sein Ende über `drainExited_`, nur der Schließende löscht ihn. Hängt der Task (SD blockiert), behält das Objekt alle Ressourcen, `openWrite` verweigert ein neues Öffnen, der Destruktor wartet unbegrenzt; der 30-s-Task-Watchdog des loopTask startet das Board dann neu. Restfolge: Neustart statt Speicherfehler.

#### 3. Keine vollständigen Hardware-Tests
**Problem:** V3-Fixes statisch geprüft, kein vollständiger ESP32-Compile
**Auswirkung:** Unentdeckte Compiler-/Hardware-Fehler
**Status:** Statische Prüfung + Code-Review
**Empfehlung:** Kompilieren & Hardware-Testen (siehe `FIX_REPORT_V3.md` Testing-Sektion)

### ⚠️ P1 - HOHE RISIKEN

#### 4. Cluster-Capture - Belichtungszeit ungemessen
**Problem:** `esp_camera_fb_get()` ≠ Sensor-Belichtungsbeginn
**Auswirkung:** Cluster-Sync-Garantie unbelegbar (kein µs-Beweis)
**Status:** Monotone Deadline frozen (beta105), aber nur Software-Dispatch
**Code:** `cluster_capture.cpp`, `clusterLoop()` in `cluster.cpp`

#### 5. Kamera-Ownership (geprüft 2026-10-25)
Alle 16 `esp_camera_fb_get()`-Aufrufe laufen im loopTask (WebServer, Streamer, Cluster-Capture, Recorder, Preview); kein anderer Task greift auf die Kamera zu, und kein Aufrufer ruft zwischen `fb_get` und `fb_return` einen anderen Dienst auf (nur Netzwerk-Schreiben). Gleichzeitige `fb_get` sind damit ausgeschlossen. Wer die Kamera nutzen darf, regeln weiter kooperative Flags (`recording`, Streamer, Preview, Drone Mode).
**Regel:** Kamera nur im loopTask benutzen und während ein Frame gehalten wird keine Loop-Dienste (`webConfigLoop`, `clusterLoop`, Service-Callbacks) aufrufen.
Seit beta160 kann die Kamera im Drone Mode im Standby (Software-Power-Down) sein: jeder neue Kamera-Nutzer ruft vor `esp_camera_fb_get()` `cameraWakeForUse()` (camera_power.h) auf. Seit beta155 holt auch `/camera_frame` (Live-Bild für Bildabstimmung/Kamera-Übersicht, `clusterCaptureLiveFrame`) Bilder im loopTask, gesperrt solange `clusterCaptureProtectionActive()`. JPEG-Neukodierung über `esp_new_jpeg` (seit beta157, `camera_thumbnail.cpp`) mit `jpeg_mini_encoder` als Rückfall; nicht `fmt2jpg` (der Encoder der Kamera-Bibliothek belegt ~7 KB statischen internen RAM).

#### 6. ESP-NOW Zeitsync - µs-Genauigkeit unbewiesen
**Problem:** Hardware-Validierung fehlt
**Status:** Zeitsignal-Verfahren (beta147) auf 9 Nodes softwareseitig 8–26 µs Streuung; GPIO-Nachweis offen
**Code:** `cluster_espnow_radio.cpp` (91 KB)

### P2 - Mittlere Risiken

- Kooperative Concurrency (Race-Conditions)
- WireGuard-VPN inkompatibel (tcpip_adapter veraltet)
- Power-Shooter/PSRAM ungetestet
- Thermal-Emergency: CPU-Sensor (≥ 80 °C) und DS3231 (≥ 55 °C) je 3× in Folge; Board ohne RTC nur über CPU-Sensor geschützt

---

## BUILD-ANWEISUNGEN

### Voraussetzungen

- Arduino IDE 2.3.10
- ESP32-Arduino-Core 3.3.12
- ESP-IDF 5.5.5 (Arduino-gebündelt)

### Board-Konfiguration

**FQBN:**
```
esp32:esp32:esp32s3:
  UploadSpeed=921600
  USBMode=hwcdc
  CDCOnBoot=cdc
  CPUFreq=240
  FlashMode=dio
  FlashSize=8M
  PartitionScheme=sensorforge   # Menü via tools/install_ide_partition_scheme.sh; default_8MB prüft nur gegen 3,2 MB
  DebugLevel=none
  PSRAM=opi
  LoopCore=1
  EventsCore=1
```

**Board-Profil wechseln:**
```cpp
// In board_config.h:
#define BOARD_XIAO        // Seeed XIAO ESP32S3 Sense
//#define BOARD_FREENOVE  // Freenove FNK0085
```

### Kompilieren & Flashen

**Arduino IDE:**
```bash
./start_ide.sh
# In IDE: Sketch → Verify/Compile → Upload
```

**Manuell (esptool.py):**
```bash
esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 921600 \
  write_flash -z --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x0 build/esp32.esp32.esp32s3/sensorforge.ino.bootloader.bin \
  0x8000 build/esp32.esp32.esp32s3/sensorforge.ino.partitions.bin \
  0xe000 boot_app0.bin \
  0x10000 build/esp32.esp32.esp32s3/sensorforge.ino.bin
```

**Vollständiges Flash-Image (Factory-Reset):**
```bash
esptool.py write_flash 0x0 sensorforge.ino.merged.bin
```

### Archivierung

```bash
./make_ziparchive.sh  # → ZIPARCHIVES/sensorforge_<timestamp>.zip
```

---

## ENTWICKLUNGSREGELN

### Pflicht-Regeln (aus README.md)

1. **Immer vom vollständigen aktuellen Source-Tree arbeiten**
   - Niemals aus Gedächtnis/altem ZIP rekonstruieren
   - Basis: v87-beta105 + alle kumulativen Audit-Pakete

2. **Betroffene Implementation lesen**
   - Ownership/Lifecycle-Pfade verstehen
   - Kein Raten bei bestehendem Code

3. **Safety First**
   - Bestehendes Verhalten bewahren
   - Nie Features als "Cleanup" entfernen
   - Recording/Storage/Recovery/Security-Pfade autoritativ

4. **Additive, schmale Änderungen**
   - Narrow scope
   - Config-Keys mit sicheren Defaults kompatibel

5. **webconfig.cpp schlank halten**
   - Neue WebConfig-Features → separate Module
   - Orchestrierung-fokussiert

6. **Keine Secrets exposen**
   - Web/API/Logs sauber halten

7. **Delta-ZIP Delivery**
   - Nur geänderte/neue Dateien
   - Original-Filenames, Original-Placement
   - Keine Rename-Copies, Patches, Test-Plans

### Kritische Bereiche (VORSICHT!)

**Niemals ungeschützt anfassen:**
- SD-Zugriff (immer `webSdAdmissionController().lease()` prüfen)
- Kamera (`esp_camera_fb_get()` - Ownership prüfen!)
- FreeRTOS-Tasks (vTaskDelete-Timing!)
- Globale Flags (Race-Conditions!)

**Vor Änderungen konsultieren:**
- `CLUSTER_ARCHITECTURE.md` - Cluster-Protokolle
- `WIEDEREINSTIEG_SENSORFORGE.md` - Aktueller Stand
- `SD_RECORDER_HANDOFF_AUDIT.md` - SD-Admission-Details
- `CHANGELOG.md` - Historische Entscheidungen

---

## ZENTRALE PROGRAMMABLÄUFE

### Recording-Session
```
Motion-Detection (PIR/Radar/Image)
  → recorderStart()
    ├─ SD-Admission prüfen (webSdAdmissionController().busy())
    ├─ Container-Writer (AVI/MKV)
    │  └─ RecordingWriteBufferedFile (Drain-Task Core 0, Prio 1)
    ↓
  Loop: Frame → PSRAM → Drain-Task → SD
    ↓
  recorderStop()
    ├─ Container finalisieren
    ├─ Drain-Task beenden (vTaskDelete)
    └─ Admission freigeben
```

### Cluster-Capture (Experimentell)
**Coordinator:**
```
WebConfig → UTC-Termin (von cluster_time.utc_us)
  → SFJC1-Kommando (Ed25519-signiert)
  → UDP Broadcast
  → Countdown-UI (rot → grün)
  → Warten auf SFJCR1-Results (max 10 Retries)
  → SFJCA1-Receipt senden
  → Media-Links anzeigen
```

**Node:**
```
SFJC1 empfangen → Signatur prüfen
  → UTC → Monotonic (einmalig frozen!)
  → Kamera warm-machen (2s vorher)
  → 50ms vor Deadline: Cluster-Loop nachrangig
  → esp_camera_fb_get() → PSRAM
  → SFJCR1-Result senden (signiert)
  → Retries bis Receipt
```

**⚠️ KRITISCH:** `fb_get()`-Zeit ≠ Belichtungsbeginn!

### Sleep-Hierarchie
```
1. Thermal-Emergency (CPU ≥ 80 °C oder RTC ≥ 55 °C) → Deep-Sleep 5 Min, Weiterstart erst unter Erholungsgrenze
2. Storage-Fault → Deep-Sleep 5 Min
3. Transport-Mode → Black-Cover-Check
4. Normal → Light/Deep-Sleep
```

---

## CONFIG-SYSTEM

**Priorität:** `SD:/config.txt` → `LittleFS:/config.txt` → Defaults

**Secrets (SFSEC1-verschlüsselt):**
- WiFi-Passwörter
- Cluster-Credentials
- WireGuard Private-Key
- Recording-Encryption-Key

**Atomare Speicherung:**
```
/config.tmp → Validierung → /config.txt
```

**Wichtige Config-Keys:**
- `device_id` - Hostname
- `integration_id` - 128-bit NVS UUID (Cluster-Node-ID)
- `sleep_mode` - off | light_sleep | deep_sleep
- `cfg_recording_format` - AVI | MKV
- `cluster_id` - Cluster-Membership

**Config-Code:**
- `config.cpp` (268 KB!) - 553 Config-Definitionen
- `config_secrets.cpp` - SFSEC1-Encryption

---

## CLUSTER-SYSTEM (EXPERIMENTELL)

### Architektur

**Rollen:**
- **Coordinator:** Auto-gewählt (preferred > auto > node), aktive Epoch
- **Node:** Empfängt signierte Jobs, führt UTC-terminiert aus

**Pakete (ESP-NOW):**
- `SFD1` - Discovery Announcement (unencrypted)
- `SFC1` - Presence (HMAC-SHA256)
- `SFJC1` - Job Command (Ed25519)
- `SFJCR1` - Job Result (Ed25519)
- `SFJCA1` - Job Receipt (HMAC)
- `SFJU1`/`SFJUA1` - Firmware-Update-Auftrag/Antwort (HMAC, seit beta158)
- `SFJK1`/`SFJKA1` - Kameraprofil-Auftrag/Antwort (beta157)
- `SFJH1`/`SFJHA1` - Scharfschalten/Entschärfen für die Sofortaufnahme (beta162)
- `SFJL1`/`SFJLA1` - Lizenz abfragen/Code einspielen je Node (beta194)
- `SFG1` - Gruppenverwaltung

**Zeitsynchronisation (seit beta147):**
- Coordinator-Zeitsignal jede Sekunde (Beacon + FollowUp), Node-Modell aus oberer Hüllkurve
- Funklaufzeit alle 10 min per Hin-und-zurück-Serie (16 Austausche, RTT-Quartil-Median), sonst Cluster-Mittelwert
- Anzeige: `/cluster_coordinate` (Spalte „Zeit“, Abschnitt „Zeitsynchronisation“, CSV)
- **⚠️ GPIO-Nachweis der Auslösegenauigkeit offen**

### Jobs

**Typen:**
- Restart, Shutdown
- **Capture** (UTC-terminiert, PSRAM-Media)
- SD-Wipe, Node-Probe

**Capture-Flow:**
```
Coordinator: UTC-Termin berechnen
  → Signiertes SFJC1 Broadcast
  → Countdown-UI

Node: SFJC1 → UTC frozen → monotonic
  → Kamera armieren (2s)
  → Auslösen bei Deadline
  → PSRAM-JPEG
  → SFJCR1-Result (Status 2=Success, 3=Fail)
  → Max 10 Retries (2s Abstand)
  → SFJCA1-Receipt stoppt Retries

Download: http://<node-ip>/capture_media?uuid=<media-uuid>
```

**⚠️ LIMITIERUNGEN:**
- Belichtungsbeginn ≠ fb_get()-Zeit
- PSRAM-Rollover: Neuer Job → altes Media gelöscht
- UUID-Links flüchtig (PSRAM, IP-Wechsel)
- Max ~3 MB PSRAM-Media
- Automatischer Download zum Coordinator nur mit Häkchen „Bilder am Coordinator auf SD als ZIP sammeln“ (beta188, `/cluster_shots/`)

**Seit v87:** Aufnahme am Sensor-Bildtakt (Power-Down, Freigabe zwei Bildperioden vor dem Termin), Scharfschalten + Sofortaufnahme (200 ms Vorlauf), ZIP aller Bilder eines Shots. Gemessen: Bildanfang-Streuung je Shot ~20–150 µs (Software-/Treiberzeitstempel, kein GPIO-Nachweis). Regel OV5640: kein vertikales Kippen (halbiert die Bildrate).

---

## SICHERHEITS-FEATURES

### Kryptographie

| Feature | Algorithmus | Trust-Domain |
|---------|------------|--------------|
| License | ECDSA P-256/SHA-256 | Board-Bound (eFuse MAC) |
| Firmware | ECDSA P-256/SHA-256 | .sfw-Pakete (Format 2) |
| Recording | AES-256-GCM + HMAC | SFENC1-Container |
| Config-Secrets | SFSEC1 | Passwörter |
| Cluster | HMAC-SHA256 / Ed25519 | Jobs/Presence |

### Lizenzierung

**Modi:**
- **TRIAL:** 14 Tage / 20h Recording / 100h Streaming
- **DEMO:** 10 Starts/Tag, 1h Recording/Tag (nach TRIAL)
- **FULL/SERVICE:** SF2-Activation (ECDSA)

**Hardware-ID:** Abgeleitet von eFuse MAC (Board-Bound)

**Tools:**
```bash
python sensorforge_license_keygen.py  # Keypair generieren
python sensorforge_license.py         # License-Code erstellen
```

### Firmware-Signierung

**Format 2 (seit beta158, `firmware_package_format.h`):** 256-Byte-Kopf, ECDSA P-256/SHA-256 über die ersten 128 Byte (Image-SHA-256, Board-ID, Release). Board und Release sind damit signiert: jedes Gerät nimmt nur Pakete für sein Board und (ohne ausdrückliches „Downgrade erlauben“) keine ältere Version an. Format 1 wird abgelehnt.

**Tools:**
```bash
python3 sensorforge_firmware_sign.py sign sensorforge.ino.bin   # → .sfw (Board + Release aus Markern im Image)
python3 tools/sf_firmware_publish.py                            # sammelt Builds, signiert, manifest.json, Webserver im LAN
```

**Installationswege** (alle prüfen Signatur + Board + Version, bevor umgeschaltet wird; zentrale Stelle `firmwareSecurityHashFinishAndVerify`):
- Upload im Browser (System → Firmware), SD `/firmware/*.sfw` (Prüfsumme auch beim Flashen), Manifest-Auto-Update, **Cluster-Update** (Coordinator-Seite `/cluster_firmware`, signierter Auftrag `SFJU1`, ein Node nach dem anderen; Manifest/Pakete per https:// oder http:// nur zu privater IPv4).
- Rückfall: `verifyRollbackLater()` = true; ein neues Image wird erst nach 60 s (oder vor absichtlichem Tiefschlaf) bestätigt, ein Neustart vorher startet die alte Firmware.

**Schlüssel (seit beta195):** Produktionsschlüssel `~/.config/sensorforge/keys/sensorforge_firmware_private_PROD.pem` (außerhalb des Repos). `firmware_public_key.h` = Schlüsselbund PROD + übergangsweise DEV (`SENSORFORGE_FIRMWARE_TRUST_DEV_KEY`, vor dem Verkauf auf 0). `sf_firmware_publish.py` signiert bis v88-beta195 mit DEV, danach mit PROD.

**⚠️ Nicht implementiert:**
- Secure Boot
- Flash Encryption
- Hardware-Anti-Rollback (eFuse); der Versionsschutz ist reine Software

---

## DEBUGGING & DIAGNOSTIK

### Logging

**Logger-System:**
```cpp
logInit();                          // In setup()
logWrite("INFO", "Message");        // Sync write
// Deferred logging bei kritischen Pfaden (Wake-Latency)
```

**Log-Speicherung:**
- SD: `/LOG/*.log` (mit Rotation)
- Console: USB-Serial (timestamped)
- RAM-Buffer bei VFS-Fehler

**Debug-Modus:**
```cpp
cfg_debug_enabled = 1;  // In /config oder WebConfig
```

### Performance-Metriken

**Recording-Diagnostics:**
- Frame-Timing-Histogramme (5ms Bins)
- Weighted Pixel-Rate Guard
- Min/Max Heap während Recording

**Cluster-Diagnostics:**
- ESP-NOW Drift/Latenz-Telemetrie
- CSV-Export: `reports/*.csv`
- Capture-Timing-Breakdown

**Wake-Diagnostics:**
- Wake-to-Frame-Latency (Ziel: < 100ms)
- Sleep-Cycle-Aggregation

### Wichtige Befehle

**Git:**
```bash
./pull.sh   # Git pull
./push.sh   # Git add . && commit && push
```

**Tests:**
```bash
python tools/espnow_beacon_model_eval.py    # ESP-NOW Drift-Analyse
python sensorforge_onvif_test.py            # ONVIF-Tests
```

**Benchmarks:**
```bash
# In SensorForge_SD_Camera_Benchmark/:
# SD-Performance-Tests
```

---

## HARDWARE-SPEZIFISCHE DETAILS

### XIAO ESP32S3 Sense

**Pins:**
```cpp
// Presence/Motion
PIR_PIN = GPIO4 (D3)
MAGNET_SWITCH_PIN = GPIO1 (D0)

// Radar UART
RADAR_RX = GPIO44 (D7)
RADAR_TX = GPIO43 (D6)

// RTC I2C
RTC_SDA = GPIO5 (D4)
RTC_SCL = GPIO6 (D5)

// Audio (Onboard PDM)
MIC_CLK = GPIO42
MIC_DATA = GPIO41

// SD SPI
SD_CS = GPIO21
SD_SCK = GPIO7
SD_MISO = GPIO8
SD_MOSI = GPIO9

// Camera DVP
XCLK = GPIO10
SIOD = GPIO40 (SDA)
SIOC = GPIO39 (SCL)
D0-D7 = GPIO15,17,18,16,14,12,11,48
VSYNC = GPIO38
HREF = GPIO47
PCLK = GPIO13
```

**Konflikte:**
- GPIO21: SD_CS + LED → **LED deaktiviert**

**Limits:**
- SD SPI: 20 MHz (production qualified)
- Max Recording: 4 fps @ 1024x768
- Weighted Pixel-Rate: 8M

### Freenove FNK0085

**SD:** SD_MMC 1-bit (nicht SPI!)
**LED:** GPIO2 (verfügbar)
**Radar:** GPIO41/42 (andere als XIAO)

---

## DOKUMENTATIONS-HIERARCHIE

### Pflicht-Lektüre (vor Änderungen)

1. **CLAUDE.md** - **DIESE DATEI** - KI-Entwickler-Referenz, vollständige Architektur
2. **FIX_REPORT_V3.md** - Vollständiger Safety-Fixes-Report (13 Fixes V1+V2+V3)
3. **WIEDEREINSTIEG_SENSORFORGE.md** - Aktueller Stand, Risiken, Audit-Status
4. **CLUSTER_ARCHITECTURE.md** - Cluster-Protokolle, Entscheidungen
5. **README.md** - Features, Entwicklungsregeln
6. **CHANGELOG.md** - Versions-Historie

### Spezialdokumente

#### Safety & Security (NEU)
- `FIX_REPORT_V3.md` - **Vollständiger Safety-Fixes-Report** (13 Fixes, Stand 2026-10-16)
- `FIX_REPORT_V2.md` - V2-Fixes-Report (Option A + Option B)
- `FIX_REPORT.md` - V1-Fixes-Report (Quick Wins)

#### System Architecture
- `SD_RECORDER_HANDOFF_AUDIT.md` - SD-Admission-Details (P1)
- `ESPNOW_TIME_ARCHITECTURE.md` - Zeitsync-Architektur
- `OTA_AUTO_UPDATE.md` - Auto-Update-Design
- `SENSORFORGE_API_V1.md` - REST API-Vertrag
- `FIRMWARE_SIGNING.txt` - Signatur-Prozess

### IR-Sync-Hardware (⚠️ Nicht validiert)

- `00_SYNC_SENDER_BESCHREIBUNG.txt`
- `00_SYNC_CAMS_BESCHREIBUNG.txt`

**Konzept:** 10-µs-IR-Pulse @ 10 Hz, BPW34/MCP6022
**Status:** GPIO-Konflikte, keine Hardware-Tests

---

## TYPISCHE ENTWICKLUNGSAUFGABEN

### Neue Config-Option hinzufügen

1. **config.h:**
   ```cpp
   extern int cfg_my_new_option;
   ```

2. **config.cpp:**
   ```cpp
   int cfg_my_new_option = 0;  // Default

   // In parseConfigLine():
   else if (key == "my_new_option") {
       seen.myNewOption = true;
       values.myNewOption = value.toInt();
   }

   // In serializeConfig():
   APPEND_CONFIG_VALUE("my_new_option", String(values.myNewOption));

   // In applyConfig():
   cfg_my_new_option = values.myNewOption;
   ```

3. **webconfig.cpp:**
   ```cpp
   // WebConfig-UI hinzufügen
   "<select name='my_new_option'>"
   "<option value='0'" + String(!cfg_my_new_option ? " selected" : "") + ">Aus</option>"
   "<option value='1'" + String(cfg_my_new_option ? " selected" : "") + ">An</option>"
   "</select>"
   ```

### Neues WebConfig-Modul erstellen

1. **webconfig_myfeature.h:**
   ```cpp
   #ifndef WEBCONFIG_MYFEATURE_H
   #define WEBCONFIG_MYFEATURE_H
   void handleMyFeature();
   void handleMyFeaturePost();
   #endif
   ```

2. **webconfig_myfeature.cpp:**
   ```cpp
   #include "webconfig_myfeature.h"
   #include <WebServer.h>
   extern WebServer server;

   void handleMyFeature() {
       String page = "<!DOCTYPE html><html>...</html>";
       server.send(200, "text/html", page);
   }
   ```

3. **webconfig.cpp:**
   ```cpp
   #include "webconfig_myfeature.h"

   // In webConfigSetup():
   server.on("/myfeature", handleMyFeature);
   server.on("/myfeature_post", HTTP_POST, handleMyFeaturePost);
   ```

### Cluster-Job hinzufügen

1. **cluster_jobs.h:**
   ```cpp
   enum class ClusterJobType : uint8_t {
       // ... existing ...
       MY_NEW_JOB = 42
   };
   ```

2. **cluster.cpp:**
   ```cpp
   // In clusterExecuteJob():
   case ClusterJobType::MY_NEW_JOB:
       // Execute job
       clusterJobSetResult(job, true, "Success");
       break;
   ```

3. **webconfig_cluster.cpp:**
   ```cpp
   // UI für Job-Trigger
   ```

---

## FEHLERBEHANDLUNG & RECOVERY

### Boot-Probleme

**Config-Recovery:**
```
1. SD /config.txt lesen
   → Fehler: LittleFS /config.txt
   → Fehler: Firmware-Defaults
2. Validierung fehlgeschlagen
   → /config.tmp Recovery (wenn vorhanden)
   → Factory-Reset-Prompt
```

**SD-Fehler:**
```
1. Boot: Max 5 Versuche
2. Runtime: Max 3 Versuche
3. Storage-Fault → Deep-Sleep 5 Min (2 Wakes max)
4. Persistent-Fail → Hotspot + WebConfig (SD-optional)
```

### Kritische Fehler

**Thermal-Emergency:**
```
CPU ≥ 80 °C oder RTC ≥ 55 °C (je 3 Proben à 5 s) → Deep-Sleep 5 Min (SFTH-Marker)
Warnung ab CPU 70 °C / RTC 45 °C; Weiterstart erst unter 65 °C / 40 °C (thermal.h)
```

**Watchdog:**
```cpp
// Task-Watchdog aktivierbar
esp_task_wdt_add(NULL);  // In Task
esp_task_wdt_reset();    // Regelmäßig füttern
```

**Stack-Canary:**
```
CONFIG_FREERTOS_CHECK_STACKOVERFLOW_CANARY=y
→ Reboot bei Stack-Overflow
```

### Debugging-Strategien

**Bei Crashes:**
1. Serial-Log lesen (Reset-Reason)
2. Coredump prüfen (Partition @ 0x7F0000)
3. Stack-Trace analysieren

**Bei SD-Problemen:**
1. `/api/v1/storage` - Status prüfen
2. Benchmark laufen lassen
3. SPI-Clock senken (config)

**Bei Cluster-Problemen:**
1. `/cluster_status` - Peers/Coordinator prüfen
2. CSV-Reports analysieren (`reports/`)
3. Debug-Modus aktivieren

---

## ENTWICKLUNGS-CHECKLISTE

### Vor Feature-Implementierung

- [ ] WIEDEREINSTIEG_SENSORFORGE.md lesen (Audit-Status)
- [ ] Betroffene Module identifizieren
- [ ] Ownership/Lifecycle-Pfade verstehen
- [ ] Config-Migration planen
- [ ] Backward-Kompatibilität sichern

### Während Implementierung

- [ ] Keine Secrets exposen
- [ ] SD-Admission beachten (`webSdAdmissionController()`)
- [ ] Kamera nur im loopTask, kein Loop-Dienst während ein Frame gehalten wird
- [ ] SD-Sperren nur über `sdGateAcquire/sdGateRelease` mit eigenem `SdGateOwner`-Bit
- [ ] Task-Safety validieren
- [ ] Globale Flags minimieren

### Nach Implementierung

- [ ] Vollständiger ESP32-Build (beide Board-Profile!)
- [ ] Binary-Size prüfen: `tools/check_firmware_size.py <build-pfad>` (Slot 3.932.160 B)
- [ ] Unit-Tests (falls kritischer Pfad)
- [ ] Hardware-Test (devxiao1/devxiao2)
- [ ] Delta-ZIP erstellen (nur geänderte Dateien)
- [ ] CHANGELOG.md aktualisieren
- [ ] Version inkrementieren (sensorforge_version.h)

---

## SCHNELLREFERENZ

### Wichtige Globals

```cpp
// Config
extern String cfg_device_id;
extern int cfg_sleep_mode;
extern int cfg_recording_format;

// State
bool recording = false;
bool streaming = false;
bool webConfigStarted = false;

// SD-Sperren: nur lesen; setzen über sdGateAcquire/sdGateRelease (storage_guard.h)
std::atomic<bool> g_storageLocked(false);
std::atomic<bool> g_recordingStartBlocked(false);

// Cluster
extern bool clusterEnabled;
extern String clusterEffectiveId();
```

### Wichtige Funktionen

```cpp
// Recording
bool recorderStart();
void recorderStop();

// Cluster
void clusterLoop();                    // In loop() aufrufen
bool clusterCaptureSchedule(...);      // UTC-Foto planen

// Storage
SdAdmissionController& webSdAdmissionController();
bool sdReady;

// Sleep
void enterLightSleep(uint64_t durationUs);
void enterDeepSleep(uint64_t durationUs);
```

### Wichtige Pfade

```
/mnt/nas1data/itakka/exapan/sensor/   (seit 2026-12-20; davor exapan/sensorforge, vorher ~/ESP32_Board/sensorforge)
├── sensorforge.ino              # Entry-Point
├── board_config.h               # Board-Auswahl
├── config.cpp (268 KB)          # Zentrale Config
├── recorder.cpp                 # Recording-Interface
├── cluster.cpp (220 KB)         # Cluster-Core
├── webconfig.cpp (669 KB)       # WebConfig-UI
├── build/esp32.esp32.esp32s3/   # Build-Ausgabe
│   ├── sensorforge.ino.bin      # Firmware (2,7 MB)
│   └── sensorforge.ino.merged.bin (8 MB) # Vollständiges Flash
├── WIEDEREINSTIEG_SENSORFORGE.md # ⚠️ PFLICHT-LEKTÜRE
├── CLUSTER_ARCHITECTURE.md       # Cluster-Details
└── README.md                     # Features & Regeln
```

---

## ABSCHLUSS

Diese Referenz dokumentiert SensorForge **v88-beta190** (Stand: 2026-10-27). Die Safety-Fixes V1–V3 stammen aus v87-beta126 (2026-10-16).

**Sicherheitsstatus:**
✅ **13 kritische Safety-Fixes implementiert** (V1+V2+V3)
✅ **Gesamtrisiko: HOCH → NIEDRIG**
✅ **6 CRITICAL Fixes:** Thread-Safety, Timer Overflow, Array Bounds
✅ **4 HIGH Fixes:** Division by Zero, Mutex Deadlock, Integer Overflow, Heap Monitoring
✅ **3 MEDIUM Fixes:** NULL-Safety, Reference Counter, Migration Guide

**Vor Entwicklung:**
1. **FIX_REPORT_V3.md** lesen (Vollständige Safety-Fixes!)
2. **CLAUDE.md** lesen (DIESE DATEI - Architektur-Referenz)
3. **WIEDEREINSTIEG_SENSORFORGE.md** lesen (Audit-Status!)
4. P0-Risiken beachten (keine vollständigen HW-Tests)
5. Entwicklungsregeln befolgen (README.md)

**Bei Fragen:**
- Supervisor konsultieren
- Spezialdokumente prüfen (FIX_REPORT_V3.md, CLUSTER_ARCHITECTURE.md, etc.)
- Code lesen (niemals raten!)

**Kritische Warnungen (Verbessert!):**
✅ **SD-Sperren:** Besitzer-Bits statt Save/Restore (beta153)
⚠️ **Cluster-Capture µs-Sync NICHT Hardware-validiert!**
⚠️ **V3-Fixes: Statische Prüfung, ESP32-Compile & Hardware-Tests EMPFOHLEN!**

**Nächste Schritte:**
1. ✅ **Kompilieren & Testen** (siehe FIX_REPORT_V3.md Testing-Sektion)
3. **Long-Running Stability Test** (24-48h)

**Kontakt:** Supervisor für architektonische Entscheidungen
