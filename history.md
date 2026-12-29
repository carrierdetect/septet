# Where Septet comes from

Septet is a fork of ISODE, by way of two earlier revivals. This file records
that lineage and the evidence for it, because most of it is not written down
anywhere else and several widely repeated claims about ISODE are wrong.

Figures given as counts were measured from the trees themselves during the
assessment that preceded the fork; they are reproducible from the repositories
named.

## ISODE, to 1992

The ISO Development Environment was an implementation of the upper layers of
the OSI stack — ACSE, ROSE, RTSE, the presentation and session layers, the
ASN.1 compilers `pepy` and `pepsy`, and the X.500 directory implementation
`quipu` — principally the work of Marshall T. Rose, with contributions from
The MITRE Corporation, The Northrop Corporation, NYSERNet, Performance Systems
International, University College London, The University of Nottingham, X-Tel
Services and The Wollongong Group. Northrop provided the initial sponsorship;
DARPA and the Rome Air Development Center funded part of the work under
contract F30602-88-C-0016 to NYSERNet.

Authorship is more distributed than that contributor list suggests, the list
naming only institutions and Rose. **Steve Kille**, at University College
London, was president of the ISODE Consortium and the architect of its X.400
and X.500 components; he designed QUIPU with **Colin Robbins** as lead
engineer, largely funded by the INCA project and deployed in the Paradise
pilot. His *Implementing X.400 and X.500: The PP and QUIPU Systems* is the
fullest account of that side of the system.

The source bears this out, and in a particular way: Kille is cited almost
always as the author of a *specification being implemented* rather than of the
code. `compat/na2norm.c` and `compat/norm2na.c` implement "An interim approach
to use of Network Addresses", S.E. Kille, 16 January 1989 [seen];
`compat/dgram.c` cites his UCL Research Note RN/89/14 of February 1989 [seen];
`others/quipu/uips/doog/README` describes itself as an implementation of his
User Friendly Naming proposal [seen]; and `others/tsbridge/tsbridge.8c` is
"based on an idea by Steve Kille of University College London and Christian
Huitema of INRIA" [seen]. He also appears inside QUIPU's own sample directory
as a UCL entry, telephone number included.

**Julian Onions**, at the University of Nottingham, is named as often as anyone
in the source — the X.25 support, `tsbridge`, and the ASN.1 real-number
conversions. His `/* THIS doesn't work - JPO */` still marks the selector
comparison in `support/tsapd.c` that 8.0.5 replaced [seen]. **John Pavel**
appears across the X.25 back-ends and **Damanjit Mahl** across QUIPU.

**Release 8.0, 19 June 1992, was the last public release.** The tarball that
circulated afterwards, and which every later revival starts from, is dated
07-Jul-1992.

### The 9.x that never was

ISODE 9.x is often said to exist. It does not, and the reason is visible in the
tree: **1,265 files carry an RCS header reading `Revision 9.0`**, all
timestamped 1992/06/16, sitting directly above `Release 8.0`. The revision
counter was simply ahead of the release number. No file anywhere in the tree
carries a `Revision 10`.

The release history leaves no room for one either. After 8.0 the ISODE
Consortium numbered its work **IC R1** (March 1993), **IC R2** (June 1994) and a
planned **IC R3** (June 1995) — never 9.x. The Consortium became Isode Ltd on
20 May 1996 and the product went commercial, which is where the public trail
ends.

Everything after that point is a separate story from this one. Isode Ltd still
trades, selling fully supported X.400 and X.500 products, and Septet has no
connection to the company or its code: the shared ancestry stops at the 1992
public release. See the note in [README.md](README.md).

### 8.0.5

Base 8.0 plus five patch tarballs. It adds 17 files and modifies 144. Of those
144, only 27 are the conversion from `varargs.h` to `stdarg.h`; the other 117
change something else, and of 791 added lines roughly 69% are code unrelated to
varargs, 14% stdarg and prototypes, 11% comment, and 6% POSIX adjustments.

In substance **8.0.5 is the Solaris 2 and Linux port**: `/usr/ccs/bin/make`
detection throughout the `make` wrappers, `config/solaris.{h,h.ucb,make}`, and
changes of the form `getdtablesize()` → `sysconf(_SC_OPEN_MAX)`.

#### It is a 2006 port, not a 1990s one `[seen]`

Easy to assume the patches are contemporaneous with 8.0. They are not, and the
archive dates itself. Inside `isode-8.0.5.tar`:

| Member | mtime |
| --- | --- |
| `isode-8.tar.gz` | 1998-10-29 |
| `isode-8-patch1.tar.gz` | **2006-12-21** |
| `isode-8-patch2.tar.gz` | 1998-10-29 |
| `isode-8-patch3.tar.gz` | 1999-01-14 |
| `isode-8-patch4.tar.gz` | 1998-12-06 |
| `isode-8-patch5.tar.gz` | **2006-12-23** |

