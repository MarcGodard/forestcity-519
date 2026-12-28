// The updater without the game around it, for tools/update_test.py. Built twice, with GAME_VERSION 0.1 and 0.2. Its key is for nothing else: everybody knows it.
#define GAME_TEST
#define UPDATE_TEST
#define UPDATE_KEY testKey().c_str()
#include <string>
static std::string testKey();
#if defined(UPDATE_APP) && defined(__linux__)  // the way of a Mac, tried on Linux: the same exchange of two folders under its other name
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#define RENAME_SWAP RENAME_EXCHANGE
static int renamex_np(const char *a, const char *b, unsigned f) { return renameat2(AT_FDCWD, a, AT_FDCWD, b, f); }
static int _NSGetExecutablePath(char *b, uint32_t *n) {
  const ssize_t k = readlink("/proc/self/exe", b, *n - 1);
  return k > 0 ? b[k] = 0 : -1;
}
#endif
#include "../src/game_headers.h"
// Slim headers carry declarations; compile the updater's implementation here with UPDATE_TEST
// and the test UPDATE_KEY macro above (link with the non-update, non-window objects).
#undef GAME_VERSION
#ifdef TEST_VERSION_STR
#define GAME_VERSION TEST_VERSION_STR
#else
#define GAME_VERSION "0.1"
#endif
#include "../src/update.cpp"
static const std::string SEED(32, '\7'), ID = "forestci";
static std::string secret(std::string *pub = nullptr) {  // as crypto_sign_keypair, from the seed
  unsigned char d[64], pk[32];
  sign::gf p[4];
  sign::crypto_hash(d, (const unsigned char *)SEED.data(), 32);
  d[0] &= 248, d[31] &= 127, d[31] |= 64;
  sign::scalarbase(p, d), sign::pack(pk, p);
  if (pub) *pub = std::string((char *)pk, 32);
  return SEED + std::string((char *)pk, 32);
}
static std::string testKey() {
  static const std::string k = [] {
    std::string p;
    secret(&p);
    return Wire::pack64("untrusted comment: test\n" + Wire::pack64("Ed" + ID + p) + "\n");
  }();
  return k;
}
static std::string by(const std::string &m) {
  std::string o(64 + m.size(), 0);
  unsigned long long n;
  sign::crypto_sign((unsigned char *)&o[0], &n, (const unsigned char *)m.data(), m.size(), (const unsigned char *)secret().data());
  return o.substr(0, 64);
}
static void say(const std::string &s) { Update::told(s.c_str()); }
[[noreturn]] static void end(int n = 0) { say("end"), _exit(n); }
int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IONBF, 0);
  std::string z;
  if (argc == 5 && !strcmp(argv[1], "sign")) {  // file, name, version
    Shelf::read(argv[2], z);
    char h[64];
    sign::blake2b(h, 64, nullptr, 0, z.data(), z.size());
    const std::string s = by(std::string(h, 64)), said = std::string("timestamp:1\tfile:") + argv[3] + "\tversion:" + argv[4];
    return printf("%s\n", Wire::pack64("untrusted comment: test\n" + Wire::pack64("ED" + ID + s) + "\ntrusted comment: " + said + "\n" + Wire::pack64(by(s + said)) + "\n").c_str()), 0;
  }
  if (argc == 7 && !strcmp(argv[1], "verify")) {  // file, sig file, key file, name, version
    std::string s, k;
    Shelf::read(argv[2], z), Shelf::read(argv[3], s), Shelf::read(argv[4], k);
    return printf("%s\n", Signed::good(z, s, k, argv[5], argv[6]) ? "good" : "bad"), 0;
  }
  if (argc == 4 && !strcmp(argv[1], "unpack")) {  // file, folder
    Unpack u;
    u.to = argv[3], u.stop = [] { return false; };
    Shelf::read(argv[2], z);
    return printf("%s\n", (std::string(argv[2]).find(".zip") != std::string::npos ? u.zip(z) : u.tar(z)) ? "unpacked" : "refused"), 0;
  }
  if (argc == 3 && !strcmp(argv[1], "load")) {  // address: over the real line
    static Fetch f;
    f.start([&] { const bool ok = f.load(argv[2], 50 << 20, z); printf(ok ? "loaded %zu\n" : "nothing\n", z.size()); });
    while (f.state == Wire::CALLING) usleep(10000);
    return printf("%s\n", f.why.c_str()), 0;
  }
  update.first();
  say("running " GAME_VERSION);
  if (const char *b = getenv("UPDATE_BAD"); b && !strcmp(b, GAME_VERSION)) say("falls over"), end(3);
  update.title();
  if (getenv("UPDATE_STAY")) sleep(600);
  if (getenv("UPDATE_NO_LOOK")) end();
  while (update.looking() && !update.offer()) usleep(10000);
  if (!update.offer()) say("no offer"), end();
  say("offer " + update.version);
  if (!update.here.empty()) say("but: " + update.here), end();
  if (!getenv("UPDATE_YES")) end();
  update.take();
  const char *cancel = getenv("UPDATE_CANCEL");
  while (update.phase == Update::LOADING || update.phase == Update::OPENING) {
    if (cancel && update.share() > .2f) update.cancel(), say(update.phase == Update::THERE ? "cancelled" : "not cancelled"), end();
    usleep(5000);
  }
  if (update.phase != Update::SET) say("sorry: " + update.word), end();
  update.leave();
  say("did not start"), end(4);
}
