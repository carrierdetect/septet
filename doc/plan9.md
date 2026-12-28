# Plan 9 — what ISODE needs to compile under APE

This was `port/README.md`, the record of a port made against a separate
ISODE 8.0.5 tree and staged outside this one. Phase 4 applied it: the
staging area is gone and everything it held is now either in the tree, or
recorded below as a trap worth knowing before someone meets it again.

Read it as field notes, not as instructions. The "Applying" section it used
to carry has gone with the staging area, and the observations below were made
against 8.0.5, which is not quite this tree — several of the defects it
describes had already been fixed here independently.

## Where it all landed

| From the port | Now |
| --- | --- |
| `config/plan9.h` | `config/plan9.h`, with a `%FIXUPS%` marker |
| `config/plan9.make.patch` | `config/plan9.make`, rebuilt against this tree |
| `tools/pcc9` | `util/pcc9` |
| `tools/ranlib` | `util/ranlib9` (install as `ranlib` on `$PATH`) |
| `tools/mkstublib.sh`, `mkwrappers.sh` | `util/` |
| `tools/ln` | gone: 22 rules now spell `$(LN)`, which `plan9.make` sets to `cp` |
| `tools/addshebangs.sh` | gone: the four scripts carry `#!/bin/sh` |
| `compat/p9ecvt.c` and five more | `compat/ecvt.c`, `insque.c`, `sigmask.c`, `syslog.c`, `plan9.c`, `plan9yydebug.c` |
| `h/malloc.h`, `h/strings.h` | gone: `h/general.h` covers both once `PLAN9` is known |
| `h/sys/file.h` | folded into `h/sys.file.h`, ISODE's own shim |
| `h/syslog.h` | `h/plan9syslog.h` — *not* `syslog.h`, which would shadow |
| `patches/*.patch` | applied, superseded or found already fixed; see plan.md 4d |
| `tests/cotp_probe.py` | `tests/cotp_probe.py` |

Nothing in the port was an ISODE file, which is why `plan9.make` arrived as a
patch rather than a copy: `config/linux.make` carries ISODE's notice, and the
port's own tree did not redistribute it. That no longer applies here, where
`config/plan9.make` is a normal platform fragment and carries the notice.

## Four prerequisites on the system itself

    cp /bin/ape/sh /386/bin/sh
    cp <port>/tools/ranlib /386/bin/ranlib
    cp <port>/tools/ln /386/bin/ln
    sh <port>/tools/mkstublib.sh /386/lib/ape/libm.a

Each stands in for something Plan 9 genuinely does not have, rather than
papering over a difference. `ln` is needed because 17 rules across `rosy`,
`support` and `psap2-lpp` spell it literally instead of `$(LN)`, and Plan 9
has no links of any kind, so copying is the local equivalent.

`libdirent.a` needs the same stub treatment inside the ISODE tree:

    sh <port>/tools/mkstublib.sh <isode>/libdirent.a
    echo '/* empty: APE has POSIX dirent */' > <isode>/llib-ldirent

ISODE's `dirent` module is a replacement for platforms lacking POSIX
directory reading. APE has it -- `dirent.h` declares `opendir`, `readdir`
and `closedir`, and libap implements them -- so the module is deliberately
not built: doing so would shadow a working implementation with a 1992 one.
It does not compile here anyway, wanting a `<sys/errno.h>` APE lacks.
`support/Makefile` names both the archive and the lint library
unconditionally, so both have to exist.

APE's make takes the shell from a compile-time constant, `SHELLCOM "/bin/sh"`
at `/sys/src/ape/cmd/make/defs.h:17`, and **ignores the makefile's `SHELL`
variable entirely** (`dosys.c:181`). It forks a shell only for commands
containing metacharacters (`dosys.c:37`, `metas()`), so a build appears to
work for one or two files and then dies with `Make: Couldn't load Shell` on
the first command that needs one. `/386/bin` is in the `/bin` union and
glenda can write it, so the copy above is enough; rebuilding make with
`-DSHELLCOM='"/bin/ape/sh"'` would be the tidier fix.

This is a change to the system, not to ISODE, and it is the single most
confusing failure in the whole exercise: the message names the shell but
the makefile's `SHELL` setting has nothing to do with it.

`ranlib` does not exist on Plan 9 because `ar` maintains the archive symbol
table itself, so the no-op in `tools/ranlib` is semantically right rather
than a fudge. `util/make-lib.sh` calls `ranlib` by name, through `$PATH`.

Plan 9 has **no `ln` at all** -- the file system has no links -- so
`plan9.make` sets `LN = cp`. Without it the library step dies with
`Make: Cannot load ln`.