The outer tar preserved each member's mtime -- which is exactly why the two
2006 dates mean something. Had the archive simply been repacked, every member
would carry one date; instead four kept their 1998 and 1999 stamps while two
did not. Those two were genuinely rebuilt, eight years after the rest.

Patch 5 is the substantial one: **73 files, with mtimes spread from 2006-03-17
to 2006-12-23** -- nine months of work, not an afternoon's. The files it
carries are `compat/asprintf.c`, `compat/getpassword.c`, `compat/serror.c`,
`compat/logger.c`, `dirent/getcwd.c`, `dirent/scandir.c`, `h/general.h` and
most of `h/*.h`.

The accompanying `isode-readme.txt` states the purpose outright: *"The ISODE-8.0
upper layer OSI stack library and ASN.1 compiler pepsy required for OSIMIS
compile with GNU gcc version 4.0.2 on linux."* gcc 4.0.2 was released in
September 2005, which fits the dates. The tar's members are owned by
`ees2gp/eestaff`, a UCL Electronic Engineering account, and the archive is
published under a UCL project page whose path names Emanics.

Two things follow, and both matter here.

**OSIMIS was plausibly the last software to depend on the original ISODE
stack.** December 2006 is the newest date anywhere in this lineage, it is
maintenance rather than packaging, and the reason given for it is that OSIMIS
needed ISODE's `pepsy` to build. Nothing later is known to this project.

**8.0.5 is a second, independent attempt at Septet's own problem** -- making
1992 C compile on a modern toolchain -- made fourteen years earlier against
gcc 4 instead of gcc 14. That reframes the 117 non-varargs changes from
historical curiosity into prior art, and it explains why the files patch 5
touches overlap so heavily with the ones this fork has had to fix. Worth
reading before solving any of them a third time.

It also means overlaps will keep appearing that are **not** inheritance. The
`getdtablesize()` → `sysconf(_SC_OPEN_MAX)` change named above is in this tree,
but it arrived in `9c41cbca` (2022) as a per-file `#define` from the Linux work
and not from 8.0.5 at all. Convergent fixes to the same 1992 source are the
norm in this lineage, so provenance has to be checked per change rather than
assumed from a resemblance.

#### What patch 5 actually contains `[seen]`

Diffed against this repository's own 1992 import, `e58b99dc`, which is the
baseline to use -- see [CLAUDE.md](CLAUDE.md) on why `../osi-refs/isode-8.0`
is not one. **73 files: 63 that 8.0 already had, changed by 1,044 lines of
which 1,040 survive a whitespace-insensitive diff, and 8 that are new.** It is
almost pure substance; there is no reformatting to see through.

The new files are `config/linux.{h,make}`, `config/solaris.{h,make}`,
`h/config.h`, and pre-generated `lex.c` for `pepy`, `pepsy` and `rosy` -- the
last three so a build needs no `lex`.

The changes fall into four kinds.

**The varargs conversion, and the prototypes it forces.** Every `*lose()`
error reporter -- `tsaplose`, `ssaplose`, `acsaplose`, `rosaplose`,
`rtsaplose`, `ronotlose`, `psaplose` -- plus `ll_log`, `ll_printf`,
`ll_preset`, `vprint` and `TManGen`. Definitions go from `(va_alist) va_dcl`
with a `va_arg` to recover the first argument, to `(struct TSAPdisconnect* td,
...)` with `va_start (ap, td)`. Declarations in the headers get a dual form:

    #ifdef __STDC__
    int     tsaplose (struct TSAPdisconnect*, ...);
    #else
    int     tsaplose ();
    int     tpktlose ();
    #endif

which also splits the combined `int tpktlose (), tsaplose ();` declarations,
since only one of each pair is variadic. **Only variadic definitions are
converted**; ordinary K&R definitions in the same files are left alone, which
is what the `[check]` in CLAUDE.md was asking and the reason 8.0.5 is safe
prior art for a tree that still has to meet `8c -B`.

**Linux and SVR4 configuration, in the code rather than the config header.**
`#ifndef LINUX` around `h/general.h`'s `sprintf()` redeclarations, which glibc
makes conflicting; `#ifdef LINUX #include <time.h>`; `SVR4_UCB` added to the
`BSD44 || _AIX` arm; `LINUX` added to the `!SYS5 && !XOS_2` guards in
`compat/getpassword.c`; `SYS5 || LINUX` in `h/sys.file.h`.

**Accommodations to a libc that hides its internals.** `dirent/scandir.c` can
no longer reach `dirp->dd_fd`, glibc's `DIR` being opaque, and passes the
`DIR *` itself.

**And a handful of real fixes that have nothing to do with portability**,
which is the part worth reading for its own sake rather than for the port:

- `quipu/dish/add.c`: `mktemp` → **`mkstemp`**, closing the classic race.
- `support/isod.c`: `adios()` gains a severity as its first argument,
  `adios (NULLCP, ...)` becoming `adios (LLOG_FATAL, NULLCP, ...)`, which is
  a signature change propagated through the file.
- `h/quipu/entry.h`: several declarations gain the **`static`** their
  definitions already had.

