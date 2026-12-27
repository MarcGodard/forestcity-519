// What the game asks of a POSIX system, for Windows. Impl: windows/posix.cpp. No windows.h here: its near, far, min and Window clash with the game.
// Sockets are ints with SOCK set, so that read, write and close can tell them from files (linker --wrap, see Makefile).
#pragma once
#include <direct.h>
#include <errno.h>
#include <io.h>
#include <process.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

// ---- files and memory ----
enum { PROT_READ = 1, PROT_WRITE = 2, MAP_ANON = 1, MAP_PRIVATE = 2, MAP_SHARED = 4 };
#define MAP_FAILED ((void *)-1)
void *mmap(void *, size_t n, int, int flags, int fd, long long);  // only fresh memory, no files
int munmap(void *, size_t);
int mkdir(const char *path, int);
int fsync(int);
ssize_t readlink(const char *path, char *b, size_t n);  // knows "/proc/self/exe" only: the program, with forward slashes
ssize_t pread(int, void *, size_t, long long);
int unsetenv(const char *);
int setenv(const char *, const char *, int);
int getentropy(void *, size_t);
#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
#ifndef O_NONBLOCK
#define O_NONBLOCK 0x4000
#endif
enum { F_SETFL = 4, F_SETFD = 2, F_GETFL = 3, FD_CLOEXEC = 1 };
int fcntl(int, int, int = 0);

// ---- users ----
struct passwd {
  char *pw_dir;
};
inline unsigned getuid() { return 0; }
inline passwd *getpwuid(unsigned) { return nullptr; }

// ---- other programs: only the radio starts one, winRadioOpen below, so clips stay off ----
#ifndef SIGKILL
#define SIGKILL 9
#endif
#ifndef SIGPIPE
#define SIGPIPE 13
#endif
#ifndef WNOHANG
#define WNOHANG 1
#endif
#define WIFEXITED(s) 1
#define WEXITSTATUS(s) (s)
inline int fork() { return -1; }
inline int kill(int, int) { return -1; }
inline int link(const char *, const char *) { return -1; }
inline int waitpid(int, int *, int) { return -1; }
void *winHold(const char *what);        // a lock of that name for this program alone, or null
void winRelease(void *);
void winListed(const char *folder, const char *version);  // what Windows shows under Apps, when the setup has put the game there
void winCrashes(void (*broke)(unsigned code, const uint64_t *pc, int n));  // calls it when the program breaks, code 0: abort()
int winWhere(uint64_t pc, char *name, size_t n, uint64_t *off);           // which file that address is in and how far: 2 the program, 1 another, 0 none
bool winRuns(int pid);
void winSystem(char *b, size_t n);
void winProcessor(char *b, size_t n);
void winChips(char *b, size_t n);      // the graphics chips of this computer, with commas between
double winMemory();                    // GB
bool winBattery();                     // running on it now
long long winBoot();                                                      // when Windows was started, in seconds
void winStart(const char *exe);         // another program, and out
int winRestart(const char *arg);        // this program anew
bool winShow(const char *url);          // in the player's browser
typedef int posix_spawn_file_actions_t;
inline int posix_spawn_file_actions_init(int *) { return 0; }
inline int posix_spawn_file_actions_destroy(int *) { return 0; }
inline int posix_spawn_file_actions_adddup2(int *, int, int) { return 0; }
inline int posix_spawn_file_actions_addopen(int *, int, const char *, int, int) { return 0; }
inline int posix_spawnp(pid_t *, const char *, const int *, const void *, char *const *, char *const *) { return -1; }
typedef uint64_t winSigset;
#define sigset_t winSigset
inline int sigemptyset(sigset_t *s) { return *s = 0, 0; }
inline int sigaddset(sigset_t *, int) { return 0; }
#ifndef SIG_BLOCK
#define SIG_BLOCK 0
#endif
#undef pthread_sigmask
#define pthread_sigmask(a, b, c) 0

// ---- libraries ----
enum { RTLD_NOW = 2, RTLD_LOCAL = 0 };
void *dlopen(const char *, int);
void *dlsym(void *, const char *);

