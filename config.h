#pragma once

#include <Arduino.h>
#include <time.h>

// Camera
extern String cfg_camera;
extern String cfg_resolution;
extern int cfg_fps;
extern int cfg_quality;
extern int cfg_camera_xclk_mhz;        // 10, 16 or 20 MHz; applied at camera init
extern int cfg_camera_auto_exposure;   // 0/1
extern int cfg_camera_ae_level;        // -2..2

// OV3660 sensor crop. Zoom is one of "1.0", "1.5", "2.0".
// X/Y use a 3x3 position grid: 0=left/top, 1=center, 2=right/bottom.
// At 1.0x the position values are retained but do not change the image.
extern String cfg_camera_crop_zoom;
extern int cfg_camera_crop_x;
extern int cfg_camera_crop_y;
// Fixed exposure/gain/white balance (camera_tuning.h); empty = driver defaults.
extern String cfg_camera_tuning;
// Sensor mirror/flip (0/1) on top of board correction and rotation; applied by
// the sensor itself (set_hmirror/set_vflip), never by software.
extern int cfg_camera_hmirror;
extern int cfg_camera_vflip;

extern int cfg_rotation;

// Recording
extern int cfg_post_ms;
extern int cfg_led_enabled;
extern String cfg_recording_format;   // "avi" or "mkv"
extern int cfg_timestamp_enabled;     // 0/1
extern int cfg_recording_encryption;  // 0/1, encrypt newly created video/snapshot media on SD

// Optional audio capture policy. Hardware source/backend/pins are independent
// from the output format so board-integrated and user-wired microphones feed the
// same capture API. Normal MKV recordings can embed this PCM directly; AVI
// remains video-only in the current production path.
extern int cfg_audio_enabled;          // 0/1
// User mode uses board_default. Expert mode can select/configure an external
// microphone without requiring a separate firmware image.
extern int cfg_audio_expert_mode;      // 0/1; external source requires 1
extern String cfg_audio_source;        // "board_default" or "external"
extern String cfg_audio_backend;       // external backend: "pdm" or "i2s"
extern int cfg_audio_pdm_clk_pin;      // external PDM; -1 when unused
extern int cfg_audio_pdm_data_pin;     // external PDM; -1 when unused
extern int cfg_audio_i2s_bclk_pin;     // external standard-I2S BCLK
extern int cfg_audio_i2s_ws_pin;       // external standard-I2S WS/LRCLK
extern int cfg_audio_i2s_data_pin;     // external standard-I2S DIN
extern int cfg_audio_i2s_mclk_pin;     // optional external standard-I2S MCLK; -1 = unused
extern String cfg_audio_i2s_slot;      // "left", "right" or "stereo"
extern int cfg_audio_sample_rate;      // 8000..96000 Hz (backend may be narrower)
extern int cfg_audio_bits_per_sample;  // 16, 24 or 32 (backend-specific support)
extern int cfg_audio_channels;         // 1 or 2 (backend-specific support)
// Continuous JPEG shooter. It is independent of motion-triggered recording
// and can run alone or in parallel with it. Accepted frames can be filtered
// before entering an automatically sized PSRAM queue. The queue is persisted
// when its timeout or automatically calculated capacity is reached.
extern int cfg_shooter_enabled;                // 0/1
extern String cfg_shooter_storage_format;         // "mkv" (default sparse container) or "jpg"
extern int cfg_shooter_interval_ms;            // 250..86400000
extern int cfg_shooter_dark_mean_min;          // 0 disables dark filter, otherwise 1..255
extern float cfg_shooter_min_change_pct;       // 0 disables, otherwise 0.1..100.0 percent
// Passive list-only motion hint. Independent from shooter persistence: it does
// not keep/drop frames and never starts a recording. Default = 2.0%, 3 of 4.
extern float cfg_shooter_motion_hint_change_pct; // 0.1..100.0 percent
extern int cfg_shooter_motion_hint_required_hits; // 1..8 and <= window
extern int cfg_shooter_motion_hint_window_frames; // 1..8
extern int cfg_shooter_force_save_seconds;     // 0 disables forced keep, otherwise 1..86400
extern int cfg_shooter_flush_seconds;          // 0 = direct write, otherwise 1..3600
extern int cfg_recording_segment_seconds; // 0 = unlimited
extern int cfg_recording_segment_max_mb;  // 0 = unlimited
// Maximum duration of one complete motion event across segment rotations.
// 0 = unlimited. When reached, recording stops and the safety cooldown begins.
extern int cfg_recording_event_max_seconds;
extern int cfg_recording_event_cooldown_seconds;
// Earliest local date/time at which a NEW automatic recording may start.
// "off" = no time gate; otherwise strict local ISO format YYYY-MM-DDTHH:MM:SS.
extern String cfg_recording_not_before;