The three biggest single files are `support/isod.c` (127 lines),
`support/tsapd.c` (121) and `support/lppd.c` (79) -- the daemons, and
`tsapd.c` is one this fork has already had reason to touch.

Its stdarg conversion is defective in three places. `pepy/pepy.c`,
`pepy/posy.c` and `rosy/rosy.c` each name `fmt` as the first parameter of
`pyyerror` while keeping the `va_arg (ap, YP)` line that the old `va_alist`
form required, so the first argument is fetched twice and the second is lost.
`rosy.c`'s copy also lost its `va_list ap;` declaration, so that file cannot
compile on any compiler.

## The licence, and the manual

ISODE's per-file notice says only that use is "subject to the restrictions of a
license agreement" and refers the reader to "the Preface in the User's Manual"
— a document absent from every circulating tarball, which is why the licensing
position was unclear for years.

The manual is not lost. **Wildboar's tree carries it**: `doc/volume1.pdf`
through `volume5.pdf`, plus `user.pdf`, `administrator.pdf`, `quick.pdf` and
`isode-8-update.pdf`. Volume 1, *Application Services*, holds the Preface.

Its terms: ISODE is "openly available but is NOT in the public domain";
commercial use is explicitly encouraged; permission is granted to use, copy,
modify and distribute without fee, on condition that the notice and the
reference to it are **retained unaltered in each module**, that contributors'
names are not used in advertising or publicity without written permission, and
that all contributors are held harmless, everything being supplied as-is.

That is effectively BSD-3-Clause. Jonathan Wilbur, who transcribed it, calls it
"basically identical to the MIT license"; the non-endorsement clause makes
BSD-3 the closer comparison. Neither assessment is a lawyer's.

**Two corrections worth keeping on record.** Wikipedia and the Kampbell
repository's own description both call ISODE 8.0 public domain; the licence text
explicitly says it is not. And the per-file notices, which pristine 8.0 carries
in 1,184 files and Kampbell's tree in 1,245, survive in exactly **1** file of
Wildboar's after a commit of 2026-08-11 titled `clean up comments`. Restoring
them is phase 1 of [plan.md](plan.md).

## Kampbell, 2016

Francis ANDRE, as `Kampbell`, began the first revival. The root commit of the
line Septet descends from is his, 18 February 2016:

```
isode-8.0 dated 07-Jul-1992 from http://ftp.sunet.se/pub/network/isode/
Reformatted with astyle -z2 -r -n --style=google -T -Z ./*.c
```

That second commit matters more than it looks: **the whole tree was
reformatted**, so textual diffs against pristine 8.0 are meaningless from this
point on, and folding in the 8.0.5 patches requires a semantic comparison
file by file rather than `patch`.

He worked on it from February to April 2016 — 58 commits, Cygwin fixes among
them. `abcpro1` added 36 in July 2022, `zosrothko` 4, and Francisco A. Lozano 3,
the last of those a Y2K fix merged as late as October 2026.

The separate `Kampbell/isode-8.0` repository stands at 64 commits, last touched
27 June 2022, and carries no licence file. Its conversion is unfinished: 48
files still use `va_alist`, and its `pyyerror` has no return type.

## Wildboar, 2022–2026

Jonathan M. Wilbur picked the tree up on 21 November 2022 and did the bulk of
the modernisation, 155 commits to August 2026, alongside 84 attributed to
"Cursor Agent" — the recent work is AI-assisted, which is worth knowing when
reading it.

What he finished: the conversion to full prototypes and `stdarg.h` across 80
files, with `pyyerror` corrected to `void pyyerror (YP yp, char* fmt, ...)`;
the `*x = NULL` int-conversion idiom fixed at source; implicit declarations
cleared out of `tsap/`, `dirent/` and `compat/`; minimal `UTF8String` support,
added after integration testing against Meerkat DSA showed `dish` rejecting
results containing them; a `LICENSE` transcribed from Volume 1; and the manual
PDFs, `docker/`, `k8s/`, `tests/` and `include/`.

The result builds. Against the same gcc 14 compile that gives pristine 8.0.5
one error in `compat/general.c`, nineteen in `compat/tailor.c` and one in
`psap/pe2ps.c`, Wildboar gives **none in any of the three** once the Makefile's
own `-D` flags are supplied. That is the single strongest reason Septet starts
here rather than from pristine.

What it does not have: any of the 8.0.5 patches, being rooted at base 8.0 —
including all three Solaris configuration files.

## Septet, 2026

Forked from `Wildboar-Software/isode` at `cc6b946`, 24 October 2026.

The aim is a maintained ISODE: modern Linux and BSD first, built with cmake and
properly packaged, while remaining buildable on the vintage platforms the suite
was written for. See [plan.md](plan.md) for the tree layout and the order of
work, and [README.md](README.md) for what Septet is.

The name is not derived from ISODE deliberately: Isode Ltd trades today in this
same category, so a name like `openisode` would be confusing in the one market
where confusion matters. The heritage belongs in this file instead.
