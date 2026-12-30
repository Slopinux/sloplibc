# sloplibc status

Only verified facts, current state only: replace outdated text, do not add a log
(AGENTS.md §2). Older evidence: [STATUS-ARCHIVE.md](https://github.com/Slopinux/slopinux/blob/main/docs/STATUS-ARCHIVE.md).

## In progress

| Agent / model | Since | Task |
|---|---|---|

## State

### sloplibc

- **State:** UNIT-TESTED
- **Implemented:** x86_64 `_start` (argc/argv/envp), C startup (environ, auxv, `main(argc, argv, envp)`), raw syscall entry and range check, `write`, `getpid` (`pid_t`), `_exit`, `slop_reboot`, `brk`; `access`; process control (`fork` `execve` `waitpid` `wait4` `dup2` `pipe` `pipe2` `setsid` `setpgid` `getpgrp`), signals (`sigemptyset` `sigfillset` `sigaddset` `sigdelset` `sigismember` `sigprocmask` `signalfd` `kill`, `sigaction` `sigaltstack` `raise`, D-165), terminals (`tcgetattr` `tcsetattr` `tcflow` `tcgetpgrp` `tcsetpgrp`, complete termios flag and `c_cc` constants), `times`; filesystem (`chdir` `getcwd` `mkdir` `rmdir` `mknod` `chmod` `chown` `rename` `link` `symlink` `readlink` `utimensat` `umask` `sync` `mount` `umount2` `statfs` `fstatfs` `ftruncate`), `getuid`/`getgid`/`geteuid`/`getegid`, the `setuid`/`setgid`/`setreuid`/`setregid`/`setresuid`/`setresgid` family with `seteuid`/`setegid`, `getgroups`/`setgroups`/`initgroups`, `ioctl`/`isatty` (`sys/ioctl.h`, Stage 6 #2b), `uname`, `klogctl`, Unix sockets and `poll`, `setsockopt`/`getsockopt`/`recvmsg` with `SO_PASSCRED`, `SO_PEERCRED`, `SCM_CREDENTIALS` and `struct ucred` (Stage 6 #7/#8), `opendir`/`readdir`/`closedir`; user/group/shadow database (`getpwnam` `getpwuid` `getgrnam` `getgrgid` `getspnam`, bounded `/etc/passwd` `/etc/group` `/etc/shadow` parsers, headers `pwd.h` `grp.h` `shadow.h`, Stage 6 #2a, parser limits D-047); shared `key = value` configuration parser (`slopconfig.h`, bounded file/line, `file:line` diagnostics, Stage 6 #6, D-049); file wrappers (`open` `read` `close` `lseek` `unlink` `stat` `fstat` `lstat`); stdio streams and the printf family (integers, strings, pointers, exact floating point; D-015) with flush after `main`; environment (`getenv` `setenv` `unsetenv`), `exit`/`atexit`/`abort`, exact maths basics and integer arithmetic, transcendental maths in `float`/`double`/`long double` with error below 1 ulp (`exp exp2 expm1 log log2 log10 log1p pow sin cos tan asin acos atan atan2 sinh cosh tanh hypot cbrt` and the exact helpers `frexp ldexp scalbn modf`; D-018), `<time.h>` with time zones (POSIX TZ strings and TZif files; D-016); `memcpy`/`memmove`/`memset`/`memcmp`/`bcmp`/`memchr`; string functions (`strlen` `strcpy` `strncpy` `strcmp` `strncmp` `strcat` `strchr` `strrchr` `strstr` `strtok` `strtok_r` `strdup` `strerror`); `<ctype.h>` (C locale, D-014); `malloc`/`calloc`/`realloc`/`free` (`malloc.c`: brk, boundary tags and segregated free lists, a constant bound on every call, immediate coalescing, realloc headroom, boundary-tag and free-list checks that end the process on corruption or `realloc` of freed memory; D-121) with an opt-in debug mode (canaries from the requested size, poison, double-free/realloc-freed detection); `errno` with the values these functions report; `stddef`/`stdarg`/`errno`/`stdlib`/`string`/`ctype`/`stdio`/`fcntl`/`unistd`/`math`/`time`/`signal`/`poll`/`dirent`/`sys/types`/`sys/stat`/`sys/reboot`/`sys/wait`/`sys/signalfd`/`sys/socket`/`sys/un`/`sys/mount`/`sys/utsname`/`sys/statfs`/`sys/klog`/`sys/ioctl` headers; for SPAM's build sandbox (D-112) `unshare`, `slop_clone` (fork into new namespaces), `pivot_root`, `chroot`, `sethostname`, `prctl`, `capget`/`capset`, `getrlimit`/`setrlimit`, `close_range`, `O_PATH`, `EUSERS` (`sched.h`, `sys/prctl.h`, `sys/capability.h`, `sys/resource.h`)
- **Missing:** other C17 maths functions (`erf`, `tgamma`, `asinh`, `fma`, …) and `float`/`long double` variants of the D-016 basics (outside the agreed scope, D-018); `mount`/`umount2` are exercised by slopinit and slopbox in QEMU
- **Builds:** ok 2026-12-05
- **Tests:** `libc-test` checks startup/envp/auxv, syscalls, memory functions, string functions, ctype (every value from EOF to 255 against reference lists), file wrappers, user/group/shadow parsers (valid, missing, malformed, over-long, embedded NUL, members and shadow fields; all four host builds and the default/UBSan builds in QEMU), identity syscalls (every set*id family, getresuid/getresgid, forked setuid/setgroups/initgroups, fail-closed initgroups on a missing/untrusted group file, group-list bounds, PTY isatty/TIOCGWINSZ/TIOCSWINSZ/TIOCSCTTY and non-terminal ioctl errors), `ftruncate`, `getsockopt(SO_PEERCRED)`, the shared parser's syntax/limit/diagnostic/callback tests and a 10,000-input configuration fuzz corpus in the debug, UBSan and default builds, a 10,000-file identity-database fuzz corpus in the same three builds, printf formatting (10,561 generated floating-point cases), stdio streams, environment, maths (5,282 generated cases for the D-016 basics; 16,962 for the D-018 functions in all three types), time (gmtime, strftime including the #143 LONG_MIN `%z` regression, localtime and mktime against 24 zones, hostile and fuzzed TZif files) and the heap (split adjacency, odd-size alignment, forced realloc move and shrink, zeroing, ENOMEM including PTRDIFF_MAX and a low RLIMIT_AS, coalescing) on the host and in QEMU; `libc-test-debug` runs the same suite against the debug allocator; `libc-test-ubsan` and `libc-test-ubsan-debug` run it with sloplibc and the tests built with UBSan traps (D-017; default allocator on the host and in QEMU, debug allocator on the host), with no trap hit; `ubsan-trap` proves eight kinds of undefined behaviour trap with SIGILL, plus an overflow inside sloplibc's `abs` (nine probes); `malloc-debug` proves canary overflow (including alignment slack), double free, write-after-free and realloc-after-free detection; `make analyze` covers all C sources and both allocator builds
- **Known problems:** default build has no canaries (debug mode is opt-in); native pthread lifecycle and TLS (D-154–D-164); raw environ access and direct zone globals still need caller synchronization; blocking read EINTR tested; not all retry paths covered; the error tests' deliberate fd misuse is exempt from three `-fanalyzer` fd checks (`DELIBERATE_FD_MISUSE_BEGIN/END` in `libc-test-file.c`), and the allocator's heap-overflow probes (`malloc-test-probe.c`) from `-Wanalyzer-out-of-bounds` and `-Wanalyzer-malloc-leak`; the D-018 maths functions take about 0.6–1.4 µs per call

### The package `sloplibc`

- **State:** SYSTEM-TESTED; 0.1.0 is published in `dev` since 2026-12-28, 0.1.1 is not published yet
- **Implemented:** the headers, `lib/start.o` and `lib/libsloplibc.a`, compiled by `slopcc` with the
  recipe ([sloplibc-001](DECISIONS.md))
- **Tests:** 2026-12-29, 0.1.1 locally on x86_64 with KVM, `sdk-4` and `slopcc` 0.1.3: `make check` with
  `package-test`, `make run-tests` and `make release` PASS. In QEMU `spam build` made the recipe with
  `slopcc-bootstrap` 0.1.1 from `dev`: all 54 files are those of `make release`, and a program linked with
  them runs and prints the new error texts. Only `errno.h` and `libsloplibc.a` differ from the published 0.1.0.

### sloplibc Rust interface (`sloplibc/rust/`)

- **State:** SYSTEM-TESTED
- **Implemented:** crate `sloplibc` (D-065): hand-written C declarations (`ffi`), global allocator over `malloc`/`realloc`/`free` with over-aligned blocks, panic handler (one line, SIGABRT), aborting `rust_eh_personality`/`_Unwind_Resume`, `write_all`, `outln!`/`errln!` returning `Result<(), Errno>`, byte-string `args`, `entry!`
- **Missing:** further socket/build declarations as later items need them; #4 added extraction/crypto, #5 stat/dirent, directory, process and identity FFI
- **Builds:** ok 2026-12-05 (`rust-test` and the Rust probe pass the ELF audit with `--rust-sysroot`, 7/7 checks)
- **Tests:** `rust-test-run` (8 cases: checks, raw-byte arguments, panic/overflow/out-of-memory abort lines at exact source positions, closed stdout exit 1, usage, no host paths), `run-test-rust` as PID 1 in QEMU, Clippy with `undocumented_unsafe_blocks`, `repro-check`
- **Known problems:** allocation failure in infallible APIs is a panic (abort), by design (D-065)

## Known issues

- **Allocator residual (D-121):** an overflow that rewrites consistent headers and
  boundary records (216 bytes in the probe), or a write after free by an attacker who
  knows heap addresses and controls two blocks, can still obtain an overlapping block
  inside the arena; never outside it.
- The D-018 maths functions favour accuracy and simplicity over speed: about 0.6 µs
  (`exp`, `log`, `atan`), 0.9 µs (`sin`) and 1.3 µs (`pow`) per `double` call on the
  build host (measured 2026-12-03 with a scratch loop, not a maintained benchmark), where
  a tuned libm takes tens of nanoseconds. Faster paths can come later, with the same
  generated table as the guard.
- The maths table checks results to within 1 ulp; internal errors below that cannot be
  seen by it (dropping π/2's or the atan table's low parts passes; recorded in the
  per-function rows).
- Time zones and `strftime` follow RFC 8536 and C17 where glibc differs (all-year DST,
  footers without transitions, type 0 first, POSIX rules before 1970, rule periods
  across 1 January and order-swapping rules, `%C` below year 1000, `mktime` on
  repeated/skipped hours without a hint); see D-016.
- printf follows C17, not glibc, for `%#g` after a rounding carry (`1.00000e+06`, where
  glibc prints `1.e+06`); see D-015.
- The system's `/etc/resolv.conf` and `/etc/hosts` may have any owner (D-084), and
  only the file at the end of root's symlinks is checked, not the directories on the
  way: if root points either into a directory ordinary users can write (such as
  `/tmp`), any user can supply the file once its target is gone. Documented in
  `slopresolv.h` (D-086); a full-path check (an `openat` walk) is the recorded option
  if a deployment needs it.

## Next tasks

1. The release of 0.1.1: `errno.h` has five more names, and `strerror` the texts of `EXDEV` and five others.
   After it a change of `sloplibc/`, of `recipe/` or of the `slopcc` in `slopcc.release` that gives other files
   needs a higher `RELEASE_VERSION`. Before the tag, do the
   [step before a release](TESTING.md#before-a-release); it was last done on 2026-12-29, for 0.1.1.
2. A version after 0.1.1 with the headers and functions of [sloplibc-002](DECISIONS.md) to
   sloplibc-007, which are on this branch and in no release yet.
3. `slopcc` 0.2.0 without its own copy of these files, when all recipes use this package
   ([step 4 of D-261](https://github.com/Slopinux/slopinux/blob/main/docs/DECISIONS.md)).

## Functions

Stage 8 #5 also adds C `fdopendir` (adopt fd on success, retain caller ownership
on error), with success/EOF/close/bad-fd/non-directory cases in libc-test-fs, all
four host builds and both QEMU builds. Rust stat/dirent ABI offsets are checked at
compile time; variable getdents records are bounded in Rust before reading names.

Directory-relative filesystem calls added for Stage 8 #4 (D-096): `openat`,
`mkdirat`, `fstatat`, `unlinkat`, `renameat`, `symlinkat`, `readlinkat`. The
`libc-test-fs` cases cover relative descriptors, AT_FDCWD, no-follow links, rename,
removal and invalid descriptors in all four host builds and both QEMU builds.

One line per function: `implemented` / `partial (what is missing)` / `unsupported`.
Target list in `../ROADMAP.md` Stage 2.

| Function / interface | State | Evidence |
|---|---|---|
| `_start` (argc/argv/envp/auxv) | implemented | `libc-test` on the host (argc vs argv count, sentinel argv, auxv placement) and as `/init` via `make run-test-libc` |
| raw syscall entry (`slop_syscall6`) | implemented | `libc-test`, host and QEMU |
| `slop_syscall_failed` (-4095..-1) | implemented | `libc-test` boundary checks |
| `write` | implemented | slophello banner tests, `libc-test` EBADF path |
| `getpid` (`pid_t`) | implemented | slophello PID 1 power-off path, `libc-test` |
| `_exit` | implemented | host exit-code tests |
| `slop_reboot` | implemented | `make run-test`, `make run-test-libc`, the five slopinit QEMU suites and `run-test-slopsh` power off/reboot |
| `fork` `execve` `waitpid` `wait4` `dup2` `pipe` `pipe2` `setsid` `setpgid` `getpgrp` | implemented | `libc-test-process.c` (getpgrp of PID 1 and of a new group leader, exit status, WNOHANG, SIGTERM, ECHILD, exec ENOENT, setsid, dup2 and pipe) on the host and in QEMU; slopinit execs every service in QEMU |
| `sigemptyset` `sigfillset` `sigaddset` `sigdelset` `sigismember` `sigprocmask` `signalfd` `kill` | implemented | `libc-test-signal.c` (set membership, invalid signals, blocked SIGUSR1 through signalfd, poll, non-blocking read, EINVAL/ESRCH) on the host and in QEMU; SIGTERM/SIGINT tested by the slopinit QEMU suites |
| `tcgetattr` `tcsetattr` `tcflow` `tcgetpgrp` `tcsetpgrp` (`termios.h`, kernel `struct termios`) | implemented (D-030, D-195) | `libc-test-process.c`: ENOTTY on a pipe and EBADF on the host and in QEMU; `tcflow` ENOTTY on a pipe, EBADF on fd -1 and EINVAL for an unknown action; on a host pseudo-terminal as the controlling terminal of a new session (host-only: the QEMU test image has no devpts): attributes read, changed with TCSANOW, restored with TCSADRAIN/TCSAFLUSH, `TCOOFF`/`TCOON`, EINVAL for a bad action, foreground group handed to another group and taken back with SIGTTOU blocked, EPERM for a group in another session; layout checked by `_Static_assert`; `login-termios-test.py` checks `TCOON` restarting stopped serial output in QEMU |
| `sigaction` `sigaltstack` `raise` | native subset (D-165) | `libc-test-signal.c`, `libc-test-thread.c`: dispositions, masks, EINTR/restart, handler return, fault address, alternate stack and worker bounds |
| Unix I/O, paths, lookup (D-166) | integration-tested | `libc-test-file.c`, `libc-test-process.c`, `libc-test-inet.c`, `tests/rust/abi.rs`: partial transfers, 64-bit offsets, PATH exec, realpath, address lists and ABI |
| `chdir` `getcwd` `mkdir` `rmdir` `mknod` `chmod` `chown` `rename` `link` `symlink` `readlink` `utimensat` `umask` `sync` `access` | implemented | `libc-test-fs.c` (access modes for root and non-root, ENOENT/ENOTDIR/EINVAL, directory lifecycle, getcwd/ERANGE, rename, hard link, chown, utimensat, umask, symlink follow/no-follow, readlink truncation, QEMU-only mknod, mknod rejecting a device number wider than 32 bits with EINVAL, opendir/readdir) on the host and in QEMU |
| `getuid` `getgid` `uname` (`struct utsname`) | implemented | `libc-test-fs.c` (id values, Linux sysname, terminated fields) on the host and in QEMU; used by slopbox |
| `sendto` `recvfrom` `sendmsg` `recvmsg` `setsockopt` `getsockopt` `getsockname` `getpeername`; `AF_INET`/`AF_INET6`/`AF_NETLINK` address structs (`netinet/in.h`, `sys/uio.h`) | implemented (Stage 9 #1) | `libc-test-inet.c`: UDP over IPv4 and IPv6 loopback with sender addresses, `sendmsg`/`recvmsg` with scatter/gather and truncation, TCP connect/accept with `getsockname`/`getpeername`, socket options read back, error paths (EBADF, ENOTSOCK, EINVAL, EAFNOSUPPORT, ECONNREFUSED, ENOTCONN, ENOPROTOOPT), on the host and in QEMU; slopnet uses them over netlink, UDP, TCP and ICMP in the QEMU network suites |
| `htonl` `htons` `ntohl` `ntohs` `inet_pton` `inet_ntop` | implemented (Stage 9 #1) | `libc-test-inet.c`: byte order; every RFC 4291 §2.2 text form (full, `::` compression, embedded IPv4), dotted quads, and malformed inputs (leading zeros, out-of-range parts, extra colons, two `::`, trailing garbage); `inet_ntop` RFC 5952 output and ENOSPC for short buffers; host and QEMU |
| `if_nametoindex` `if_indextoname` (`net/if.h`, `ioctl`) | implemented (Stage 9 #1) | `libc-test-inet.c`: `lo` round trip, unknown name and index (ENXIO/ENODEV), over-long name; host and QEMU |
| `getrandom` (`sys/random.h`) | implemented (Stage 9 #4); the only getrandom wrapper: slopcrypto's `slop_getrandom` loops over it (D-074) | `libc-test-inet.c`: full-length reads, two reads differ, zero length, non-blocking read, EFAULT and EINVAL (bad flags); mutation-checked; host and QEMU; `slopcrypto-test` checks the fill loop (4,096 bytes, NULL) |
| `slop_resolve` `slop_resolve_text` `slop_resolv_conf_read` `slop_tcp_connect` `slop_tcp_connect_addrs` (`slopresolv.h`); `slop_cur_*` (`slopcursor.h`) | implemented (review of PR #67, D-074): re-entrant, caller buffers, overall time limit, eight distinct statuses with fixed texts; hosts/resolv.conf refused unless regular, ≤ 64 KiB and not group/world-writable; a file the caller names must also be owned by root or the caller, the system's `/etc/hosts` and `/etc/resolv.conf` may have any owner (D-084), which trusts wherever root's symlinks lead (documented limit, D-086); TCP over every address with an equal share of the time; blocking close-on-exec socket returned | `resolv-test unit` (DNS names, queries and replies, argument checks, status texts) and `fuzz` (12,000 replies) with UBSan traps; `resolv-host-test` (scripted DNS server and loopback TCP servers, as an ordinary user); `slopnet` uses them in its host and QEMU suites, where the `usercheck` unit repeats lookup and TCP as uid 1000 |
| `slop_write_all` (`slopio.h`, D-266) | implemented | `libc-test-slopio.c`: short writes and EINTR made by real signals on a full pipe, `EPIPE` after a partial write, EBADF; with a scripted `write()` also a result of 0 (`EIO`), ENOSPC and EAGAIN after a partial write; host and QEMU |
| `finit_module` (`sys/module.h`) | implemented (Stage 9, D-071) | `libc-test-fs.c`: `finit_module` EPERM unprivileged, EBADF, EINVAL for an unknown flag, ENOEXEC for a non-module as root; `slopbox insmod` loads the virtio network modules in the QEMU network suites |
| `strrchr` `strerror` | implemented | `libc-test-string.c` (last separator, NUL, absent; known and unknown errno text) on the host and in QEMU |
| `mount` `umount2` | implemented | slopinit mounts and unmounts `/proc` `/sys` `/dev` `/run` `/tmp` in every slopinit QEMU suite; no host test |
| `socket` `socketpair` `bind` `listen` `accept` `accept4` `connect` `shutdown` `send` `recv` `poll` | implemented | `libc-test-socket.c` (pair I/O, poll, shutdown/EOF, named socket, EADDRINUSE, missing path) on the host and in QEMU; slopinit's control and journal sockets in QEMU |
| `setsockopt` `recvmsg` (`msghdr`, `cmsghdr`, `ucred`, `CMSG_*`) | implemented | `libc-test-socket.c`: `SO_PASSCRED` on a datagram pair, `SCM_CREDENTIALS` pid/uid/gid, EBADF on both wrappers; used by `/dev/log` in QEMU |
| `fsync` `fdatasync` `ftruncate` | implemented | `libc-test-file.c`: shrink, grow with a zero-filled hole, EINVAL and EBADF; `fsync`/`fdatasync` are used by the journal and identity writers |
| `opendir` `readdir` `closedir` | implemented | `libc-test-fs.c` (listing, `.`/`..`, child type, ENOENT) on the host and in QEMU; used by slopinit to scan units |
| `memchr` `strtok_r` `strdup` | implemented | `libc-test-string.c` (count limits, NUL, independent state, independent copy) on the host and in QEMU |
| `environ` / auxv handoff | implemented | `libc-test` (controlled env on the host, kernel env as PID 1, AT_NULL/AT_PAGESZ) |
| `memcpy` `memmove` `memset` `memcmp` | implemented | `libc-test` (overlap both ways, zero count, memcmp count limit and embedded NUL), host and QEMU |
| `malloc` `calloc` `realloc` `free` | implemented (D-121: segregated free lists, boundary tags) | `libc-test` (split adjacency, odd-size alignment, forced move, shrink, zeroing, realloc preservation, coalescing, calloc overflow including a wrapping product, near-SIZE_MAX/PTRDIFF_MAX ENOMEM, limited-brk ENOMEM), host and QEMU; the low-RLIMIT_AS case is host-only; `malloc-test-run` (D-121): no single call examines more than 64 headers (checked after every call; measured at most 20 in eleven workloads including four adversarial ones, 9 in the Rust test, 31 in the differential traces; D-013 needed up to 65,000 per call on average, the first round up to 16,006 in one call), heaps within 5/4, 3/2 or 2 times D-013's on the same traces, Rust metadata entries up to 131,072, 21 misuse and corruption probes with fixed outcomes plus 25 characterisation probes in the default and UBSan builds, a fitting free last block hidden behind eight smaller free blocks of its class reused without heap growth (break unrestricted and pinned, all four builds), differential traces of about 1.58 million calls against a model in all four builds with and without a heap limit; `malloc-debug-run` adds writes to the first and last byte of a freed payload |
| UBSan trap build (`libsloplibc-ubsan.a`, `libsloplibc-ubsan-debug.a`, D-017) | implemented | `libc-test-ubsan` passes every `libc-test` script mode on the host and `make run-test-libc-ubsan` in QEMU (761 trap sites, none hit); `libc-test-ubsan-debug` and `malloc-debug-ubsan` run the suite and the allocator corruption probes against the UBSan debug allocator (host); `ubsan-trap`: signed overflow, shift, integer division by zero, out-of-bounds index, misaligned load, null read, float-to-int overflow, `__builtin_unreachable` and an overflow inside sloplibc's `abs` each end with status 132; both libraries contain traps, every UBSan binary links a UBSan library, no sanitizer runtime symbols (mutation-checked) |
| allocator debug mode (`-DSLOP_MALLOC_DEBUG=1`) | implemented | `malloc-debug`: guard-canary overwrite (including alignment slack), double free, write-after-free and realloc-after-free each abort with status 134 and a diagnostic; normal allocation passes; `libc-test-debug` runs the full suite against this allocator |
| `strlen` `strcpy` `strncpy` `strcat` | implemented | `libc-test-string.c` (empty and 1000-byte strings, embedded NUL, guard bytes after each destination, `strncpy` NUL padding, no terminator at count, truncation, count 0, no read past the source NUL), host and QEMU |
| `strcmp` `strncmp` | implemented | `libc-test-string.c` (equal, ordering both ways, prefixes, unsigned-char comparison of high bytes, bytes after NUL ignored, `strncmp` count 0 and count limit), host and QEMU |
| `strchr` `strstr` | implemented | `libc-test-string.c` (first/middle/last match, absent, `strchr` finds the NUL, int-to-char conversion, high bytes; `strstr` empty needle and haystack, needle past the end, retry after a partial match), host and QEMU |
| `strtok` | implemented (one stream per thread, D-159) | `libc-test-string.c` (initial NULL state, empty fields, leading/trailing and multi-byte delimiter sets, only delimiters, empty string, no delimiter, empty set, set changed between calls, NULL after the end), `libc-test-time.c` (worker isolation), host and QEMU |
| string functions and `errno` | implemented (none can fail) | `libc-test-string.c` checks that `errno` is unchanged |
| `<ctype.h>`: `isalnum` `isalpha` `isblank` `iscntrl` `isdigit` `isgraph` `islower` `isprint` `ispunct` `isspace` `isupper` `isxdigit` `tolower` `toupper` | implemented (C locale only, D-014) | `libc-test-ctype.c`: every function for every value from EOF to 255 against reference lists from C17 7.4, seven out-of-range values unclassified/unmapped, `errno` unchanged; host and QEMU |
| `brk(2)` syscall use in the allocator | implemented | heap tests on the host and in QEMU |
| `open` `read` `close` `lseek` `unlink` | implemented | `libc-test-file.c`: create/O_EXCL/O_TRUNC/O_APPEND, holes, seeks from each origin, read back, EOF; errors ENOENT, ENOTDIR, EISDIR, EEXIST, ENAMETOOLONG, EFAULT, EBADF (bad fd, wrong direction, double close), EINVAL (whence, negative offset), host and QEMU |
| `fcntl` | implemented for `F_GETFD`, `F_SETFD`, `F_GETFL`, `F_SETFL`, `F_DUPFD`, `F_DUPFD_CLOEXEC` | `libc-test-file.c` covers descriptor and status flags, duplication with and without `FD_CLOEXEC`, and unknown commands |
| `stat` `fstat` `lstat` (`struct stat`) | implemented | `libc-test-file.c`: size, type, mode, nlink, inode agreement between the three; ENOENT, ENOTDIR, ENAMETOOLONG, EFAULT, EBADF; lstat/stat of a symlink host-only; layout checked by `_Static_assert` in `stat.c` |
| `fopen` `fclose` `fflush` | implemented | `libc-test-stdio.c`: all modes incl. `+`/`b`/`x`, invalid modes EINVAL, ENOENT, EISDIR, EEXIST, ENOMEM (limited run), `fflush(NULL)` after an `fclose`, ENOSPC from `/dev/full` and O_CLOEXEC (host) |
| `fread` `fwrite` | implemented | `libc-test-stdio.c`: buffered and direct (larger than the buffer) paths in order, partial items, zero sizes, size overflow EINVAL, wrong direction EBADF |
| `fgetc` `getc` `getchar` `fputc` `putc` `putchar` `fputs` `puts` `feof` `ferror` `clearerr` | implemented | `libc-test-stdio.c` (0xff vs EOF, sticky EOF, indicators) and the host script (stdin to EOF, stdout byte-for-byte) |
| standard streams and exit flush | implemented | host script: stdout line buffered, stdin read flushes the prompt, stdout flushed after `main`, stderr unbuffered |
| `printf` `fprintf` `sprintf` `snprintf` `vprintf` `vfprintf` `vsprintf` `vsnprintf` | implemented (`%n`, wide characters and `L` deliberately rejected with EINVAL, D-015) | `libc-test-printf.c`: >100 integer/string cases (all lengths, flags, width/precision incl. `*`, INT_MIN/LLONG_MIN, `#` rules, truncation, size 0, `%.Ns` against a guard page), EINVAL for unsupported/malformed formats with nothing written, EOVERFLOW for widths/precisions/results above INT_MAX; `libc-test-float.c`: 10,561 generated `f F e E g G a A` cases (edge values, ties, subnormals, DBL_MAX, precisions to 1100, every flag/width/precision) plus `*`, `l`, streams and EOVERFLOW before writing; streams via `libc-test-stdio.c` |
| `errno` (storage and the values the functions above report) | partial, accepted by the owner (D-062): defines the codes sloplibc functions report (37 on 2026-12-05); more are added with the first function that reports them | `libc-test` |
| `getenv` `setenv` `unsetenv` | synchronized (D-160) | `libc-test-env.c`: retained lookup across worker writes and exit, fork in QEMU, whole-name matching, overwrite flag, empty and `=` values, growth to 200 variables, 1000 replacements under the debug allocator, an assigned `environ` with duplicates, EINVAL cases, ENOMEM (limited run), host and QEMU |
| `exit` `atexit` (32 handlers) | synchronized (D-163) | host modes: reverse order, registration during exit, parallel registration, TLS before handlers, 33rd registration rejected, stdio flush, return from `main` |
| pthread lifecycle and TLS destructors | integration-tested (D-163/164) | `libc-test-pthread.c`, `libc-test-thread.c`, `libc-test-keys.c`, `tests/rust/abi.rs`: host and KVM, including explicit exit, join race, detached reclamation and Rust `Drop` |
| `abort` | implemented | host modes: status 134 with SIGABRT normal, blocked and inherited-ignored; stdio not flushed |
| `abs` `labs` `llabs` `div` `ldiv` `lldiv` | implemented | `libc-test-math.c` (signs of quotient and remainder, LONG_MAX range), host and QEMU |
| `fabs` `copysign` `floor` `ceil` `trunc` `round` `fmod` `sqrt` `fmin` `fmax` | implemented (errno never set, D-016; the `float` variants are below) | `libc-test-math.c`: 5,282 generated cases bit for bit (signed zeros, ties, 2^52 boundaries, subnormals, inf, quiet and signaling NaN); 3 million scratch differential cases against glibc |
| `isnan` `isinf` `isfinite` `isnormal` `signbit` `fpclassify`, `NAN` `INFINITY` `HUGE_VAL` | implemented (compiler builtins, inline) | `libc-test-math.c` |
| `frexp` `ldexp` `scalbn` `modf` and their `f`/`l` variants | implemented (exact; D-018) | `libc-test-mtrans.c`: 2,634 generated cases over all three types (signed zeros, inf, NaN, subnormals, the largest finite values, rounding into the subnormal range including ties and the double-rounding cases, overflow, `int` shift limits), bit for bit; mutation-checked (a narrowed clamp and a double-rounding pre-scale are both caught) |
| extended-pair arithmetic (internal, `xpair.h`) and the x87 control word | implemented (D-018) | `libc-test-mtrans.c`: TwoSum both orders, exact Dekker product, pair division, x87 precision 64-bit and round-to-nearest checked |
| `exp` `exp2` `expm1` and their `f`/`l` variants | implemented (error below 1 ulp; D-018) | `libc-test-mtrans.c`: 1,758 generated cases (all three types: Annex F special values, overflow and underflow thresholds ±3 ulp, tiny arguments, reduction boundaries, exact `exp2` of integers, `expm1` cancellation and its -1 limit), each result one of the two neighbours of the decimal oracle's value; oracle cross-checked against glibc; mutation-checked (too few series terms, a table without its low parts) |
| `log` `log2` `log10` `log1p` and their `f`/`l` variants | implemented (error below 1 ulp; D-018) | `libc-test-mtrans.c`: 3,426 generated cases (all three types: Annex F special values, the whole positive range including subnormals and the top binade, 1 ± k ulps, two points in every reduction-table interval, exact `log2` of powers of two and `log10` of representable powers of ten, `log1p` near -1 and for tiny arguments); oracle cross-checked against glibc; mutation-checked (3 series terms, a table without its low parts) |
| `pow` `powf` `powl` | implemented (error below 1 ulp; D-018) | `libc-test-mtrans.c`: 1,438 generated cases (all three types: the full Annex F F.10.4.4 grid of zeros, infinities, NaN, ±1 and odd/even/non-integer exponents; x = -1 with the largest finite y and, for `long double`, y = ±2^16001; random pairs aimed at results across the whole range; x near 1 with huge y; integer y with negative x; exact results for integer exponents and exact roots; powers of two at the overflow and subnormal edges); oracle cross-checked against glibc; mutation-checked (z from log's high part only, a wrong odd/even test) |
| `sin` `cos` `tan` and their `f`/`l` variants | implemented (error below 1 ulp for every argument, Payne–Hanek reduction; D-018) | `libc-test-mtrans.c`: 2,699 generated cases (all three types: Annex F special values, every magnitude up to the largest finite value, tiny arguments, near multiples of π/2 with small and huge quotients, continued-fraction convergents of π/2, and per-exponent worst-case reductions built from the continued fraction of 2^E·2/π); oracle π independent (Gauss–Legendre vs Machin for the runtime) and cross-checked against glibc; mutation-checked (a 2- or 3-limb window of 2/π, a wrong quadrant sign). Not detectable by a within-1-ulp table: dropping π/2's low part (about 0.3 ulp) |
| `asin` `acos` `atan` `atan2` and their `f`/`l` variants | implemented (error below 1 ulp; D-018) | `libc-test-mtrans.c`: 2,433 generated cases (all three types: Annex F special values including every `atan2` zero/infinity combination, ±1 and ±1 ∓ k ulps, two points in every atan-table interval, tiny arguments, all magnitudes up to the largest finite value, subnormal and extreme-ratio `atan2` pairs, equal magnitudes); atan oracle by Newton's method (independent of the runtime's angle-halving table), cross-checked against glibc; mutation-checked (naive 1 − x², a missing π − a for negative x). Not detectable by a within-1-ulp table: dropping the atan table's low parts (under half an ulp in the same binade) |
| `sinh` `cosh` `tanh` and their `f`/`l` variants | implemented (error below 1 ulp; D-018) | `libc-test-mtrans.c`: 1,449 generated cases (all three types: Annex F special values, the overflow threshold ±3 ulps, tiny and small arguments, the 0.005/25/40 switch points, `tanh` saturation); mutation-checked (a cancelling `sinh` near 0, `tanh` saturating at 15) |
| `cbrt` `cbrtf` `cbrtl` | implemented (error below 1 ulp; exact cubes exact; D-018) | `libc-test-mtrans.c`: 465 generated cases (all magnitudes, subnormals, exact cubes across the exponent range, negative arguments) |
| `hypot` `hypotf` `hypotl` | implemented (error below 1 ulp; D-018) | `libc-test-mtrans.c`: 660 generated cases (the Annex F infinity-beats-NaN rule, signed zeros, Pythagorean triples scaled across the range, exponent gaps up to ±80, both operands subnormal, the largest finite values); mutation-checked (no scaling: overflowing squares) |
| maths constant tables (`math-consts.c`) | implemented (generated, D-018) | `make math-consts-check` regenerates them from their definitions and compares |
| `time` `clock` `clock_gettime` `nanosleep` `sleep` `difftime` | implemented (`sleep`'s EINTR path untested) | `libc-test-time.c`: realtime after 2020, monotonic advance across a 20 ms sleep, CPU clock advance, EINVAL and EFAULT cases, difftime beyond LONG_MAX |
| `gmtime` `gmtime_r` `timegm` | implemented | `libc-test-time.c`: 324 generated cases including both tm_year limits (EOVERFLOW beyond), timegm round trips |
| `localtime` `localtime_r` `tzset` `tzname` `timezone` `daylight` | implemented (D-016) | `libc-test-time.c`: 24 zones (POSIX strings, TZif v1–v3 files), 1,168 generated cases, RFC 8536 cases, rule periods (overlapping ends, southern and cross-year periods, order-swapping rules), invalid TZ, TZ changes, `/etc/localtime` (host), `..` refusal, 19 corrupted files, limit files, 4,200 fuzzed files |
| `mktime` | implemented (D-016) | `libc-test-time.c`: 1,456 generated cases (every tm_isdst hint, around transitions, normalisation) and hand-tested repeated/skipped hours |
| `strftime` | implemented (C locale) | `libc-test-time.c`: 261 generated cases over all conversions and modifiers, ISO weeks around new year, short buffers, out-of-range fields |
| `limits.h` `float.h` `stdbool.h` `stdalign.h` `stdnoreturn.h` `iso646.h`; `wchar_t` and `max_align_t` in `stddef.h` | implemented (sloplibc-002); C17 asks for the six headers also of a freestanding compiler | `header-test`: every value against GCC's, with GCC, Clang and `slopcc` |
| `strtol` `strtoul` `strtoll` `strtoull` `strtoimax` `strtoumax` `atoi` `atol` `atoll`; `imaxabs` `imaxdiv` | implemented (sloplibc-003) | `libc-test-number.c`: the limits of each type, every kind of prefix and base, where the number ends, ERANGE and EINVAL; `compare-host` |
| `strtod` `strtof` `atof` | implemented: rounded correctly for any number of digits, hexadecimal, `inf` and `nan` (sloplibc-003) | `libc-test-number.c`: 1,626 generated numbers with the exact result as `double` and `float` and the expected `errno` (halves between two numbers with up to 767 digits, the smallest and the largest numbers), 45 texts for where the number ends, a million digits; `compare-host`: 1.5 million texts give the bits, the end and the `errno` of glibc 2.44; mutation-checked |
| `inttypes.h`; the least and fast types of `stdint.h` | implemented | `libc-test-number.c`, `header-test` |
| `fgets` `getline` `getdelim` `ungetc` | implemented (sloplibc-004) | `libc-test-input.c`: size limits, NUL bytes, last lines without a newline, read errors, lines that just fill the memory, `ungetc` of several bytes, at the start and the end of a file, unbuffered, and after `scanf` looked at a new block; `compare-host` |
| `fseek` `fseeko` `ftell` `ftello` `rewind` `fgetpos` `fsetpos` | implemented (sloplibc-004) | `libc-test-input.c`: every origin, changes between reading and writing, appending streams, pipes (`ESPIPE`), `EINVAL` and `EOVERFLOW`; `compare-host`: 40,000 files with 30 random operations each behave as with glibc 2.44 |
| `setvbuf` `setbuf` `fdopen` `remove` `perror` | implemented (sloplibc-004) | `libc-test-input.c` |
| `scanf` `fscanf` `sscanf` `vscanf` `vfscanf` `vsscanf` | implemented without `L`, wide characters and `m`, which fail with EINVAL (sloplibc-004) | `libc-test-input.c`: every conversion and length, what ends a scan, 23 refused formats that read nothing, read errors; `compare-host`: 1 million random texts and formats, every difference explained; mutation-checked |
| `qsort` `bsearch` | implemented (heapsort, sloplibc-005) | `libc-test-sort.c`: nine patterns with every length to 129 and with 20,000 elements, counted comparisons, McIlroy's adversary for quicksort, elements of 1 to 101 bytes, a comparison function without an order; mutation-checked |
| `rand` `srand` | implemented, not for secrets (sloplibc-005) | `libc-test-sort.c`: numbers calculated in Python, repeatable, evenly spread |
| `strncat` `strspn` `strcspn` `strpbrk` `strnlen` `strndup`; `strcasecmp` `strncasecmp` `ffs` `bzero` (`strings.h`) | implemented (ASCII, D-014) | `libc-test-string.c`; `compare-host`: 1 million random calls as with glibc 2.44 |
| `asctime` `asctime_r` `ctime` `ctime_r` | implemented; `EOVERFLOW` for a year that needs more than four characters, one array per thread | `libc-test-time.c`; `compare-host`: 1 million random times as with glibc 2.44 |
| `clock_settime`; `gettimeofday` `utimes` (`sys/time.h`) | implemented | `libc-test-time.c`: EINVAL for a wrong clock or wrong nanoseconds, EPERM for an ordinary user, and in QEMU root sets the clock and sets it back; on the host root is never asked to |
| `setjmp` `longjmp` `sigsetjmp` `siglongjmp` | implemented in assembly (sloplibc-006) | `libc-test-jump.c`: the value, variables in registers and on the stack, leaving a signal handler 100 times, the mask in both directions, threads; compiled by GCC and by `slopcc` at `-O0` and `-O1`; every restored register mutation-checked |
| `signal` `alarm` `pause` `getitimer` `setitimer` `usleep` `wait` `dup` `execv` `getppid` | implemented | `libc-test-system.c`, host and QEMU |
| `system` | implemented with `/bin/slopsh` (sloplibc-006) | `libc-test-system.c`: with the test program as the shell: status, a missing shell, signals of the caller and of the command, several threads; tried once by hand in QEMU with the real `slopsh` (2026-12-30) |
| `assert.h` `locale.h` (only "C") `getopt` `getopt_long` | implemented (sloplibc-007) | `libc-test-rest.c`; `compare-host`: 500,000 random command lines give the results and the order of the words of glibc 2.44 |
| `wchar.h`: `wcslen` `wcscpy` `wcsncpy` `wcscat` `wcscmp` `wcsncmp` `wcschr` `wcsrchr` `wcsstr` `wmemcpy` `wmemmove` `wmemset` `wmemcmp` `wmemchr` | implemented; no conversion from or to bytes | `libc-test-rest.c` |
| `fabsf` `copysignf` `floorf` `ceilf` `truncf` `roundf` `fmodf` `sqrtf` `fminf` `fmaxf`; `M_PI` and the other constants | implemented | `libc-test-rest.c`; `compare-host`: 500,000 random pairs give the bits of glibc 2.44 |
| `pthread_mutex_*` `pthread_mutexattr_*` (normal, recursive, error-checking) | implemented (sloplibc-007) | `libc-test-rest.c`: four threads and one counter, every type, a foreign thread, `EBUSY` `EPERM` `EDEADLK`; host and QEMU |

## What does not exist

A program that needs one of these does not compile or link. Nothing here is declared in a header.

| Header | Missing |
|---|---|
| no such header | `complex.h`, `fenv.h`, `stdatomic.h`, `tgmath.h`, `threads.h`, `uchar.h`, `wctype.h` |
| `inttypes.h` | `wcstoimax`, `wcstoumax` |
| `stdlib.h` | `strtold`, `aligned_alloc`, `quick_exit`, `at_quick_exit`, `_Exit`, the multibyte functions (`mblen`, `mbtowc`, `mbstowcs`, ...), `mkstemp`, `putenv`, `random` |
| `stdio.h` | `freopen`, `popen`, `pclose`, `tmpfile`, `tmpnam`, `dprintf`, `asprintf`, `open_memstream`, `fmemopen`, `flockfile` and the `_unlocked` functions; `long double` and wide characters in formats, `%n` in `printf`, `%m...` in `scanf` |
| `string.h`, `strings.h` | `strcoll`, `strxfrm`, `stpcpy`, `strsep`, `strlcpy`, `memrchr`, `memmem`, `strsignal`, `strerror_r`, `index`, `rindex`, `bcopy` |
| `time.h`, `sys/time.h` | `timespec_get`, `clock_getres`, `clock_nanosleep`, `strptime`, the `timer_` functions; `select`, `settimeofday`, `struct timezone`, `timeradd` and the like |
| `unistd.h`, `sys/wait.h` | `execl`, `execlp`, `execle`, `fexecve`, `dup3`, `truncate`, `lchown`, `nice`, `ttyname`, `getlogin`, `gethostname`, `sysconf`, `pathconf`, `getsid`, `getpgid`, `waitid` |
| `signal.h` | `sigsuspend`, `sigwait`, `sigtimedwait`, `sigqueue`, `pthread_sigmask`, `pthread_kill`, `psignal`, the names of real-time signals |
| `getopt.h` | `getopt_long_only` |
| `wchar.h` | `mbstate_t` and every conversion (`mbrtowc`, `btowc`, `wcstol`, ...), `wprintf`, `fgetwc` and the like, `wcsspn`, `wcscspn`, `wcspbrk`, `wcstok`, `wcscoll`, `wcsftime` |
| `locale.h` | `newlocale`, `uselocale` and the functions with `_l` |
| `math.h` | `rint`, `nearbyint`, `lrint`, `lround`, `remainder`, `remquo`, `fma`, `fdim`, `nextafter`, `ilogb`, `logb`, `nan`, `erf`, `tgamma`, `lgamma`, the comparison macros; `fabsl`, `floorl`, `sqrtl` and the other exact functions for `long double` |
| `pthread.h` | condition variables, `pthread_once`, read-write locks, spin locks, barriers, semaphores, `pthread_mutex_timedlock`, robust and shared mutexes, `pthread_cancel` |