## The gaps, and which kind each is

**APE shortfalls** — absent headers `<malloc.h>`, `<strings.h>`,
`<sys/file.h>` and `<syslog.h>`; absent types `caddr_t`, `u_char`,
`u_short`, `u_int`, `u_long`; and `FD_SETSIZE`, which APE defines nowhere
even though `<sys/select.h>` declares `fd_set` as `long fds_bits[3]`. The
96-descriptor ceiling exists only as a comment, `/* assume FD_SETSIZE is
96 */` at `ape/lib/ap/plan9/_buf.c:42`, so every consumer must hard-code
it. `compat/select.c` is the first file that does.

**Feature-test macros** — APE's headers refuse to work unless
`_POSIX_SOURCE` and `_BSD_EXTENSION` are defined, and they refuse by
emitting English prose into the token stream. The first failure therefore
reads `/sys/include/ape/unistd.h:4 not a function` and `syntax error, last
name: header`, which says nothing about the actual cause. Recognise it.

**`NULL`** — ISODE assigns `NULL` to `char` lvalues 267 times across 101
files (`*bp = NULL`). gcc warns; `8c` refuses. They cannot be edited
blindly, since `*bp++ = NULL` on a `char **` is correct. APE guards its own
definition with `#ifndef NULL`, so `-DNULL=0` in `CFLAGS` settles every
site at once, and is what ISODE's own files assume when they write
`#ifndef NULL / #define NULL 0`.

**Implicit declarations** — K&R code calls `localtime()` with no
`<time.h>`, and `8c` will not invent a declaration. `plan9.h` includes
`<time.h>` because `manifest.h` includes `config.h` at its line 31, ahead
of everything else.

**Signal handler return type** — APE's handlers return void, as POSIX says;
ISODE defaults to `int` unless the platform is one of the few it knows
(`manifest.h:237`). It guards that with `#ifndef SFD`, so `plan9.h` defines
`SFD`/`SFP` and pre-empts it. Without that, `compat/getpassword.c:125`
fails with `argument prototype mismatch ... for signal`.

**The object suffix** — `8c` names its output for the architecture, so
`pcc -c general.c` leaves `general.8` and never `general.o`. make's target
therefore never appears, every file is recompiled on every pass, and the
library step finds nothing. Fixing the `.c.o` rule is not enough: ISODE's
Makefiles also carry explicit per-file rules that bypass suffix rules
(`compat/tailor.o` is compiled with `-DBINPATH=` and friends), and there
are such rules in most modules. Hence `tools/pcc9`, a `cc` wrapper that
adds `-o <base>.o` when `-c` is given, exactly one `.c` is named and no
`-o` appears. Set `CC = $(UTILDIR)pcc9`.

Note what the wrapper may not use: `expr` and `basename` are both in
`/bin/ape`, which is not on make's `$PATH`, so a wrapper that calls them
fails silently and does nothing. It uses `case` and `${src%.c}` instead.

**Shell scripts have no `#!`** — every script in the tree opens with
`: run this script through /bin/sh`. Unix shells tolerate that because a
failed `exec` falls back to running the file as a script; Plan 9 does not,
and make reports `Cannot load ../util/make-lib.sh`. `tools/addshebangs.sh`
prepends `#!/bin/ape/sh` to all of them.

**The host name** — `util/version.sh` hunts for one through `rprompt`,
`hostname`, `uname -n` and `who am i`, and under APE comes back with two
lines. The embedded newline makes the generated `<module>vrsn.c` an
unterminated string constant. The patch prefers `/dev/sysname`, which is
one line and always right on Plan 9.

**`HUGE` and `toascii`** are pre-ANSI names APE does not carry;
`psap/prim2real.c` and `compat/tailor.c` want them. Both are definitions
rather than code -- `HUGE_VAL` and a mask -- so `config.h` supplies them
and nothing needs to exist in a library. Note that `math.h`, like
`stdarg.h`, is under `/386/include/ape`, not `/sys/include/ape`: APE keeps
its architecture-dependent headers apart.

**syslog** is declared by the header this port adds but implemented
nowhere in APE or libbsd, so `compat/logger.c` fails to link with
`_ll_log: undefined: closelog`. `compat/p9syslog.c` implements the three
functions over Plan 9's own convention, a file per facility under
`/sys/log`, falling back to stderr when that cannot be opened -- which it
usually cannot, since the directory belongs to `sys`.

