// The system calls of include/win.h on Windows.
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#include <direct.h>
#include <dxgi.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <csignal>
#include <algorithm>
#include <ctime>
#include <mutex>
#include <string>
#include <vector>

extern "C" {  // laptops with two graphics chips: the strong one
__declspec(dllexport) DWORD NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

static const int SOCK_BIT = 0x40000000;
static SOCKET so(int fd) { return (SOCKET)(fd & ~SOCK_BIT); }
static int bad() {
  const int e = WSAGetLastError();
  errno = e == WSAEWOULDBLOCK ? EAGAIN : e == WSAEINTR ? EINTR : EIO;
  return -1;
}

// Before anything else runs: exact files, a home folder, short sleeps, the network, words of the game into a file.
static struct Start {
  Start() {
    _fmode = _O_BINARY;
    if (const wchar_t *h = _wgetenv(L"USERPROFILE"); h && !_wgetenv(L"HOME")) {
      std::wstring s = h;
      for (wchar_t &c : s)
        if (c == L'\\') c = L'/';
      _wputenv_s(L"HOME", s.c_str());
    }
    timeBeginPeriod(1);
    WSADATA d;
    WSAStartup(MAKEWORD(2, 2), &d);
    if (!getenv("GRIDLOCK_SHOTS") && _fileno(stderr) < 0) {
      wchar_t t[MAX_PATH + 40];
      const DWORD n = GetTempPathW(MAX_PATH, t);
      wcscpy(t + n, L"forest-city-log.txt");
      if (_wfreopen(t, L"w", stderr)) setvbuf(stderr, nullptr, _IONBF, 0);
    }
  }
} start;

void *mmap(void *, size_t n, int, int, int fd, long long) {
  void *p = fd < 0 ? VirtualAlloc(nullptr, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) : nullptr;
  return p ? p : (void *)-1;
}
int munmap(void *p, size_t) { return VirtualFree(p, 0, MEM_RELEASE) ? 0 : -1; }
int mkdir(const char *p, int) { return _mkdir(p); }
int fsync(int f) { return _commit(f); }
ssize_t readlink(const char *p, char *b, size_t n) {
  if (strcmp(p, "/proc/self/exe")) return -1;
  wchar_t w[4096];
  const DWORD k = GetModuleFileNameW(nullptr, w, 4096);
  const int m = k && k < 4096 ? WideCharToMultiByte(CP_ACP, 0, w, (int)k, b, (int)n, nullptr, nullptr) : 0;  // CP_ACP is UTF-8, see app.manifest
  for (int i = 0; i < m; i++)
    if (b[i] == '\\') b[i] = '/';
  return m > 0 ? m : -1;
}
ssize_t pread(int f, void *b, size_t n, long long at) { return _lseeki64(f, at, SEEK_SET) < 0 ? -1 : _read(f, b, (unsigned)n); }
int setenv(const char *k, const char *v, int) { return _putenv_s(k, v); }
int unsetenv(const char *k) { return _putenv_s(k, ""); }
int getentropy(void *p, size_t n) { return BCryptGenRandom(nullptr, (PUCHAR)p, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0 ? -1 : 0; }
void *dlopen(const char *n, int) { return (void *)LoadLibraryExA(n, nullptr, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32); }  // never from the folder somebody happens to be in
void *dlsym(void *l, const char *n) { return (void *)GetProcAddress((HMODULE)l, n); }
int winRestart(const char *arg) {
  wchar_t me[4096], a[300];
  GetModuleFileNameW(nullptr, me, 4096);
  MultiByteToWideChar(CP_UTF8, 0, arg, -1, a, 300);
  std::wstring line = L"\"" + std::wstring(me) + L"\" \"" + a + L"\"";
  STARTUPINFOW s{sizeof s};
  PROCESS_INFORMATION p{};
  if (!CreateProcessW(me, &line[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &s, &p)) return -1;
  ExitProcess(0);
}
void *winHold(const char *what) {
  uint64_t h = 14695981039346656037ull;
  for (const char *c = what; *c; c++) h = (h ^ (uint64_t)tolower((unsigned char)*c)) * 1099511628211ull;
  wchar_t n[64];
  swprintf(n, 64, L"Local\\ForestCity-%08x%08x", (unsigned)(h >> 32), (unsigned)h);
  HANDLE m = CreateMutexW(nullptr, FALSE, n);
  if (m && GetLastError() == ERROR_ALREADY_EXISTS) CloseHandle(m), m = nullptr;
  return m;
}
void winRelease(void *m) { CloseHandle((HANDLE)m); }
void winListed(const char *folder, const char *version) {
  static const wchar_t *const K = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Forest City";
  wchar_t at[4096], in[4096] = L"", was[64] = L"", now[64];
  DWORD n = sizeof in, m = sizeof was;
  if (!MultiByteToWideChar(CP_UTF8, 0, folder, -1, at, 4096) || !MultiByteToWideChar(CP_UTF8, 0, version, -1, now, 64)) return;
  for (wchar_t *c = at; *c; c++)
    if (*c == L'/') *c = L'\\';
  if (RegGetValueW(HKEY_CURRENT_USER, K, L"InstallLocation", RRF_RT_REG_SZ, nullptr, in, &n) || _wcsicmp(at, in)) return;  // another copy, unzipped somewhere
  if (!RegGetValueW(HKEY_CURRENT_USER, K, L"DisplayVersion", RRF_RT_REG_SZ, nullptr, was, &m) && !wcscmp(was, now)) return;
  RegSetKeyValueW(HKEY_CURRENT_USER, K, L"DisplayVersion", REG_SZ, now, (DWORD)((wcslen(now) + 1) * sizeof *now));
}
// ---- when it breaks, for src/report.h ----
static void (*gBroke)(unsigned, const uint64_t *, int);
static LPTOP_LEVEL_EXCEPTION_FILTER gFilter;
static int unwind(CONTEXT c, uint64_t *pc, int most) {
  int n = 0;
  while (n < most && (c.Rip || !n)) {
    pc[n] = c.Rip - (n ? 1 : 0);  // of the callers the call, not what comes after it
    n++;
    DWORD64 base = 0, frame = 0;
    void *data = nullptr;
    if (RUNTIME_FUNCTION *f = RtlLookupFunctionEntry(c.Rip, &base, nullptr)) RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, f, &c, &data, &frame, nullptr);
    else {  // a leaf, or a jump into nowhere: the way back lies on top of the stack
      if (n > 1 || IsBadReadPtr((void *)c.Rsp, 8)) break;
      c.Rip = *(DWORD64 *)c.Rsp, c.Rsp += 8;
    }
  }
  return n;
}
static LONG WINAPI filter(EXCEPTION_POINTERS *e) {
  uint64_t pc[40];
  gBroke(e->ExceptionRecord->ExceptionCode, pc, unwind(*e->ContextRecord, pc, 40));
  return gFilter ? gFilter(e) : EXCEPTION_CONTINUE_SEARCH;
}
static void aborted(int) {
  CONTEXT c;
  RtlCaptureContext(&c);
  uint64_t pc[40];
  gBroke(0, pc, unwind(c, pc, 40));
}
void winCrashes(void (*broke)(unsigned, const uint64_t *, int)) {
  gBroke = broke;
  ULONG room = 1 << 16;
  SetThreadStackGuarantee(&room);  // for when the stack itself has run out
  gFilter = SetUnhandledExceptionFilter(filter);
  signal(SIGABRT, aborted);
}
int winWhere(uint64_t pc, char *name, size_t n, uint64_t *off) {
  HMODULE m;
  if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)pc, &m)) return 0;
  *off = pc - (uint64_t)m;
  if (m == GetModuleHandleA(nullptr)) return 2;
  return GetModuleFileNameA(m, name, (DWORD)n) ? 1 : 0;
}
bool winRuns(int pid) {
  HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, (DWORD)pid);
  const bool on = h && WaitForSingleObject(h, 0) == WAIT_TIMEOUT;
  if (h) CloseHandle(h);
  return on;
}
void winSystem(char *b, size_t n) {
  OSVERSIONINFOW v{sizeof v};
  if (auto f = (LONG(WINAPI *)(OSVERSIONINFOW *))(void *)GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlGetVersion")) f(&v);
  const bool wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version");
  snprintf(b, n, "Windows %lu.%lu.%lu, x86_64%s", v.dwMajorVersion, v.dwMinorVersion, v.dwBuildNumber, wine ? ", wine" : "");
}
void winProcessor(char *b, size_t n) {
  DWORD k = (DWORD)n;
  if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", RRF_RT_REG_SZ, nullptr, b, &k)) *b = 0;
}
void winChips(char *b, size_t n) {
  *b = 0;
  HMODULE lib = LoadLibraryExA("dxgi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);  // knows both chips of a laptop, also the one that no screen hangs on
  auto make = lib ? (HRESULT(WINAPI *)(REFIID, void **))(void *)GetProcAddress(lib, "CreateDXGIFactory1") : nullptr;
  IDXGIFactory1 *f = nullptr;
  if (!make || FAILED(make(__uuidof(IDXGIFactory1), (void **)&f)) || !f) return;
  IDXGIAdapter1 *a = nullptr;
  for (UINT i = 0; i < 8 && f->EnumAdapters1(i, &a) == S_OK; i++) {
    DXGI_ADAPTER_DESC1 d{};
    char t[200] = "";
    if (SUCCEEDED(a->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) WideCharToMultiByte(CP_UTF8, 0, d.Description, -1, t, sizeof t, nullptr, nullptr);
    a->Release();
    const size_t k = strlen(b);
    if (*t) snprintf(b + k, n - k, "%s%s", k ? ", " : "", t);
  }
  f->Release();
}
double winMemory() {
  MEMORYSTATUSEX m{sizeof m};
  return GlobalMemoryStatusEx(&m) ? m.ullTotalPhys / 1073741824. : 0;
}
bool winBattery() {
  SYSTEM_POWER_STATUS s{};
  return GetSystemPowerStatus(&s) && s.ACLineStatus == 0;
}
long long winBoot() { return (long long)time(nullptr) - (long long)(GetTickCount64() / 1000); }
void winStart(const char *exe) {
  wchar_t w[4096];
  if (!MultiByteToWideChar(CP_UTF8, 0, exe, -1, w, 4096)) return;
  for (wchar_t *c = w; *c; c++)
    if (*c == L'/') *c = L'\\';
  std::wstring line = L"\"" + std::wstring(w) + L"\"";
  STARTUPINFOW s{sizeof s};
  PROCESS_INFORMATION p{};
  if (CreateProcessW(w, &line[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &s, &p)) ExitProcess(0);
}
bool winShow(const char *url) {
  if (strncmp(url, "https://", 8) && strncmp(url, "http://", 7)) return false;
  return (intptr_t)ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL) > 32;
}

// ---- the radio's child, see src/live_radio.h ----
static struct Child {
  HANDLE job, of[2];  // sound, log
} gChild[8];
static std::mutex gChildLock;
int winRadioOpen(const char *const *arg) {
  std::wstring line;
  for (const char *const *a = arg; *a; a++) {
    wchar_t w[4096];
    if (strchr(*a, '"') || !MultiByteToWideChar(CP_UTF8, 0, *a, -1, w, 4096)) return 0;
    for (wchar_t *c = w; a == arg && *c; c++)
      if (*c == L'/') *c = L'\\';
    line += (line.empty() ? L"\"" : L" \"") + std::wstring(w) + L"\"";
  }
  Child c{};
  SECURITY_ATTRIBUTES open{sizeof open, nullptr, TRUE};
  HANDLE to[3] = {CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &open, OPEN_EXISTING, 0, nullptr), nullptr, nullptr};
  bool ok = to[0] != INVALID_HANDLE_VALUE;
  for (int i : {0, 1}) ok = ok && CreatePipe(&c.of[i], &to[i + 1], &open, 1 << 17) && SetHandleInformation(c.of[i], HANDLE_FLAG_INHERIT, 0);
  // It dies with the game, however that ends.
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION l{};
  l.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  ok = ok && (c.job = CreateJobObjectW(nullptr, nullptr)) && SetInformationJobObject(c.job, JobObjectExtendedLimitInformation, &l, sizeof l);
  // Only these three go to it, not the end of a pipe that another radio opens just now.
  SIZE_T room = 0;
  InitializeProcThreadAttributeList(nullptr, 1, 0, &room);
  std::vector<char> list(room);
  STARTUPINFOEXW s{};
  s.StartupInfo.cb = sizeof s, s.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  s.StartupInfo.hStdInput = to[0], s.StartupInfo.hStdOutput = to[1], s.StartupInfo.hStdError = to[2];
  s.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)list.data();
  const bool made = ok && InitializeProcThreadAttributeList(s.lpAttributeList, 1, 0, &room);
  PROCESS_INFORMATION p{};
  ok = made && UpdateProcThreadAttribute(s.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, to, sizeof to, nullptr, nullptr) &&
       CreateProcessW(nullptr, &line[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &s.StartupInfo, &p);
  if (made) DeleteProcThreadAttributeList(s.lpAttributeList);
  if (ok) {
    if (!AssignProcessToJobObject(c.job, p.hProcess)) TerminateProcess(p.hProcess, 1), ok = false;
    ResumeThread(p.hThread);
    CloseHandle(p.hThread), CloseHandle(p.hProcess);
  }
  for (HANDLE h : to)
    if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h);
  if (ok) {
    std::lock_guard<std::mutex> g(gChildLock);
    for (int i = 0; i < 8; i++)
      if (!gChild[i].job) return gChild[i] = c, i + 1;
  }
  for (HANDLE h : {c.job, c.of[0], c.of[1]})
    if (h) CloseHandle(h);
  return 0;
}
int winRadioRead(int id, int log, void *b, int n, int ms) {
  const HANDLE h = gChild[id - 1].of[log];
  for (;; ms -= 5) {
    DWORD k = 0;
    if (!PeekNamedPipe(h, nullptr, 0, nullptr, &k, nullptr)) return 0;
    if (k) return ReadFile(h, b, std::min((DWORD)n, k), &k, nullptr) ? (int)k : 0;
    if (ms <= 0) return -1;
    Sleep(5);
  }
}
void winRadioClose(int id) {
  std::lock_guard<std::mutex> g(gChildLock);
  Child &c = gChild[id - 1];
  for (HANDLE h : {c.job, c.of[0], c.of[1]}) CloseHandle(h);  // the job is the last to hold it
  c = {};
}

// ---- sockets ----
struct Poll {
  int fd;
  short events, revents;
};
int winPollRaw(void *q, unsigned n, int ms) {
  Poll *p = (Poll *)q;
  WSAPOLLFD f[16];
  if (n > 16) return -1;
  for (unsigned i = 0; i < n; i++) f[i] = {so(p[i].fd), (SHORT)((p[i].events & 1 ? POLLRDNORM : 0) | (p[i].events & 4 ? POLLWRNORM : 0)), 0};
  const int k = WSAPoll(f, n, ms);
  for (unsigned i = 0; i < n; i++) {
    const SHORT r = f[i].revents;
    p[i].revents = (short)((r & POLLRDNORM ? 1 : 0) | (r & POLLWRNORM ? 4 : 0) | (r & POLLERR ? 8 : 0) | (r & POLLHUP ? 16 : 0) | (r & POLLNVAL ? 32 : 0));
  }
  return k < 0 ? bad() : k;
}
static int keep(SOCKET s) {
  if (s == INVALID_SOCKET) return bad();
  if (s >= (SOCKET)SOCK_BIT) return closesocket(s), errno = EMFILE, -1;
  return (int)s | SOCK_BIT;
}
int winSocketNew(int a, int b, int c) { return keep(WSASocketW(a, b, c, nullptr, 0, WSA_FLAG_OVERLAPPED | WSA_FLAG_NO_HANDLE_INHERIT)); }
int winConnect(int s, const struct sockaddr *a, size_t n) {
  if (!connect(so(s), a, (int)n)) return 0;
  const int e = WSAGetLastError();
  errno = e == WSAEWOULDBLOCK || e == WSAEINPROGRESS ? EINPROGRESS : EIO;
  return -1;
}
int winGetaddrinfo(const char *h, const char *p, const struct addrinfo *w, struct addrinfo **o) { return getaddrinfo(h, p, w, o); }
void winFreeaddrinfo(struct addrinfo *a) { freeaddrinfo(a); }
int winSetsockopt(int s, int l, int o, const void *v, int n) { return setsockopt(so(s), l, o, (const char *)v, n) ? bad() : 0; }
int winGetsockopt(int s, int l, int o, void *v, int *n) { return getsockopt(so(s), l, o, (char *)v, n) ? bad() : 0; }
ssize_t winRecv(int s, void *b, size_t n, int f) {
  const int k = recv(so(s), (char *)b, (int)n, f);
  return k < 0 ? bad() : k;
}
ssize_t winSend(int s, const void *b, size_t n, int f) {
  const int k = send(so(s), (const char *)b, (int)n, f);
  return k < 0 ? bad() : k;
}
int fcntl(int f, int what, int v) {
  if (f & SOCK_BIT && what == 4) {
    u_long on = (v & 0x4000) != 0;
    return ioctlsocket(so(f), FIONBIO, &on) ? bad() : 0;
  }
  return 0;
}
int pipe(int p[2]) {  // connected through this computer's own address, and only with each other
  SOCKET l = socket(AF_INET, SOCK_STREAM, 0), a = INVALID_SOCKET, b = INVALID_SOCKET;
  sockaddr_in at{}, who{};
  int n = sizeof at, m = sizeof who, me = sizeof at;
  at.sin_family = AF_INET;
  at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  bool ok = l != INVALID_SOCKET && !bind(l, (sockaddr *)&at, sizeof at) && !listen(l, 1) && !getsockname(l, (sockaddr *)&at, &n);
  ok = ok && (b = socket(AF_INET, SOCK_STREAM, 0)) != INVALID_SOCKET && !connect(b, (sockaddr *)&at, sizeof at);
  ok = ok && (a = accept(l, (sockaddr *)&who, &m)) != INVALID_SOCKET && !getsockname(b, (sockaddr *)&at, &me) && at.sin_port == who.sin_port;
  if (l != INVALID_SOCKET) closesocket(l);
  if (!ok) {
    if (a != INVALID_SOCKET) closesocket(a);
    if (b != INVALID_SOCKET) closesocket(b);
    errno = EMFILE;
    return -1;
  }
  p[0] = keep(a), p[1] = keep(b);
  return p[0] < 0 || p[1] < 0 ? -1 : 0;
}

extern "C" {
int __real_close(int);
int __real_read(int, void *, unsigned);
int __real_write(int, const void *, unsigned);
int __real_rename(const char *, const char *);
int __wrap_close(int f) { return f & SOCK_BIT && f > 0 ? closesocket(so(f)) : __real_close(f); }
int __wrap_read(int f, void *b, unsigned n) { return f & SOCK_BIT && f > 0 ? (int)winRecv(f, b, n, 0) : __real_read(f, b, n); }
int __wrap_write(int f, const void *b, unsigned n) { return f & SOCK_BIT && f > 0 ? (int)winSend(f, b, n, 0) : __real_write(f, b, n); }
int __wrap_rename(const char *a, const char *b) { return MoveFileExA(a, b, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : (errno = EACCES, -1); }  // over an old save, too
int __wrap_usleep(unsigned us) {  // Sleep() alone is too coarse for even pictures
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 2
#endif
  static thread_local HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  LARGE_INTEGER d;
  d.QuadPart = -(LONGLONG)us * 10;
  if (t && SetWaitableTimer(t, &d, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(t, INFINITE);
  else Sleep((us + 999) / 1000);
  return 0;
}
}