// ---- sockets ----
enum { SOCK = 0x40000000 };
inline int winSocket(int fd) { return fd & ~SOCK; }
typedef int socklen_t;
struct in_addr {
  uint32_t s_addr;
};
struct sockaddr {
  unsigned short sa_family;
  char sa_data[14];
};
struct sockaddr_in {
  unsigned short sin_family, sin_port;
  in_addr sin_addr;
  char pad[8];
};
struct addrinfo {  // as ADDRINFOA
  int ai_flags, ai_family, ai_socktype, ai_protocol;
  size_t ai_addrlen;
  char *ai_canonname;
  sockaddr *ai_addr;
  addrinfo *ai_next;
};
struct pollfd {
  int fd;
  short events, revents;
};
enum { AF_INET = 2, SOCK_STREAM = 1, SOL_SOCKET = 0xffff, SO_ERROR = 0x1007, IPPROTO_TCP = 6, TCP_NODELAY = 1 };
enum { POLLIN = 1, POLLOUT = 4, POLLERR = 8, POLLHUP = 16, POLLNVAL = 32 };
int winPollRaw(void *, unsigned n, int ms);
int winSocketNew(int, int, int);
int winConnect(int, const sockaddr *, size_t);
int winGetaddrinfo(const char *, const char *, const addrinfo *, addrinfo **);
void winFreeaddrinfo(addrinfo *);
int winSetsockopt(int, int, int, const void *, int);
int winGetsockopt(int, int, int, void *, socklen_t *);
ssize_t winRecv(int, void *, size_t, int);
ssize_t winSend(int, const void *, size_t, int);
int pipe(int p[2]);  // two sockets
int winRadioOpen(const char *const *arg);  // the program that receives a station, without a window; 0: it does not start
int winRadioRead(int id, int log, void *b, int n, int ms);
void winRadioClose(int id);
inline int poll(pollfd *p, unsigned n, int ms) { return winPollRaw(p, n, ms); }
inline int socket(int a, int b, int c) { return winSocketNew(a, b, c); }
inline int connect(int s, const sockaddr *a, size_t n) { return winConnect(s, a, n); }
inline int getaddrinfo(const char *h, const char *p, const addrinfo *w, addrinfo **o) { return winGetaddrinfo(h, p, w, o); }
inline void freeaddrinfo(addrinfo *a) { winFreeaddrinfo(a); }
inline int setsockopt(int s, int l, int o, const void *v, int n) { return winSetsockopt(s, l, o, v, n); }
inline int getsockopt(int s, int l, int o, void *v, socklen_t *n) { return winGetsockopt(s, l, o, v, n); }
inline ssize_t recv(int s, void *b, size_t n, int f) { return winRecv(s, b, n, f); }
inline ssize_t send(int s, const void *b, size_t n, int f) { return winSend(s, b, n, f); }
// a clip to the phone: no clips, no phone
enum { IFF_UP = 1, IFF_LOOPBACK = 8, IFF_POINTOPOINT = 16 };
struct ifaddrs {
  ifaddrs *ifa_next;
  char *ifa_name;
  unsigned ifa_flags;
  sockaddr *ifa_addr;
};
inline int getifaddrs(ifaddrs **) { return -1; }
inline void freeifaddrs(ifaddrs *) {}
inline int bind(int, const sockaddr *, int) { return -1; }
inline int listen(int, int) { return -1; }
enum { SHUT_WR = 1, SO_NOSIGPIPE = 0 };
inline int shutdown(int, int) { return -1; }
inline int accept(int, sockaddr *, socklen_t *) { return -1; }
inline int getsockname(int, sockaddr *, socklen_t *) { return -1; }
inline uint32_t htonl(uint32_t v) { return __builtin_bswap32(v); }
inline uint32_t ntohl(uint32_t v) { return __builtin_bswap32(v); }
inline uint16_t htons(uint16_t v) { return __builtin_bswap16(v); }
inline uint16_t ntohs(uint16_t v) { return __builtin_bswap16(v); }