**ANSI prototypes where ISODE wants K&R function pointers.** This is a
class of problem rather than one bug, and it will recur. Under `SOCKETS`,
`h/internet.h` defines `write_tcp_socket` as plain `write`; `tp0ts.c:839`
does not merely call it but stores it in an `IFP`, ISODE's `int (*)()`.
APE prototypes `write` as `long(int, const void *, unsigned long)`, so 8c
rejects the assignment -- rightly, since calling a `long`-returning
function through an `int (*)()` is undefined whatever a 386 does with it.
`compat/p9sock.c` provides wrappers of exactly `IFP`'s shape and
`internet.h` points the macros at those. Expect the same wherever ISODE
puts a libc function in one of its function-pointer fields.

**Implicit declaration as load-bearing structure.** Removing
`int write_tcp_socket ();` from `internet.h` -- it expands to `int write
();`, which collides with APE's prototype -- broke `tp0ts.c:840`, which had
no other declaration of `write` at all: most of the tree never includes
`<unistd.h>`. The fix is `#include <unistd.h>` in `config.h`, which reaches
every source through `h/general.h`. Worth knowing because the symptom
appears in a different file from the change, and names a different function
than the one edited.

**Signals.** `SIGEMT` is a V7/BSD signal POSIX never required and APE does
not define; ISODE uses it as a private wakeup for its `isore` helper, which
is what a spare signal is for. `manifest.h:102` already maps it to
`SIGUSR1` on AIX, so `config.h` follows the authors' own precedent.

What is deliberately *not* copied from that AIX stanza is its companion
`#define BSDSIGS`. Here that would switch on `fcntl(F_SETOWN)` and
`FASYNC` -- asynchronous I/O ownership Plan 9 has no equivalent of -- so it
would trade two missing functions for a missing kernel facility.
`compat/p9sigs.c` supplies those two instead, `sigblock` and `sigsetmask`,
over POSIX `sigprocmask`, which APE does implement
(`ape/lib/ap/plan9/sigprocmask.c`). `h/manifest.h` builds its
`sigioblock`/`sigiomask` macros out of exactly that pair, and `sigmask` and
`SBV` it already defines itself.

**`union wait`.** `tsap/tsaplisten.c`'s SIGCHLD reaper is gated on `BSD42`
and uses `wait3` with BSD's `union wait`. APE declares `wait3` with an
`int *` status and has no `struct rusage` to cast a null pointer to, so the
branch cannot compile. The patch adds a `PLAN9` branch alongside the
existing `HPUX` and `BSD42` ones, using `waitpid` -- the portable spelling
of the same loop -- and narrows the `BSD42` gate to exclude it. This is a
source patch rather than a `config.h` definition because the types differ
in the *call*, which no macro can bridge.

**Not an APE problem at all, but worth recording:** 15 of the 27
per-directory `make` wrappers carry no `MODULE=` (`h`, `pepy`, `pepsy`,
`support`, `quipu`, `dsap` and more). A generator keyed on that string
leaves them with no arguments, so make never reads `config/CONFIG.make`,
`INCDIR` is undefined, and `h/Makefile`'s `$(INCDIR)$(TARGET):` collapses
to a bare colon. It is reported as a syntax error on the file's last
*logical* line -- APE's make counts backslash continuations as one line, so
the number does not match any physical line you can look at. Take
everything after `exec $M` instead.

**Syslog is unfinished.** `h/syslog.h` is declarations only, so that
`compat/logger.c` compiles. Plan 9 has no `syslog(3)` under APE; the calls
still need an implementation over its own `/sys/log` before anything links.

## How far it gets

As of 24 December 2026, on the 9legacy image described in `../vm/README.md`:

- `compat` builds complete from scratch -- 59 of 59 objects, including the
  `p9syslog.c` added here -- and `libcompat.a` carries a symbol table.
- `h` builds, though its `all` target is empty by design; only `inst-all`
  does work, and that is untested.
- `ssap` builds complete: 29 objects, `libssap.a` at 657,602 bytes, with
  no new gaps at all -- the first module the accumulated fixes carried
  through untouched.
- `tsap` builds complete: 20 objects, `libtsap.a` at 344,014 bytes. That is
  the transport layer, `ts2tcp.c` included, so RFC 1006 over TCP is
  compiled. `ts2bsd.o` is in the archive but is a stub of two symbols:
  `TP4` is undefined, so the `AF_ISO` back-end is not built. Nothing here
  has been *run* over a network yet.
- `pepy` builds: `xpepy`, the ASN.1 compiler, at 350,903 bytes -- and it
  **compiles ASN.1 correctly**, turning `hello_world.py` into 118 lines of
  C and exiting 0. Its version banner also confirms the `version.sh` patch:
  one line, right host name. `posy` in the same module still fails.