// Motion-triggered recording is independently switchable. When disabled,
// presence/radar/PIR no longer starts recordings and is not armed as a low-power
// wake source. The decision mode is retained so it is ready when re-enabled.
extern int cfg_motion_recording_enabled;      // 0/1
extern String cfg_motion_recording_decision; // "direct", "image_verify" or "image_only"
extern int cfg_image_motion_sensitivity;
extern float cfg_image_motion_min_area_pct;
extern int cfg_image_motion_confirm_frames;
extern int cfg_image_motion_release_frames;
extern int cfg_image_motion_background_learning;
extern int cfg_image_motion_global_mean_delta;
extern int cfg_image_motion_global_change_pct;
extern String cfg_image_motion_roi_mask; // 20x15 compact bit mask, 76 hex chars

// Operating mode / network streamer
extern String cfg_operating_mode;              // "normal", "streamer", "time_broadcaster"
extern int cfg_streamer_rtsp_enabled;           // 0/1
extern int cfg_streamer_http_mjpeg_enabled;     // 0/1
extern int cfg_onvif_enabled;                    // 0/1, basic ONVIF discovery/media integration

// Optional WireGuard client tunnel. Safe default is OFF. The private key is a
// config secret and is protected by the existing SFSEC1 persistence layer.
extern int cfg_wireguard_enabled;
extern String cfg_wireguard_address;
extern String cfg_wireguard_private_key;
extern String cfg_wireguard_peer_endpoint;
extern String cfg_wireguard_peer_public_key;
extern int cfg_wireguard_peer_port;

// Sleep / power management
extern String cfg_sleep_mode;         // "off", "light_sleep", "deep_sleep"
extern int cfg_sleep_delay_ms;        // 0..60000 ms idle delay before sleep
extern int cfg_bootloop_protection;   // 0/1, persistent unstable-cold-boot protection

// Transport mode.
// transport_mode is an operational persistent flag set from WebConfig.
// While active, normal radar/PIR/WiFi startup is bypassed. The camera is
// sampled periodically; once the cover is reliably removed an installation
// delay runs before normal operation is enabled.
extern int cfg_transport_mode;                    // 0/1
extern int cfg_transport_check_seconds;           // 10..86400
extern int cfg_transport_light_confirm_seconds;   // 0..120
extern int cfg_transport_install_delay_seconds;   // 0..86400
extern int cfg_transport_max_duration_seconds;      // 60..604800, hard fallback to normal mode
extern int cfg_transport_black_threshold;         // 0..255; P95 guard is derived internally as threshold + 10
int configTransportBlackP95Limit();

// Storage safety
extern int cfg_min_free_space_mb;     // default: 100 MB
extern String cfg_disk_full_action;   // "rollover" or "stop"

// WiFi / NTP / local time
extern String cfg_hostname;

// General device / camera metadata (optional, backward-compatible)
extern String cfg_camera_display_name;
extern String cfg_camera_location;
extern String cfg_camera_gps_lat;
extern String cfg_camera_gps_lon;
extern String cfg_camera_responsible;
extern String cfg_camera_email;
extern String cfg_camera_overlay_text;
extern String cfg_camera_description;

