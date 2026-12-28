// TweetNaCl and BLAKE2b implementation, compiled once (originally inside
// src/update.h).
#include <cstddef>
#include <cstdlib>
namespace sign {
#include "sign/blake2b.c"
#include "sign/tweetnacl.c"
void randombytes(u8 *, u64) {
  abort();
} // only for making keys, which happens elsewhere
void test_scalarbase(long long (*p)[16], const unsigned char *s) {
  scalarbase(p, s);
}
void test_pack(unsigned char *r, long long (*p)[16]) { pack(r, p); }
} // namespace sign