- `support` builds all four of its programs: **`xtsapd` (1,037,886 bytes),
  `xisoc` (1,884,643), `xisod` (1,682,595) and `xisore` (344,886)**, over a
  `libisode.a` of 6,144,460 bytes. Its `all` stops after them on
  `aliases.local`, a site configuration data file rather than code.
- `rosy`, `ronot` and `psap2` build complete, `librosy.a` at 461,180 bytes,
  `libronot.a` at 149,072 and `libpsap2.a` at 544,826.
- `pepsy` builds complete: `xpepsy` at 598,220 bytes and `libpepsy.a` at
  367,458 -- and with it `rtsap` (24 objects) and `rosap` (23). `acsap`
  builds its library, `libacsap.a` at 570,018 bytes.
- `psap` builds complete: 88 objects, `libpsap.a` at 701,214 bytes, and
  **all three of its programs link and run** -- `psaptest`, `hex2pe` and
  `dec2pe`.

**ISODE's ASN.1 codec is correct on Plan 9**, which is the first evidence
in this project that is not an estimate:

    term% echo '30 03 02 01 2a' | ./hex2pe >/tmp/x.ber
    term% ./psaptest ps2pl </tmp/x.ber
    ( UNIV SEQ
        ( UNIV INT 0x1
            0x2a
        )
    )

A SEQUENCE wrapping INTEGER 42, encoded by one ISODE program and decoded
by another, both compiled by `8c` and linked by `8l`.

Not yet attempted: `rtsap`, `rosap`, `acsap`, `pepy`, `pepsy`, `support`. The known deferred gap is `setsockopt`,
which will fail at link time, not compile time -- and now that psap links,
link-time gaps are the ones that bite.

## extract.sh silently corrupts every generated header

This one deserves to be read before anything else in the tree is
generated, because nothing reports an error.

`util/extract.sh` is ISODE's own tiny preprocessor: `%BEGIN(PEPY)%` and
`%END(PEPY)%` mark sections, and `extract.sh PEPY < pepsy.h.gnrc > pepy.h`
keeps the named one and deletes the rest. It builds a sed script with one
`/%BEGIN($i)%/d` per name to strip the markers of the section being kept,
followed by a catch-all `/%BEGIN(.*)%/,/%END(.*)%/d` to delete whole
unwanted blocks.

Plan 9's sed takes regexp(6) syntax, in which `(` and `)` are grouping
metacharacters rather than literals. So `/%BEGIN(PEPY)%/` matches
`%BEGINPEPY%` and never fires -- while the catch-all still matches, because
`.*` swallows the literal parens. Every section is deleted, including the
one asked for. `pepy.h` came out missing `extern char *pepyversion;`, and
the first sign of it was `pepy.c:304: name not declared: pepyversion`, four
steps away from the cause.

The patch brackets the parens -- `[(]` and `[)]` -- which is literal in
both regexp(6) and POSIX BRE, so it is portable rather than Plan 9
specific. Every `.gnrc` in the tree goes through this script.

## Missing libc, filled in rather than worked around

Each of these is a BSD or pre-standard function APE simply lacks. They are
in `compat/` as implementations, not stubs, because every one of them has
callers that depend on what it returns:

| gap | where it bites | answer |
| --- | --- | --- |
| `syslog`, `openlog`, `closelog` | `compat/logger.c` | `p9syslog.c`, over a file per facility under `/sys/log`, falling back to stderr |
| `sigblock`, `sigsetmask` | `manifest.h`'s `sigioblock` macros, used by `tsaprovider.c` | `p9sigs.c`, over POSIX `sigprocmask` |
| `snprint` | Plan 9's own yacc skeleton | `p9snprint.c`, over `vsnprintf` |
| `yydebug` | ISODE expects its yacc to emit the variable | `p9yydebug.c` |
| `ecvt` | `pepsy.c`, `posy.c`, `rosy.c`, dumping ASN.1 REALs | `p9ecvt.c`, over `sprintf("%e")` |
| `insque`, `remque` | `tsaprovider.c`, `tp0ts.c` queue threading | `p9queue.c` |
| read/write as `IFP` | `tp0ts.c:839` | `p9sock.c`, wrappers of ISODE's own shape |

`sigpause` joins `p9sigs.c` for `support/isod.c`, as `sigsuspend` with the
mask spelled as an int.

Two more are definitions rather than code, so they live in `config.h`:
`HUGE` as `HUGE_VAL`, `toascii` as its mask, `SIGEMT` as `SIGUSR1`, and
`vfork` as `fork` -- the last because `tsaprovider.c` uses vfork only as
fork-then-exec, and vfork's shared address space and suspended parent were
always an optimisation rather than a dependency. Plan 9's own idiom would
be `rfork`, which APE does not expose either.