// Time servers (NTP), up to SENSORFORGE_NTP_SERVER_MAX names or IPv4
// addresses separated by commas. Empty = no time query over the network.
#define SENSORFORGE_NTP_SERVER_MAX 3
#define SENSORFORGE_DEFAULT_NTP_SERVERS "pool.ntp.org,time.google.com"
extern String cfg_ntp_servers;
// Split/validate a server list; returns the number of servers or -1.
int configParseNtpServers(const String &text, String out[SENSORFORGE_NTP_SERVER_MAX], String *error = nullptr);
extern String cfg_timezone;             // POSIX TZ string, e.g. CET-1CEST,M3.5.0,M10.5.0/3
extern String cfg_wifi_on_system_start; // "off", "on", "on_missing_time"
extern int cfg_wifi_timeout_sec;       // 0 = auto-off disabled; firmware default is 0
#define SENSORFORGE_WIFI_ALIVE_SCHEDULE_MAX_ENTRIES 16
struct WifiAliveScheduleEntry {
    uint16_t startMinuteOfDay; // 0..1439, local SensorForge time
    uint16_t durationMinutes;  // 1..1440
};
extern int cfg_wifi_alive_schedule_enabled; // 0/1, daily local-time windows
extern String cfg_wifi_alive_schedule;      // normalized "HH:MM/min;HH:MM/min"
bool configParseWifiAliveSchedule(
    const String &value,
    WifiAliveScheduleEntry entries[SENSORFORGE_WIFI_ALIVE_SCHEDULE_MAX_ENTRIES],
    size_t &count,
    String *error = nullptr
);
#define SENSORFORGE_WIFI_PROFILE_COUNT 5
extern String cfg_wifi_ssid;   // compatibility alias for profile 1
extern String cfg_wifi_pass;   // compatibility alias for profile 1
extern String cfg_wifi_ssids[SENSORFORGE_WIFI_PROFILE_COUNT];
extern String cfg_wifi_passes[SENSORFORGE_WIFI_PROFILE_COUNT];
extern float cfg_wifi_tx_power_dbm;   // board-supported TX power for STA/configured AP; fallback AP uses board default

// Optional local SensorForge cluster. Disabled by default for full backward
// compatibility. The password is protected by the existing SFSEC1 config
// secret envelope when persisted. Runtime cluster networking is active only
// while WiFi itself is active.
extern int cfg_cluster_enabled;        // 0/1
extern String cfg_cluster_id;          // stable public cluster identity, "cl-" + 32 lowercase hex
extern String cfg_cluster_name;        // logical cluster name, 1..63 chars when enabled
extern uint32_t cfg_cluster_credential_epoch; // public credential generation; increments on password rotation
extern String cfg_cluster_password;    // 8..63 chars when enabled; never advertised
extern String cfg_cluster_coordinator_policy; // "auto", "preferred" or "node"; default auto
// Optional mount metadata of this node (display/selection only; never used
// for election, time sync or capture timing). Missing values are allowed.
extern String cfg_group_id;                   // "" or e.g. "G03"
extern String cfg_mount_position;             // "" or e.g. "P02"
extern int32_t cfg_height_mm;                 // -1 = unknown
extern int32_t cfg_orientation_horizontal_deci; // tenths of a degree, default 0
extern int32_t cfg_orientation_vertical_deci;   // tenths of a degree, default 0

// Hotspot / access point
extern int cfg_hotspot_enabled;       // 1 = local AP, 0 = configured infrastructure WiFi (STA)
extern int cfg_hotspot_fallback_enabled; // 1 = use AP if all configured STA profiles fail
extern String cfg_hotspot_password;  // empty = open AP; otherwise 8..63 chars
extern int cfg_hotspot_hidden;        // 0/1

// Web interface authentication
extern int cfg_web_auth_enabled;      // 0/1
extern int cfg_web_recording_auto_pause; // 0/1, pause recording automation when WebConfig UI is opened
extern String cfg_web_language;       // "de" or "en"; optional in older configs
extern String cfg_web_username;
extern String cfg_web_password;       // 8..63 chars
#define SENSORFORGE_STREAM_USER_COUNT 5
extern String cfg_stream_usernames[SENSORFORGE_STREAM_USER_COUNT];
extern String cfg_stream_passwords[SENSORFORGE_STREAM_USER_COUNT];
extern int cfg_stream_allow_annotation_edit; // 0/1, applies to all streaming users
extern int cfg_stream_allow_delete;          // 0/1, applies to all streaming users

// Logging
extern String cfg_log_file;
extern int cfg_debug_enabled;


// =============================================================
// CONFIG SOURCE / SHADOW STATUS
// =============================================================

enum ConfigSource {
    CONFIG_SOURCE_DEFAULTS = 0,
    CONFIG_SOURCE_SD,
    CONFIG_SOURCE_INTERNAL
};


