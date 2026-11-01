// sha1.c - SHA-1 (FIPS 180-1) and HMAC-SHA1 (RFC 2104) for the save signatures.
#include "files.h"

static u32 rol(u32 x, int n) { return (x << n) | (x >> (32 - n)); }

static void block(PonSha1* s, const u8* p) {
    u32 w[80];
    for (int i = 0; i < 16; i++) w[i] = (u32)p[4 * i] << 24 | (u32)p[4 * i + 1] << 16 | (u32)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    u32 a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4];
    for (int i = 0; i < 80; i++) {
        u32 f, k;
        if (i < 20) f = (b & c) | (~b & d), k = 0x5A827999;
        else if (i < 40) f = b ^ c ^ d, k = 0x6ED9EBA1;
        else if (i < 60) f = (b & c) | (b & d) | (c & d), k = 0x8F1BBCDC;
        else f = b ^ c ^ d, k = 0xCA62C1D6;
        u32 t = rol(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rol(b, 30);
        b = a;
        a = t;
    }
    s->h[0] += a;
    s->h[1] += b;
    s->h[2] += c;
    s->h[3] += d;
    s->h[4] += e;
}

void pon_sha1_init(PonSha1* s) {
    static const u32 iv[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    memcpy(s->h, iv, sizeof iv);
    s->len = 0;
    s->n = 0;
}

void pon_sha1_update(PonSha1* s, const void* data, size_t n) {
    const u8* p = data;
    s->len += n;
    while (n) {
        u32 take = 64 - s->n;
        if (take > n) take = (u32)n;
        memcpy(s->buf + s->n, p, take);
        s->n += take;
        p += take;
        n -= take;
        if (s->n == 64) {
            block(s, s->buf);
            s->n = 0;
        }
    }
}

void pon_sha1_final(PonSha1* s, u8 out[20]) {
    u64 bits = s->len * 8;
    u8 pad = 0x80;
    pon_sha1_update(s, &pad, 1);
    u8 zero = 0;
    while (s->n != 56) pon_sha1_update(s, &zero, 1);
    u8 len[8];
    for (int i = 0; i < 8; i++) len[i] = (u8)(bits >> (56 - 8 * i));
    pon_sha1_update(s, len, 8);
    for (int i = 0; i < 5; i++) {
        out[4 * i] = (u8)(s->h[i] >> 24);
        out[4 * i + 1] = (u8)(s->h[i] >> 16);
        out[4 * i + 2] = (u8)(s->h[i] >> 8);
        out[4 * i + 3] = (u8)s->h[i];
    }
}

void pon_hmac_sha1(const u8* key, size_t keylen, const void* data, size_t n, u8 out[20]) {
    u8 k[64] = {0}, pad[64], inner[20];
    if (keylen > 64) {
        PonSha1 s;
        pon_sha1_init(&s);
        pon_sha1_update(&s, key, keylen);
        pon_sha1_final(&s, k);
    } else {
        memcpy(k, key, keylen);
    }
    PonSha1 s;
    for (int i = 0; i < 64; i++) pad[i] = k[i] ^ 0x36;
    pon_sha1_init(&s);
    pon_sha1_update(&s, pad, 64);
    pon_sha1_update(&s, data, n);
    pon_sha1_final(&s, inner);
    for (int i = 0; i < 64; i++) pad[i] = k[i] ^ 0x5C;
    pon_sha1_init(&s);
    pon_sha1_update(&s, pad, 64);
    pon_sha1_update(&s, inner, 20);
    pon_sha1_final(&s, out);
}