## A real defect in ISODE 8.0.5's stdarg conversion

`pepy/pyyerror` is wrong in the 8.0.5 patches, on every platform. The base
8.0 code was `pyyerror (va_alist) va_dcl`, where every argument is variadic
and `yp = va_arg (ap, YP)` correctly fetched the first. The conversion
named `fmt` as the first parameter but kept that `va_arg` line, so with
callers writing `pyyerror (yp, "text", ...)` -- as all of them do -- `fmt`
receives the YP and `yp` receives the format string. Any pepy error
message would print garbage or crash.

gcc only warns about the mismatched pointer at the call sites, so it has
sat there unnoticed. 8c rejects it, which is how it surfaced. The patch
restores the base code's semantics with a correct prototype.

The defect is in three files, each tool carrying its own copy of the
function: `pepy/pepy.c`, `pepy/posy.c` and `rosy/rosy.c`. The first two are
patched here; `rosy` has not been built yet, and will need the same.

## Two traps in pcc itself

These cost more than everything else together, because in both cases the
tools report success.

**`pcc` does not accept `.o` files as input.** It recognises `.c`, `.8`
and `.a` only. Hand it one and it answers `no files to compile or load`,
and the link then fails with `_main: undefined: main` even though `nm`
shows `main` defined in the object you named -- the object was never read.
A `.o` and a `.8` are byte-identical; `cp foo.o foo.8` links and runs. So
the wrapper has to bridge *both* directions: name outputs `.o` so make can
see its targets, and present `.o` operands to pcc as `.8` copies.

**`pcc -s` is not Unix's "strip" -- it takes an argument.** `pcc.c:93`
passes it on as `-s<arg>` via `ARGF()`, so it consumes the *following*
argument. ISODE's `LDFLAGS = -s` therefore ate the `-o`, and every link
exited 0 having written no file at all; make saw success and carried on,
so `all` "succeeded" with no executables anywhere. `plan9.make` sets
`LDFLAGS` empty. Plan 9 has no `strip` in any case.

## Plan 9's yacc works, but emits native-flavoured code

`yacc` and `lex` both exist on Plan 9, and yacc handled ISODE's grammar
exactly as expected, reporting the same 20 shift/reduce and 9 reduce/reduce
conflicts the Makefile predicts. What differs is the skeleton it emits,
`/sys/lib/yaccpar`, which is written against native libc:

- it calls `snprint`, a Plan 9 name with no POSIX equivalent, so every
  yacc-using module fails with `yytokname: undefined: snprint`.
  `compat/p9snprint.c` wraps APE's `vsnprintf`.
- it `#define`s `yydebug` to 0 rather than emitting `int yydebug`, which
  bison and byacc both do. ISODE relies on the variable --
  `pepy.c:260` does `yydebug++` for its `-d` flag -- so the link fails.
  `compat/p9yydebug.c` defines it, in its own file so that a module
  defining its own cannot collide.

These two are not reached through `libcompat.a`: `xpepy` links a hand-named
list of objects, not the library, so `pepy/Makefile`'s `PEPYLIBES` has to
name them. The same will be needed in `pepsy` and `rosy`.

## No libm

`pepy`, `pepsy` and `rosy` link `-lm`, and APE has no libm: its math
functions are in libap, which pcc links anyway, and `<math.h>` is right
there in `/386/include/ape`. 8l stops with `cannot open
/386/lib/ape/libm.a`. `tools/mklibm.sh` creates a stub archive, which is
the honest answer rather than a fudge -- the library it names really is
already linked -- and covers modules not yet reached, which patching three
Makefiles would not.

## ar: the one place the no-op ranlib is not enough

`util/make-lib.sh` builds archives with `ar q`, the quick append. Plan 9's
ar(1) is explicit that the symbol table is maintained whenever the archive
is modified, *except when the q key is specified*. The archives therefore
came out with no symbol table, and every link against them reported
`libpsap.a: first entry not symbol header`. The patch to `make-lib.sh`
changes the key to `r`, after which `ranlib` really is a no-op and the
archives grow by roughly the size of the table.

## Not gaps

`varargs.h` is less of a problem than the review assumed. The 8.0.5 patches
already convert 27 of the 88 affected files to `<stdarg.h>`, including the
`va_alist`/`va_dcl` rewrites that the review called the one non-mechanical
part of the job. 61 remain.

`8c -B` permits unprototyped functions rather than requiring them, so a
file the patches modernised costs nothing. There is no tension between
`-B` and the patched tree.
