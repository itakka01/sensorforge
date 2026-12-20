/* il1 – itakka® LicenseCare token check. See il1.h. C99, no malloc, no I/O. */
#include "il1.h"

#include <string.h>

static const uint8_t ZERO16[16] = {0};

static int b64url_val(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '-') return 62;
    if (c == '_') return 63;
    return -1;
}

/* decode unpadded base64url; returns number of bytes or -1 */
static int b64url_decode(const char *s, size_t n, uint8_t *out, size_t cap)
{
    size_t o = 0;
    uint32_t acc = 0;
    int bits = 0;
    for (size_t i = 0; i < n; i++) {
        int v = b64url_val(s[i]);
        if (v < 0) return -1;
        acc = (acc << 6) | (uint32_t)v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            if (o >= cap) return -1;
            out[o++] = (uint8_t)(acc >> bits);
        }
    }
    if (bits >= 6) return -1;
    if (acc & ((1u << bits) - 1u)) return -1;   /* non-zero padding bits: only one spelling per code */
    return (int)o;
}

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* strips surrounding whitespace; splits into payload and signature */
static il1_status_t decode(const char *code, size_t len, uint8_t payload[64], uint8_t sig[64])
{
    if (!code) return IL1_MISSING;
    while (len && (*code == ' ' || *code == '\n' || *code == '\r' || *code == '\t')) { code++; len--; }
    while (len && (code[len - 1] == ' ' || code[len - 1] == '\n' || code[len - 1] == '\r' || code[len - 1] == '\t')) len--;
    if (len == 0) return IL1_MISSING;
    if (len > IL1_MAX_CODE_LEN || len < 4 || memcmp(code, "IL1:", 4) != 0) return IL1_INVALID_FORMAT;
    const char *p = code + 4;
    size_t rest = len - 4, dot = 0;
    while (dot < rest && p[dot] != '.') dot++;
    if (dot == rest) return IL1_INVALID_FORMAT;
    if (b64url_decode(p, dot, payload, IL1_PAYLOAD_LEN) != IL1_PAYLOAD_LEN) return IL1_INVALID_FORMAT;
    if (b64url_decode(p + dot + 1, rest - dot - 1, sig, IL1_SIG_LEN) != IL1_SIG_LEN) return IL1_INVALID_FORMAT;
    return IL1_VALID;
}

static il1_status_t parse(const uint8_t *b, il1_token_t *t)
{
    if (memcmp(b, "IL1\0", 4) != 0) return IL1_INVALID_FORMAT;
    memset(t, 0, sizeof *t);
    t->version = b[4];
    if (t->version != 1) return IL1_UNSUPPORTED_VERSION;
    t->type = b[5];
    if (t->type < IL1_T_LICENSE || t->type > IL1_T_KILL) return IL1_INVALID_FORMAT;
    t->product_id = rd16(b + 6);
    t->key_id = b[8];
    t->edition = b[9];
    t->flags = rd16(b + 10);
    t->issued = rd32(b + 12);
    t->expires = rd32(b + 16);
    memcpy(t->license_uuid, b + 20, 16);
    memcpy(t->binding, b + 36, 16);
    t->locks = rd32(b + 52);
    if (t->type == IL1_T_LICENSE) {
        t->seats = rd16(b + 56);
        t->updates_until = rd32(b + 60);
        if (t->edition != IL1_E_FULL && t->edition != IL1_E_SERVICE) return IL1_INVALID_FORMAT;
    } else if (t->type == IL1_T_LEASE || t->type == IL1_T_EVAL) {
        t->renew_after = rd32(b + 56);
    } else {
        t->reason = rd16(b + 56);
    }
    return IL1_VALID;
}

static uint8_t required_cap(const il1_token_t *t)
{
    switch (t->type) {
    case IL1_T_LICENSE: return t->edition == IL1_E_SERVICE ? IL1_CAP_LICENSE_SERVICE : IL1_CAP_LICENSE_FULL;
    case IL1_T_LEASE: return IL1_CAP_LEASE;
    case IL1_T_EVAL: return IL1_CAP_EVAL;
    default: return IL1_CAP_KILL;
    }
}

il1_status_t il1_parse_code(const char *code, size_t len, il1_token_t *out)
{
    uint8_t payload[64], sig[64];
    il1_status_t s = decode(code, len, payload, sig);
    return s == IL1_VALID ? parse(payload, out) : s;
}