// Load configuration.
//
// Priority:
//   1. valid /config.txt on SD
//   2. valid /config.txt in internal LittleFS
//   3. firmware defaults
//
// If the SD config is valid, its exact contents are copied to
// the internal LittleFS shadow.
void loadConfig(bool sdAvailable);


// Active source selected during loadConfig().
ConfigSource configGetSource();
const char *configSourceName();


// Status of the two physical copies.
bool configSdAvailable();
bool configSdPresent();
bool configSdValid();
bool configInternalAvailable();
bool configInternalValid();
const char *configInternalStatusName();
String configInternalStatusDetail();

// Ensure internal configuration storage (LittleFS) is available.
// If not mounted, attempts to initialize/mount it.
// Returns true if LittleFS is available after the call, false otherwise.
// Note: This will NOT format corrupt partitions (preserves data). Only blank
// partitions (fresh factory flash) are auto-formatted.
bool configEnsureInternalAvailable();


// Re-check the current SD /config.txt without changing the
// active runtime configuration. Useful after SD wipe/card change.
void configRefreshSdStatus();


// Human-readable SD status for WebConfig.
const char *configSdStatusName();


// Read and validate the authoritative internal LittleFS /config.txt.
// The returned text is byte-for-byte the stored file contents.
bool configReadInternalText(
    String &text,
    String &error
);

// Explicitly create/replace SD /config.txt from the validated internal copy.
// This is the only operation that intentionally creates an SD config when one
// is currently absent.
bool configCopyInternalToSd(
    String &error
);

// Remove SD /config.txt and its atomic-write recovery files. Refuses to do so
// unless a valid internal LittleFS copy is available first.
bool configDeleteSdCopy(
    String &error
);


// Board-specific recording performance guard.
//
// The limit itself lives in board_config.h because it describes qualified
// hardware performance, not a user preference. The score is a deliberately
// coarse weighted pixel rate used only as an upper configuration ceiling:
//
//   width * height * fps * JPEG-quality-weight / 100
//
// A board limit of 0 means that no board-specific ceiling has been qualified.
uint32_t configRecordingPerformanceLimit();
uint16_t configRecordingQualityWeightPercent(int quality);
uint32_t configRecordingPerformanceLoad(
    const String &resolution,
    int fps,
    int quality
);
int configRecordingPerformanceMaxFps(
    const String &resolution,
    int quality
);
bool configRecordingPerformanceAllowed(
    const String &resolution,
    int fps,
    int quality,
    uint32_t &load,
    uint32_t &limit
);


// Factory administrator password. It is public (same on every device), so it
// never counts as a password: access protection can only be switched on with
// an own password (checked when saving). Devices that already run protected
// with it keep working and show a warning until it is changed.
const char *configFactoryWebPassword();
bool configUsingFactoryWebPassword();

// Validate a complete config.txt without changing the active
// runtime configuration.
bool configValidateText(
    const String &text,
    String &error
);

// Factory/default identity is derived from Branding::APP_NAME and normalized
// for hostname / hotspot-SSID use (for example SensorForge -> sensorforge).
String configDefaultHostname();

// Build the complete canonical config.txt for the current firmware defaults.
// This is used by the explicit WebConfig factory-reset path.
bool configBuildFactoryDefaultText(
    String &text,
    String &error
);


// Save a complete config.txt.
//
// The internal LittleFS shadow is ALWAYS updated. SD synchronization is
// determined solely by whether SD /config.txt already exists at save time:
// present -> update SD too; absent -> remain internal-only. The writeToSd
// argument is retained for source compatibility with existing callers but
// cannot create or suppress the SD copy. Use configCopyInternalToSd() for an
// explicit transition from internal-only to SD+internal operation.
//
// Return values:
//   CONFIG_SAVE_INTERNAL_ONLY
//   CONFIG_SAVE_BOTH
//   CONFIG_SAVE_INTERNAL_FAILED
//   CONFIG_SAVE_SD_FAILED
enum ConfigSaveResult {
    CONFIG_SAVE_INTERNAL_ONLY = 0,
    CONFIG_SAVE_BOTH,
    CONFIG_SAVE_INTERNAL_FAILED,
    CONFIG_SAVE_SD_FAILED
};

