#pragma once

// ExaPan Sensor firmware-update verification keys (ECDSA P-256 / SHA-256).
// A package is accepted when its signature verifies with one of these keys.
// The private keys are never in firmware, on an SD card or in the repository:
//   PROD: ~/.config/sensorforge/keys/sensorforge_firmware_private_PROD.pem on
//         the release machine (+ offline copy), created 2026-12-20.
//   DEV:  development key used up to v88-beta195.
//
// Transition (v88-beta195): devices trust PROD and DEV, so a device that still
// runs DEV-signed firmware can be updated to beta195 (signed with DEV), and
// every later package is signed with PROD. Before the first customer release
// set SENSORFORGE_FIRMWARE_TRUST_DEV_KEY to 0: customer devices then trust
// PROD only.

#ifndef SENSORFORGE_FIRMWARE_TRUST_DEV_KEY
#define SENSORFORGE_FIRMWARE_TRUST_DEV_KEY 1
#endif

struct SensorForgeFirmwareKey {
    const char *name;
    const char *pem;
};

// Public-key SHA-256 fingerprint (DER):
// bd7de2a59dcee3a80f660b70ade00452363f7ebbc43adad4c7a702acba58112b
static const char SENSORFORGE_FIRMWARE_PUBLIC_KEY_PROD_PEM[] =
    "-----BEGIN PUBLIC KEY-----\n"
    "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAErDfpqOiMldi6HqqZLAoSWOvoLPsY\n"
    "0XZGhKZA9agGamomXLN5SMXhOvHtpavTEsPn5hYh6/Be1/qVrB2f1HLVpA==\n"
    "-----END PUBLIC KEY-----\n";

#if SENSORFORGE_FIRMWARE_TRUST_DEV_KEY
// Public-key SHA-256 fingerprint (DER):
// 1fb53e5c8dae5ed3c5ee6409e019112d2a646e8711ce3882b7cc4d7063a1f225
static const char SENSORFORGE_FIRMWARE_PUBLIC_KEY_DEV_PEM[] =
    "-----BEGIN PUBLIC KEY-----\n"
    "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEkpSDXpw/wlI921TJ2LDBD+DwDYYF\n"
    "F8srRh1ZvtRKKaWgTbJZKA+kXJ7Y4cIsgGw1pm2clUsFR6CgfXNNVp8X6A==\n"
    "-----END PUBLIC KEY-----\n";
#endif

static const SensorForgeFirmwareKey SENSORFORGE_FIRMWARE_KEYS[] = {
    {"PROD", SENSORFORGE_FIRMWARE_PUBLIC_KEY_PROD_PEM},
#if SENSORFORGE_FIRMWARE_TRUST_DEV_KEY
    {"DEV", SENSORFORGE_FIRMWARE_PUBLIC_KEY_DEV_PEM},
#endif
};
