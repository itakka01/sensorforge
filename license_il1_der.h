#pragma once

// Pure helpers (no Arduino, no mbedTLS) to turn the raw IL1 key and signature
// into DER, so the proven mbedtls_pk verify path of the SF2 code can be used.
// Host-testable against OpenSSL.

#include <stdint.h>
#include <stddef.h>
#include <string.h>

// SubjectPublicKeyInfo for id-ecPublicKey / prime256v1, uncompressed point.
static constexpr size_t LICENSE_IL1_SPKI_DER_LEN = 91U;

static inline void licenseIl1BuildSpkiDer(
    const uint8_t xy[64],
    uint8_t out[LICENSE_IL1_SPKI_DER_LEN]
)
{
    static const uint8_t prefix[27] = {
        0x30, 0x59,
        0x30, 0x13,
        0x06, 0x07, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x02, 0x01,
        0x06, 0x08, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x03, 0x01, 0x07,
        0x03, 0x42, 0x00,
        0x04
    };

    memcpy(out, prefix, sizeof(prefix));
    memcpy(out + sizeof(prefix), xy, 64);
}

// Largest DER ECDSA-Sig-Value for P-256: 2 + 2 * (2 + 33) = 72 bytes.
static constexpr size_t LICENSE_IL1_SIG_DER_MAX = 72U;

static inline size_t licenseIl1AppendDerInteger(
    const uint8_t value[32],
    uint8_t *out
)
{
    size_t skip = 0;
    while (skip < 31U && value[skip] == 0U)
        ++skip;

    const size_t length = 32U - skip;
    const bool pad = (value[skip] & 0x80U) != 0U;

    size_t pos = 0;
    out[pos++] = 0x02;
    out[pos++] = (uint8_t)(length + (pad ? 1U : 0U));
    if (pad)
        out[pos++] = 0x00;
    memcpy(out + pos, value + skip, length);
    return pos + length;
}

// Returns the DER length (always > 0 for 64 input bytes).
static inline size_t licenseIl1BuildSignatureDer(
    const uint8_t rs[64],
    uint8_t out[LICENSE_IL1_SIG_DER_MAX]
)
{
    uint8_t body[LICENSE_IL1_SIG_DER_MAX];
    size_t bodyLength = 0;

    bodyLength += licenseIl1AppendDerInteger(rs, body + bodyLength);
    bodyLength += licenseIl1AppendDerInteger(rs + 32, body + bodyLength);

    out[0] = 0x30;
    out[1] = (uint8_t)bodyLength;   // at most 70 → short form
    memcpy(out + 2, body, bodyLength);
    return bodyLength + 2U;
}
