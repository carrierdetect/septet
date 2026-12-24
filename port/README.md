# port — what ISODE 8.0.5 needs to compile under APE

Everything here applies to a **patched** tree: ISODE 8.0 plus the five UCL
patch archives, as `../osi-refs/osimis/isode-8.0.5.tar` unpacks them. Build
from 8.0.5 and cite 8.0 — the reasoning is in CLAUDE.md.

Nothing here is an ISODE file. `plan9.make` is supplied as a patch against
`config/linux.make` rather than as a copy, because that file carries
ISODE's own notice and this repository does not redistribute it.

## Two prerequisites on the system itself

    cp /bin/ape/sh /386/bin/sh
    cp <port>/tools/ranlib /386/bin/ranlib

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

## Applying

    cd <tree>
    cp /path/to/port/config/plan9.h  config/plan9.h
    patch config/linux.make -o config/plan9.make < /path/to/port/config/plan9.make.patch
    cp /path/to/port/h/malloc.h  /path/to/port/h/strings.h  h/
    cp /path/to/port/h/syslog.h  h/
    mkdir -p h/sys && cp /path/to/port/h/sys/file.h h/sys/
    cp /path/to/port/tools/pcc9 util/pcc9 && chmod +x util/pcc9
    sh /path/to/port/tools/mkwrappers.sh $PWD
    sh /path/to/port/tools/addshebangs.sh $PWD
    for p in /path/to/port/patches/*.patch; do patch -p0 < $p; done
    cp config/plan9.h h/config.h
    cp config/plan9.make config/CONFIG.make
    cd compat && ./make all

`h/` is on the angle-bracket search path (`OPTIONS` carries `-I../h`), so
the four headers satisfy `#include <malloc.h>` and friends without touching
APE itself.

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

- `compat` builds complete from scratch -- 58 of 58 objects, `libcompat.a`
  at 543,518 bytes, with `tailor.o` present in the archive.
- `h` builds, though its `all` target is empty by design; only `inst-all`
  does work, and that is untested.

Not yet attempted: `psap` onwards. The known deferred gap is `setsockopt`,
which will fail at link time, not compile time.

## Not gaps

`varargs.h` is less of a problem than the review assumed. The 8.0.5 patches
already convert 27 of the 88 affected files to `<stdarg.h>`, including the
`va_alist`/`va_dcl` rewrites that the review called the one non-mechanical
part of the job. 61 remain.

`8c -B` permits unprototyped functions rather than requiring them, so a
file the patches modernised costs nothing. There is no tension between
`-B` and the patched tree.