ConfigSaveResult configSaveText(
    const String &text,
    bool writeToSd,
    String &error,
    bool allowFormatOnFirstRun = false
);

// Replace every known config value with the current firmware defaults. Internal
// LittleFS is always updated; an already-existing SD /config.txt is synchronized
// by the normal configSaveText policy. No new SD config is created.
ConfigSaveResult configResetToFactoryDefaults(
    String &error
);

// Persist only the OV3660 crop settings while preserving the complete active
// config text (including comments and future/unknown keys). This is used by
// Live Preview so a tested crop can be saved without rebuilding every field.
ConfigSaveResult configSaveCameraCrop(
    const String &zoom,
    int positionX,
    int positionY,
    bool writeToSd,
    String &error
);

// Persist the complete Camera-page settings, including the OV3660 crop, while
// preserving every unrelated config key/comment. Main and advanced Camera pages
// use this dedicated path so the visible central Save action commits one coherent
// camera configuration.
ConfigSaveResult configSaveCameraSettings(
    const String &camera,
    const String &resolution,
    int fps,
    int quality,
    int cameraXclkMhz,
    int cameraAutoExposure,
    int cameraAeLevel,
    int rotation,
    const String &cropZoom,
    int cropPositionX,
    int cropPositionY,
    bool writeToSd,
    String &error
);

// Persist the image tuning (camera page "Bildabstimmung") while preserving
// every unrelated config key/comment.
ConfigSaveResult configSaveCameraTuning(
    int cameraAutoExposure,
    int cameraAeLevel,
    const String &tuning,
    bool writeToSd,
    String &error
);

// Persist rotation (0/180) and sensor mirror/flip (page "Bildabstimmung")
// while preserving every unrelated config key/comment.
ConfigSaveResult configSaveCameraOrientation(
    int rotation,
    int hmirror,
    int vflip,
    bool writeToSd,
    String &error
);

// Persist only Power Shooter tuning while preserving every unrelated config
// key/comment. Shooter enable/disable remains owned by the normal Recording mode.
ConfigSaveResult configSaveShooterSettings(
    const String &storageFormat,
    int intervalMs,
    int darkMeanMin,
    float minChangePct,
    float motionHintChangePct,
    int motionHintRequiredHits,
    int motionHintWindowFrames,
    int forceSaveSeconds,
    int flushSeconds,
    bool writeToSd,
    String &error
);

// Persist only the SD reserve/full-disk policy while preserving every unrelated
// config key/comment. Used by the dedicated SD Maintenance page.
ConfigSaveResult configSaveStorageSafety(
    int minFreeSpaceMb,
    const String &diskFullAction,
    bool writeToSd,
    String &error
);

// Persist only the recording/log encryption policy while preserving every
// unrelated config key/comment. The SD Maintenance page owns this setting.
ConfigSaveResult configSaveRecordingEncryption(
    int enabled,
    bool writeToSd,
    String &error
);

// Persist only the WebConfig UI language while preserving the complete active
// config text. The language setting is intentionally UI-only; API/config/log
// field names remain language-neutral.
ConfigSaveResult configSaveWebLanguage(
    const String &languageCode,
    bool writeToSd,
    String &error
);

// Persist the administrator/access-protection settings plus streaming users
// and their optional media-edit permissions while preserving unrelated keys/comments. Existing
// web_username/web_password remain the authoritative administrator credentials.
ConfigSaveResult configSaveAccessSettings(
    int authEnabled,
    const String &adminUsername,
    const String &adminPassword,
    const String streamUsernames[SENSORFORGE_STREAM_USER_COUNT],
    const String streamPasswords[SENSORFORGE_STREAM_USER_COUNT],
    int streamAllowAnnotationEdit,
    int streamAllowDelete,
    bool writeToSd,
    String &error
);

// Persist only network/WiFi settings while preserving the complete active
// config text and all unrelated/future keys. Used by the dedicated WiFi page.
// Persist only WireGuard client settings while preserving unrelated keys/comments.
// Changes are intentionally treated as reboot-applied by the runtime VPN layer.
ConfigSaveResult configSaveWireGuardSettings(
    int enabled,
    const String &address,
    const String &privateKey,
    const String &peerEndpoint,
    const String &peerPublicKey,
    int peerPort,
    bool writeToSd,
    String &error
);

