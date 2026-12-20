/*
 * il1 – itakka® LicenseCare token check (C99, shared by all products).
 *
 * Rules (agreed with "sensorforge" and "exapan cad", 20.12.2026):
 *  - no dynamic memory, no file access, no clock, no network;
 *  - SHA-256 and ECDSA-P256 verification come from the program as callbacks
 *    (PC: micro-ecc + any SHA-256; ESP32: PSA);
 *  - the program stores the codes (atomically, with backup) and the last trusted time;
 *  - fail-open: when in doubt, the result is never worse than the last known good state
 *    (the program keeps its last good result on storage errors).
 *
 * Format: see SCHNITTSTELLE.md §2. "IL1:" + base64url(64-byte payload) + "." + base64url(r||s, 64 bytes)
 */
#ifndef IL1_H
#define IL1_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IL1_PAYLOAD_LEN 64
#define IL1_SIG_LEN 64
#define IL1_MAX_CODE_LEN 512

enum { IL1_T_LICENSE = 1, IL1_T_LEASE = 2, IL1_T_EVAL = 3, IL1_T_KILL = 4 };
enum { IL1_E_NONE = 0, IL1_E_FULL = 1, IL1_E_EVALUATION = 2, IL1_E_SERVICE = 3 };
enum {
    IL1_CAP_LICENSE_FULL = 1u << 0,
    IL1_CAP_LICENSE_SERVICE = 1u << 1,
    IL1_CAP_LEASE = 1u << 2,
    IL1_CAP_EVAL = 1u << 3,
    IL1_CAP_KILL = 1u << 4
};
enum { IL1_PRODUCT_SENSORFORGE = 1, IL1_PRODUCT_EXAPAN_CAD = 2, IL1_PRODUCT_EXAPAN_CAM = 3 };

/* Unix time below which a clock is considered unset (2021-01-01). */
#define IL1_TIME_PLAUSIBLE 1609459200u

typedef enum {
    IL1_MISSING = 0,
    IL1_VALID,
    IL1_INVALID_FORMAT,
    IL1_INVALID_SIGNATURE,
    IL1_KEY_NOT_ALLOWED,      /* unknown/disabled key id or key lacks the capability */
    IL1_WRONG_DEVICE,         /* binding does not match this device / installation */
    IL1_WRONG_PRODUCT,
    IL1_UNSUPPORTED_VERSION,
    IL1_EXPIRED,
    IL1_TIME_UNAVAILABLE,     /* informational: clock unset, token accepted (fail-open) */
    IL1_STORAGE_ERROR,        /* set by the program, never by the library */
    IL1_NEEDS_RENEWAL,        /* licence ok, but proof (lease) missing/expired */
    IL1_REVOKED               /* emergency shutdown active */
} il1_status_t;

typedef enum { IL1_MODE_DEMO = 0, IL1_MODE_TRIAL, IL1_MODE_FULL, IL1_MODE_SERVICE, IL1_MODE_BLOCKED } il1_mode_t;

typedef struct {
    uint8_t key_id;
    uint8_t caps;
    uint8_t enabled;
    uint8_t pub[64];          /* X||Y, big endian (uncompressed point WITHOUT 0x04; PSA callbacks prepend 0x04 → 65 B) */
} il1_key_t;

typedef void (*il1_sha256_fn)(const uint8_t *data, size_t len, uint8_t out[32], void *user);
/* return 1 if the raw r||s signature over the hash is valid for pub, else 0 */
typedef int (*il1_verify_fn)(const uint8_t pub[64], const uint8_t hash[32], const uint8_t sig[64], void *user);

typedef struct {
    const il1_key_t *keys;
    size_t key_count;
    il1_sha256_fn sha256;
    il1_verify_fn verify;
    void *user;
} il1_crypto_t;

typedef struct {
    uint8_t type, version, key_id, edition;
    uint16_t product_id, flags;
    uint32_t issued, expires;          /* unix seconds; expires 0 = never */
    uint8_t license_uuid[16];
    uint8_t binding[16];               /* hardware id / installation id / zero */
    uint32_t locks;                    /* lock bits per product: 1 = locked; unknown bits ignored */
    uint16_t seats;                    /* LICENSE */
    uint32_t updates_until;            /* LICENSE */
    uint32_t renew_after;              /* LEASE / EVAL: seconds after issued */
    uint16_t reason;                   /* KILL */
} il1_token_t;

/* Decode + parse + signature + key capability + product. product_id 0 = any. */
il1_status_t il1_check(const il1_crypto_t *crypto, const char *code, size_t len, uint16_t product_id,
                       il1_token_t *out);

/* Parse only (no signature check) – for display/diagnostics. */
il1_status_t il1_parse_code(const char *code, size_t len, il1_token_t *out);

/* Time that only moves forward: max(system time, last trusted time).
 * Program keeps last_trusted persistently:
 *   - after a successful server contact: last_trusted = server_time (server is authoritative);
 *   - otherwise at most once per day:  last_trusted = il1_effective_now(system_now, last_trusted). */
uint32_t il1_effective_now(uint32_t system_now, uint32_t last_trusted);

typedef struct {
    uint16_t product_id;
    uint8_t installation[16];          /* PC: random installation id; zero on devices */
    uint8_t hardware[16];              /* devices: hardware id; zero on PCs */
    uint32_t now;                      /* il1_effective_now(...) */
    const char *license;               /* stored codes, NULL if none */
    const char *lease;
    const char *eval;
    const char *kill;
} il1_input_t;

typedef struct {
    il1_mode_t mode;
    il1_status_t status;               /* reason for the mode (licence status, NEEDS_RENEWAL, REVOKED, …) */
    uint32_t locks;                    /* LOCK bits: 1 = function locked, 0 = allowed ("open" by default).
                                          FULL/SERVICE: from the licence; TRIAL: 0; DEMO: 0 (program uses its own demo lock list) */
    uint32_t now_used;                 /* effective time used = max(in->now, issue time of valid tokens); persist as last_trusted */
    uint32_t valid_until;              /* end of current proof/trial/licence; 0 = unlimited */
    uint8_t renew_due;                 /* 1: contact the server when possible */
    uint8_t warn;                      /* 1: show a gentle hint (trial without contact > renew time, lease < 5 days) */
    uint8_t license_uuid[16];
    uint16_t kill_reason;
} il1_result_t;

/* Evaluate the stored tokens. Never blocks except for a valid, matching KILL token (PCs only).
 * Devices (hardware set): KILL is ignored; EVAL bound to the hardware id = trial extension.
 * On devices DEMO/MISSING|WRONG_DEVICE|EXPIRED means "no licence": the firmware then decides
 * TRIAL vs. DEMO with its own local counters. */
void il1_evaluate(const il1_crypto_t *crypto, const il1_input_t *in, il1_result_t *out);

const char *il1_status_name(il1_status_t s);
const char *il1_mode_name(il1_mode_t m);

#ifdef __cplusplus
}
#endif
#endif /* IL1_H */