il1_status_t il1_check(const il1_crypto_t *c, const char *code, size_t len, uint16_t product_id, il1_token_t *out)
{
    uint8_t payload[64], sig[64], hash[32];
    il1_status_t s = decode(code, len, payload, sig);
    if (s != IL1_VALID) return s;
    s = parse(payload, out);
    if (s != IL1_VALID) return s;
    const il1_key_t *key = NULL;
    for (size_t i = 0; i < c->key_count; i++)
        if (c->keys[i].key_id == out->key_id) { key = &c->keys[i]; break; }
    if (!key || !key->enabled) return IL1_KEY_NOT_ALLOWED;
    c->sha256(payload, sizeof payload, hash, c->user);
    if (!c->verify(key->pub, hash, sig, c->user)) return IL1_INVALID_SIGNATURE;
    if (!(key->caps & required_cap(out))) return IL1_KEY_NOT_ALLOWED;
    if (product_id && out->product_id != product_id) return IL1_WRONG_PRODUCT;
    return IL1_VALID;
}

uint32_t il1_effective_now(uint32_t system_now, uint32_t last_trusted)
{
    return system_now > last_trusted ? system_now : last_trusted;
}

static int is_zero(const uint8_t b[16]) { return memcmp(b, ZERO16, 16) == 0; }

static il1_status_t check_str(const il1_crypto_t *c, const char *code, uint16_t pid, il1_token_t *t)
{
    return code ? il1_check(c, code, strlen(code), pid, t) : IL1_MISSING;
}

