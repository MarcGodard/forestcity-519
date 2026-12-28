#pragma once
// Clean declarations for the TweetNaCl and BLAKE2b code compiled once in
// sign_crypto.cpp. Avoids putting third-party C implementations (and their
// macros) into every game TU.
#include <cstddef>
namespace sign {
using gf = long long[16];
int crypto_hash_sha512_tweet(unsigned char *, const unsigned char *,
                             unsigned long long);
int crypto_sign_ed25519_tweet(unsigned char *, unsigned long long *,
                              const unsigned char *, unsigned long long,
                              const unsigned char *);
int crypto_sign_ed25519_tweet_open(unsigned char *, unsigned long long *,
                                   const unsigned char *, unsigned long long,
                                   const unsigned char *);
int blake2b(void *out, size_t outlen, const void *key, size_t keylen,
            const void *in, size_t inlen);
void test_scalarbase(long long (*p)[16], const unsigned char *s);
void test_pack(unsigned char *r, long long (*p)[16]);

int crypto_hash(unsigned char *out, const unsigned char *in,
                unsigned long long n);
int crypto_sign(unsigned char *sm, unsigned long long *smlen,
                const unsigned char *m, unsigned long long n,
                const unsigned char *sk);

int crypto_sign_open(unsigned char *m, unsigned long long *mlen,
                     const unsigned char *sm, unsigned long long n,
                     const unsigned char *pk);

void scalarbase(gf p[4], const unsigned char *s);
void pack(unsigned char *r, gf p[4]);
} // namespace sign