// Persist local cluster membership while preserving all unrelated config
// keys/comments. Runtime network ownership is not restarted by this function;
// changed membership is applied on the next normal WiFi restart/reboot.
ConfigSaveResult configSaveClusterSettings(
    int enabled,
    const String &clusterId,
    const String &clusterName,
    uint32_t credentialEpoch,
    const String &clusterPassword,
    const String &coordinatorPolicy,
    bool writeToSd,
    String &error
);

// Persist only the optional mount metadata keys (strict validation). Applied
// immediately at runtime; no reboot and no cluster restart required.
// Persists only wifi_tx_power_dbm (cluster TX-power job, API). The value must
// be a board-supported level >= the SensorForge safety floor. Unchanged values
// write nothing. Does not touch the radio; the caller applies it.
ConfigSaveResult configSaveWifiTxPower(
    float txPowerDbm,
    bool writeToSd,
    String &error
);

ConfigSaveResult configSaveClusterMount(
    const String &groupId,
    const String &mountPosition,
    const String &heightMm,
    const String &orientationHorizontalDeg,
    const String &orientationVerticalDeg,
    bool writeToSd,
    String &error,
    bool *changed = nullptr
);

ConfigSaveResult configSaveWifiSettings(
    const String &hostname,
    const String &wifiOnSystemStart,
    int wifiTimeoutSec,
    int wifiAliveScheduleEnabled,
    const String &wifiAliveSchedule,
    const String wifiSsids[SENSORFORGE_WIFI_PROFILE_COUNT],
    const String wifiPasses[SENSORFORGE_WIFI_PROFILE_COUNT],
    float wifiTxPowerDbm,
    int hotspotEnabled,
    int hotspotFallbackEnabled,
    const String &hotspotPassword,
    int hotspotHidden,
    bool writeToSd,
    String &error,
    const String *ntpServers = nullptr  // nullptr = keep current time servers
);

// Persist image-motion tuning/ROI while preserving the complete active config
// text and all unrelated/future keys. Whether automatic image motion is used is
// derived solely from motion_recording_decision.
ConfigSaveResult configSaveImageMotion(
    int sensitivity,
    float minAreaPct,
    int confirmFrames,
    int releaseFrames,
    int backgroundLearning,
    int globalMeanDelta,
    int globalChangePct,
    const String &roiMask,
    bool writeToSd,
    String &error
);

// Persist only the additive streamer mode/transport keys while preserving the
// complete active config text. Runtime ownership changes are reboot-only.
ConfigSaveResult configSaveStreamerSettings(
    const String &operatingMode,
    int rtspEnabled,
    int httpMjpegEnabled,
    int onvifEnabled,
    bool writeToSd,
    String &error
);

// Persist only transport_mode while preserving the complete active config text.
// Used by the dedicated WebConfig action and by the automatic transport release.
ConfigSaveResult configSaveTransportMode(
    int mode,
    bool writeToSd,
    String &error
);

// Persist only the transport timing/black-detection settings while preserving
// the complete active config text. Used by the dedicated Transport page.
ConfigSaveResult configSaveTransportSettings(
    int checkSeconds,
    int lightConfirmSeconds,
    int installDelaySeconds,
    int maxDurationSeconds,
    int blackThreshold,
    bool writeToSd,
    String &error
);


// Time-based recording arming. The configured date/time is interpreted in
// cfg_timezone. A configured deadline with an invalid system clock fails safe:
// NEW recordings remain blocked until the clock becomes valid.
enum RecordingNotBeforeState : uint8_t {
    RECORDING_NOT_BEFORE_OFF = 0,
    RECORDING_NOT_BEFORE_WAITING,
    RECORDING_NOT_BEFORE_REACHED,
    RECORDING_NOT_BEFORE_CLOCK_INVALID,
    RECORDING_NOT_BEFORE_INVALID
};

RecordingNotBeforeState configRecordingNotBeforeState(
    time_t *deadlineEpoch = nullptr,
    int64_t *remainingSeconds = nullptr
);

bool configRecordingAllowedNow();
const char *configRecordingNotBeforeStateName(RecordingNotBeforeState state);
String configRecordingNotBeforeDisplay();

// Existing helpers
String makeFolder();
String makeFilename();
bool timeIsValid();