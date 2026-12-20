#include "license_il1.h"
#include "license_il1_der.h"

#include <mbedtls/md.h>
#include <mbedtls/pk.h>
#include <psa/crypto.h>
#include <string.h>

#if SENSORFORGE_IL1_STAGING_KEYS
#include "il1_keyring_staging.h"
#else
#include "il1_keyring_production.h"
#endif

namespace {

static void il1Sha256(
    const uint8_t *data,
    size_t length,
    uint8_t out[32],
    void *
)
{
    size_t outLength = 0;

    // On failure the digest stays zero and the signature check fails.
    memset(out, 0, 32);

    if (psa_crypto_init() != PSA_SUCCESS)
        return;

    psa_hash_compute(
        PSA_ALG_SHA_256,
        data,
        length,
        out,
        32,
        &outLength
    );
}

static int il1VerifyP256(
    const uint8_t pub[64],
    const uint8_t hash[32],
    const uint8_t sig[64],
    void *
)
{
    uint8_t spki[LICENSE_IL1_SPKI_DER_LEN];
    uint8_t sigDer[LICENSE_IL1_SIG_DER_MAX];

    licenseIl1BuildSpkiDer(pub, spki);

    const size_t sigDerLength =
        licenseIl1BuildSignatureDer(sig, sigDer);

    mbedtls_pk_context key;
    mbedtls_pk_init(&key);

    if (mbedtls_pk_parse_public_key(&key, spki, sizeof(spki)) != 0) {
        mbedtls_pk_free(&key);
        return 0;
    }

    const int result =
        mbedtls_pk_verify(
            &key,
            MBEDTLS_MD_SHA256,
            hash,
            32,
            sigDer,
            sigDerLength
        );

    mbedtls_pk_free(&key);
    return result == 0 ? 1 : 0;
}

static const il1_crypto_t &il1Crypto()
{
    static const il1_crypto_t crypto = {
        IL1_KEYRING,
        IL1_KEYRING_COUNT,
        il1Sha256,
        il1VerifyP256,
        nullptr
    };

    return crypto;
}

} // namespace

il1_status_t licenseIl1Check(
    const char *code,
    size_t length,
    il1_token_t *token
)
{
    return il1_check(
        &il1Crypto(),
        code,
        length,
        IL1_PRODUCT_SENSORFORGE,
        token
    );
}

bool licenseIl1EvaluateDevice(
    const char *code,
    const uint8_t hardwareId[16],
    uint32_t effectiveNow,
    il1_token_t *token,
    il1_result_t *result,
    il1_status_t *checkStatus
)
{
    memset(token, 0, sizeof(*token));
    memset(result, 0, sizeof(*result));
    result->mode = IL1_MODE_DEMO;

    il1_status_t status =
        licenseIl1Check(code, code ? strlen(code) : 0U, token);

    if (
        status == IL1_VALID &&
        token->type != IL1_T_LICENSE &&
        token->type != IL1_T_EVAL
    ) {
        // LEASE and KILL belong to PC products; a device never uses them.
        status = IL1_INVALID_FORMAT;
    }

    *checkStatus = status;
    result->status = status;

    if (status != IL1_VALID)
        return false;

    il1_input_t input = {};
    input.product_id = IL1_PRODUCT_SENSORFORGE;
    memcpy(input.hardware, hardwareId, 16);
    input.now = effectiveNow;
    input.license = token->type == IL1_T_LICENSE ? code : nullptr;
    input.lease = nullptr;
    input.eval = token->type == IL1_T_EVAL ? code : nullptr;
    input.kill = nullptr;

    il1_evaluate(&il1Crypto(), &input, result);

    return
        result->mode == IL1_MODE_FULL ||
        result->mode == IL1_MODE_SERVICE ||
        result->mode == IL1_MODE_TRIAL;
}

const char *licenseIl1KeyringName()
{
#if SENSORFORGE_IL1_STAGING_KEYS
    return "STAGING";
#else
    return "PRODUCTION";
#endif
}