void il1_evaluate(const il1_crypto_t *c, const il1_input_t *in, il1_result_t *r)
{
    memset(r, 0, sizeof *r);
    r->mode = IL1_MODE_DEMO;
    r->status = IL1_MISSING;
    il1_token_t lic, lease, ev, kill;
    il1_status_t ls = check_str(c, in->license, in->product_id, &lic);
    il1_status_t es = check_str(c, in->lease, in->product_id, &lease);
    il1_status_t vs = check_str(c, in->eval, in->product_id, &ev);
    /* devices (hardware id set) never evaluate KILL tokens */
    il1_status_t ks = is_zero(in->hardware) ? check_str(c, in->kill, in->product_id, &kill) : IL1_MISSING;
    if (ls == IL1_VALID && lic.type != IL1_T_LICENSE) ls = IL1_INVALID_FORMAT;
    if (es == IL1_VALID && lease.type != IL1_T_LEASE) es = IL1_INVALID_FORMAT;
    if (vs == IL1_VALID && ev.type != IL1_T_EVAL) vs = IL1_INVALID_FORMAT;
    if (ks == IL1_VALID && kill.type != IL1_T_KILL) ks = IL1_INVALID_FORMAT;

    /* proofs must belong to this installation */
    if (es == IL1_VALID && (is_zero(in->installation) || memcmp(lease.binding, in->installation, 16) != 0)) es = IL1_WRONG_DEVICE;
    if (vs == IL1_VALID) {
        int inst_ok = !is_zero(in->installation) && memcmp(ev.binding, in->installation, 16) == 0;
        int hw_ok = !is_zero(in->hardware) && memcmp(ev.binding, in->hardware, 16) == 0;   /* device trial extension */
        if (!inst_ok && !hw_ok) vs = IL1_WRONG_DEVICE;
    }
    if (ls == IL1_VALID && !is_zero(lic.binding) && (is_zero(in->hardware) || memcmp(lic.binding, in->hardware, 16) != 0))
        ls = IL1_WRONG_DEVICE;

    /* time floor (after type + binding checks): the clock is never before the issue time of a token for this device */
    uint32_t now = in->now;
    if (ls == IL1_VALID && lic.issued > now) now = lic.issued;
    if (es == IL1_VALID && lease.issued > now) now = lease.issued;
    if (vs == IL1_VALID && ev.issued > now) now = ev.issued;
    r->now_used = now;
    const int clock_ok = now >= IL1_TIME_PLAUSIBLE;

    /* 1. emergency shutdown: matching KILL, unless a newer LEASE/EVAL for this installation exists */
    if (ks == IL1_VALID) {
        int match = (!is_zero(kill.license_uuid) && ls == IL1_VALID && memcmp(kill.license_uuid, lic.license_uuid, 16) == 0)
                 || (!is_zero(kill.binding) && !is_zero(in->installation) && memcmp(kill.binding, in->installation, 16) == 0)
                 || (!is_zero(kill.binding) && !is_zero(in->hardware) && memcmp(kill.binding, in->hardware, 16) == 0);
        int lifted = (es == IL1_VALID && lease.issued > kill.issued) || (vs == IL1_VALID && ev.issued > kill.issued);
        if (match && !lifted) {
            r->mode = IL1_MODE_BLOCKED;
            r->status = IL1_REVOKED;
            r->kill_reason = kill.reason;
            if (ls == IL1_VALID) memcpy(r->license_uuid, lic.license_uuid, 16);
            return;
        }
    }

    /* 2. purchased licence */
    if (ls == IL1_VALID) {
        memcpy(r->license_uuid, lic.license_uuid, 16);
        if (lic.expires && clock_ok && now > lic.expires) {
            ls = IL1_EXPIRED;
        } else if (!is_zero(lic.binding)) {
            /* device licence: bound to hardware id, no proof needed, unlimited offline */
            if (is_zero(in->hardware) || memcmp(lic.binding, in->hardware, 16) != 0) {
                ls = IL1_WRONG_DEVICE;
            } else {
                r->mode = lic.edition == IL1_E_SERVICE ? IL1_MODE_SERVICE : IL1_MODE_FULL;
                r->status = clock_ok || !lic.expires ? IL1_VALID : IL1_TIME_UNAVAILABLE;
                r->locks = lic.locks;
                r->valid_until = lic.expires;
                return;
            }
        } else {
            /* PC licence: needs a matching lease (proof) */
            int lease_ok = es == IL1_VALID && memcmp(lease.license_uuid, lic.license_uuid, 16) == 0
                        && (!lease.expires || !clock_ok || now <= lease.expires);
            if (lease_ok) {
                r->mode = lic.edition == IL1_E_SERVICE ? IL1_MODE_SERVICE : IL1_MODE_FULL;
                r->status = clock_ok ? IL1_VALID : IL1_TIME_UNAVAILABLE;
                r->locks = lic.locks;
                r->valid_until = lease.expires;
                r->renew_due = now >= lease.issued + lease.renew_after;
                r->warn = lease.expires && now + 5u * 86400u > lease.expires;
                return;
            }
            ls = IL1_NEEDS_RENEWAL;
            r->renew_due = 1;
            r->warn = 1;
        }
    }

    /* 3. trial */
    if (vs == IL1_VALID && (!ev.expires || !clock_ok || now <= ev.expires)) {
        r->mode = IL1_MODE_TRIAL;
        r->status = ls == IL1_NEEDS_RENEWAL ? IL1_NEEDS_RENEWAL : IL1_VALID;
        r->locks = 0;
        r->valid_until = ev.expires;
        r->renew_due = 1;   /* trial: contact at every start when online */
        r->warn = now >= ev.issued + 3u * 86400u;
        return;
    }

    /* 4. demo */
    r->status = ls != IL1_MISSING ? ls : (vs == IL1_VALID ? IL1_EXPIRED : vs);
    if (r->status == IL1_MISSING && es != IL1_MISSING) r->status = es;
    r->renew_due = r->renew_due || in->eval != NULL || in->lease != NULL;
}

const char *il1_status_name(il1_status_t s)
{
    static const char *n[] = {"MISSING", "VALID", "INVALID_FORMAT", "INVALID_SIGNATURE", "KEY_NOT_ALLOWED",
                              "WRONG_DEVICE", "WRONG_PRODUCT", "UNSUPPORTED_VERSION", "EXPIRED",
                              "TIME_UNAVAILABLE", "STORAGE_ERROR", "NEEDS_RENEWAL", "REVOKED"};
    return (unsigned)s < sizeof n / sizeof n[0] ? n[s] : "UNKNOWN";
}

const char *il1_mode_name(il1_mode_t m)
{
    static const char *n[] = {"DEMO", "TRIAL", "FULL", "SERVICE", "BLOCKED"};
    return (unsigned)m < sizeof n / sizeof n[0] ? n[m] : "UNKNOWN";
}
