#pragma once

// SensorForge adapter for the shared itakka LicenseCare token check (IL1).
//
// il1.c / il1.h / il1_keyring_*.h are unmodified copies of
// /mnt/nas1data/itakka/itakka_licensecare/client_c (see CHANGELOG for the
// copied version). Only this adapter is SensorForge-specific:
//   - crypto callbacks (SHA-256 via PSA, ECDSA P-256 via mbedtls_pk with the
//     raw key/signature converted to DER, the same verify path as SF2);
//   - device inputs: installation = 0, hardware = license hardware id,
//     kill = NULL (no emergency shutdown on devices);
//   - one stored code: LICENSE (FULL/SERVICE) or EVAL (trial extension).

#include <stdint.h>
#include <stddef.h>

#include "il1.h"

// Keyring selection. Release builds: production keys only (IDs 1/2/30/31).
// Test builds may set this to 1 to use the LicenseCare staging keys
// (IDs 201/202/230/231); never ship such a build.
#ifndef SENSORFORGE_IL1_STAGING_KEYS
#define SENSORFORGE_IL1_STAGING_KEYS 0
#endif

static constexpr size_t LICENSE_IL1_PREFIX_LEN = 4U;   // "IL1:"

// Signature, key capability and product check only (no binding / expiry).
il1_status_t licenseIl1Check(
    const char *code,
    size_t length,
    il1_token_t *token
);

// Full device evaluation of one stored IL1 code.
// Returns true when the code grants FULL, SERVICE or TRIAL (EVAL) on this
// device. result->status explains the outcome (VALID, TIME_UNAVAILABLE,
// WRONG_DEVICE, EXPIRED, ...). For LEASE/KILL codes, which a device never
// uses, *checkStatus is IL1_INVALID_FORMAT and false is returned.
bool licenseIl1EvaluateDevice(
    const char *code,
    const uint8_t hardwareId[16],
    uint32_t effectiveNow,
    il1_token_t *token,
    il1_result_t *result,
    il1_status_t *checkStatus
);

const char *licenseIl1KeyringName();
