# The macro vocabulary

Septet's straddle of 1990s and modern platforms rests on `h/config.h` being the
only interface between platform detection and source code (see
[../plan.md](../plan.md)). That only works if the set of macros the tree may
test is **declared and closed**. This file is the measurement that has to come
before the declaration: what the tree tests today, and where each answer comes
from.

Counts are from the merge base plus phase 2, over 1,198 `.c` and `.h` files,
excluding `config/`, `patches/`, `doc/` and `port/`.

## How this was measured, and what it misses

A scan collected, per file, every macro `#define`d and every macro tested by
`#ifdef`, `#ifndef`, `#if defined(...)` or a bare identifier in `#if`. A macro
counts as externally tested in a file when that file tests it without defining
it.

Two blind spots matter, and both were found by checking results rather than
trusting them:

- **Valued macros are invisible.** `TSDU_COPY_LIMIT` is `#define`d in
  `config/ccur.h` and used as a number in `tsap/ts2tli.c`, never in a
  conditional. A test-only scan calls it dead. It is not.
- **Macros a file defaults for itself are excluded.** `others/rtf/rtfd.c` has
  `#ifndef ANON / #define ANON "ftp"`, so the "tests but does not define" rule
  drops it -- yet `config/alpaca.h` and `config/cheetah.h` both set
  `ANON "anon"`, and overriding that default is the whole point.

So the figures below are a floor for what is live, not a ceiling. Anything
called dead here was checked by hand.

## What the platform layer actually answers

**57 macros** are defined across the 35 `config/*.h` headers:

| Kind | Count | Notes |
| --- | --- | --- |
| Boolean feature macros | 49 | The vocabulary proper; listed below |
| Valued macros, with an in-source default | 2 | `ANON` (string), `TSDU_COPY_LIMIT` (number) |
| Mechanism | 1 | `_CONFIG_`, the header's own guard |
| Compiler workaround | 1 | `register`, defined empty under `#ifdef sgi` in `config/sys52-exos.h` -- "screwy compiler!" |
| Defined but consulted nowhere | 4 | `FEDORA`, `SOLARIS`, `TSBRIDGE`, `aiws` |

The 49:

```
AIX        ASPRINTF   BIND       BSD42      BSD43      BSD44      BSDSIGS
BSD_TP4    CCUR_X25   CYGWIN     DEBUG      EXOS       GETCWD     GETDENTS
HPUX       LINUX      MIPS       NFS        NOGOSIP    ROS        RT
RTnet_R02  SOCKETS    STRDUP     SUNLINK_5_2 SUNLINK_6_0 SUNLINK_7_0
SUNOS4     SUNOS41    SUN_TP4    SUN_X25    SVR3       SVR4       SVR4_UCB
SYS5       TCP        TEMPNAM    TLI_TCP    TLI_TP     TP4        UBC_X25
UBC_X25_WRITEV USE_PP  VSPRINTF   WIN        WRITEV     X25        XOS_2
XTI_TP
```

The four dead ones are worth noting, because two are a platform's own name.
`config/solaris.h` defines `SOLARIS` and nothing anywhere reads it; Solaris is
distinguished in practice by `SVR4` and `SYS5`. `config/fedora.h` defines
`FEDORA` to the same effect. A config header naming its platform in a macro no
source consults is a trap for whoever next assumes that macro works.

The make fragments contribute only three macros, via `-D`: `PEPSY_REALS`,
`DEBUG` and `_NO_PROTO`. The platform answer is therefore almost entirely in
the headers, which is what makes one generated `h/config.h` a sufficient
contract.

## What the tree tests that nothing sets

**291 macros** are tested somewhere and defined nowhere in the tree. They are
not one problem but four:

Counts are given twice, because the second is the one that matters. The
top-level `everything` target is `all` plus `all-ftam all-ftam-ftp all-vt
all-quipu all-snmp all-lpp`; it never recurses into `others/` or `paradise/`,
where `others` survives only in an unused variable. So a macro tested solely
under those trees, or under the vendored `tests/unity` and `snmp/gawk`, is not
part of anything a default build compiles.

| Category | All of the tree | Inside the default build | In the vocabulary? |
| --- | --- | --- | --- |
| Dead-code markers | 4 macros / 195 sites | 4 / 130 | No -- these disable code |
| Vendor compiler predefines | 69 macros / 136 sites | 51 / 91 | No -- the compiler supplies them |
| System header probes | 28 macros / 71 sites | 15 / 39 | No -- the system headers supply them |
| Orphan build options | 190 macros / 475 sites | **92 / 253** | Case by case |
| **Total** | **291 / 877** | **162 / 513** | |

**Dead-code markers** are the K&R idiom for commenting out a block:
`lint` (102 files), `notdef` (69), `notanymore` (15), `notyet` (9). Nothing
defines them and nothing should. They are how the original authors disabled
code without deleting it, and `#ifdef notdef` is self-documenting once you know
the convention.

**Vendor predefines** are `sun` (17 files), `apollo` (13), `hpux` (7),
`ultrix` (7), `masscomp` (6), `sgi` (5), `mips` (4), `vax` (4), `pyr` (3) and
60 more. A 1990s vendor compiler defined these itself. No modern compiler does,
so every one of these branches is dead on tier 1 and live only where the
original compiler still runs -- which is precisely what tiers 2 and 3 are for.
They must not be reinvented in `config/*.h`: that would make the two paths
disagree, which is the failure the closed vocabulary exists to prevent.

**System header probes** test for things like `TIOCNOTTY` (14), `MAXBSIZE`
(6), `FIONBIO` (5), `SIGPOLL` (5), `O_NDELAY` (4). These are legitimate and
come from the platform's own headers.

**Orphan build options** are 190 macros across 475 sites that no config header
and no make fragment sets. The largest are `NO_STATS` (40 files), `TURBO_DISK`
(25), `HULA` (17), `BRIDGE` (16), `ULTRIX_X25_DEMSA` (16), `MGMT` (12),
`CAMTEC_CCL` (11), `ISOCONN` (11), `QUIPU_CONSOLE` (10), `ULTRIX_X25` (10). The
only way to turn one on is to hand-edit `CFLAGS`.

They are **not** undocumented, which an earlier draft of this file claimed.
`config/OPTIONS`, dated 7 December 1989 and signed `/mtr` -- Marshall T. Rose
-- documents 63 compile-time options over 199 lines, and **21 of these orphans
are among them**: `MGMT`, `OSISEC`, `CAMTEC_CCL`, `ULTRIX_X25`,
`ULTRIX_X25_DEMSA`, `BRIDGE_X25`, `ICL_TLI`, `HPUX_X25`, `SHADOW_PW`,
`KRB_PASSWD`, `AUX`, `OSX`, `PEPSY_REALS` and others.

That file explains the original design, and it is not the one assumed above.
`config/OPTIONS` is the menu of everything a port may choose;
`config/<platform>.h` is one porter's selection from it. A macro being set by
no shipped header does not mean it is lost -- it means no shipped platform
chose it. Rose's file opens by telling you as much: "Look at the skeleton files
provided to get the flare of things."

So the orphans divide again:

- **21 documented options nobody selected.** Not a defect. They need carrying
  into the vocabulary with Rose's descriptions, so both build paths can offer
  them.
- **Macros in subtrees that are never built.** `HULA`'s 17 sites are all in
  `others/cl`, which `others/Makefile` lists in `OTHERS` but never in `ALL` or
  `DIRS`, so `./make everything` never enters it. Confirmed: a full build
  leaves no object files there. Its 17 sites are not live code at all.
- **The remainder**, which still need going through one at a time.

The live count is therefore lower than 190, and a recount that excludes
never-built directories is worth doing before any of this is acted on.

## Consequences for `h/config.h.in`

1. The vocabulary is the 49 boolean macros plus `ANON` and `TSDU_COPY_LIMIT`,
   documented one by one.
2. The four categories above are allowlisted in the CI check rather than
   admitted to the vocabulary, each for a different reason, and the check must
   distinguish them: a new vendor predefine is a portability bug, a new orphan
   option wants documenting, and a new dead-code marker is fine.
   `config/OPTIONS` gives 37 of the 49 live macros an authoritative
   description already; only 12 need writing, and they are the post-1989
   additions -- `LINUX`, `CYGWIN`, `ASPRINTF`, `STRDUP`, `GETCWD`, `DEBUG`,
   `MIPS`, `RT`, `RTnet_R02`, `TLI_TCP`, `XOS_2`, `BSDSIGS`.
3. `SOLARIS`, `FEDORA`, `TSBRIDGE` and `aiws` are removed `[decided]`, from
   `config/solaris.h`, `config/solaris.h.ucb`, `config/fedora.h`,
   `config/osx.h` and `config/aix.h`. None had a caller, and `SVR4`, `SYS5` and
   `LINUX` already carry the distinctions they were reserving. They can be
   re-added if a real need appears. Note that `config/OPTIONS` still documents
   `aiws`, and that `OSX` there means Olivetti's UNIX, not Apple's.
4. The 190 orphan options need a decision that is not purely mechanical: each
   is a feature to document and expose, or dead code to excise. That is a
   separate body of work from the contract itself and should not block it.

## Decisions on the three largest orphans

These were looked at in detail because they are the biggest, and the answers
turned out to differ. All three are kept.

### `NO_STATS` -- keep, for tier 2 and 3

Appears as `#ifndef NO_STATS` around `pslog (log_stat, LLOG_TRACE, ...)` calls,
so Quipu's statistics logging is compiled **in** by default and defining the
macro strips it. Nothing is unreachable; what is unreachable is the slimmer
build.

On tier 1 it is redundant. ISODE already has a runtime logging framework --
`LLog` with levels, configured from the tailor file, as `docker/quiputailor`
does with `dsaplog level=all sflags=tty`. Turning logging down there needs no
rebuild.

It is kept because tiers 2 and 3 are a different proposition `[decided]`. On
period hardware the binary size and the cost of a disabled logging call are
real, and there the compile-time strip is the right instrument. Document it as
a supported option; reach for the tailor file on tier 1 and the macro on
vintage targets.

### `TURBO_DISK` -- keep, as the tier 2 storage backend

An alternative storage layer built on **GDBM**: `quipu/turbo_disk.c` includes
`<gdbm.h>` and works in `GDBM_FILE` and `datum`. The default path writes text
EDB files wholesale and journals changes through `journal()`; the turbo path
writes per entry into a key-value database and searches through AVL-based
indexes. `quipu/turbo/` carries the migration tools, `edb2dbm.c` and
`edbcat.c`.

The intended direction is sqlite as the tier 1 backend, possibly by default
`[proposed]`. That leaves tiers 2 and 3 needing something else, and the dbm
family is a far better fit for them than sqlite: `ndbm` shipped with SVR4 and
with BSD, where sqlite wants a modern toolchain and brings a quarter of a
million lines with it. `TURBO_DISK` is the skeleton that split already has
`[decided]`.

Two facts to know before working on it. Only `turbo_disk.c` is guarded -- the
`#ifdef` spans lines 23 to 319 of 322, so with the macro off the file compiles
to a single empty stub. `turbo_search.c` (722 lines) and `turbo_debug.c` (271)
carry **no guard at all** and are compiled and linked unconditionally; most of
their content is unreachable, but not all, `idn_cmp` being called from the live
`quipu/ds_search.c`. And **gdbm is declared as a dependency nowhere** -- not in
`quipu.dockerfile`, the make fragments or `quipu/Makefile` -- so `-DTURBO_DISK`
does not build today until that is added.

The AVL routines in `h/quipu/turbo.h` are already used across `dsap`,
`paradise` and the Quipu core, so that part of the infrastructure is shared
regardless of the macro.

### `HULA` -- keep as an archive, not a feature

`others/cl` is ISODECL, the connectionless ISODE built by the **High
Performance Upper Layers** project. Its own `READ-ME` describes ROS over a
UNIT-DATA protocol stack using UDP as the network provider for connectionless
ISO transport, with `rousap`, `acusap`, `pusap2`, `susap` and `tusap` replacing
`rosap`, `acsap`, `psap2`, `ssap` and `tsap`, and `hulatest` replacing `imisc`.

The same file says, in its own words, ***"It does not compile"***. It is based
on ISODE 4.0 -- four major versions behind the 8.0 this tree forks -- and was
left as a place marker: "If nobody is interested it will be droped from future
releases." Nothing builds it, and all 17 `HULA` sites are inside it, one of
them the comment `/* billy, for HULA */`.

It is kept `[decided]`, on the grounds that connectionless OSI is squarely the
area Septet's sibling work occupies and a parallel implementation is worth
having to read, even a 4.0-era one that does not build. It is an archive to
mine, not a build option to switch on, and it should not be counted as a
feature in any status reporting. Note it took the easier road: UDP as the
network provider, rather than CLNP with TP4.

## A smaller finding: the markers are spelled inconsistently

The dead-code idiom is not four macros but at least seven. Alongside `lint`,
`notdef`, `notanymore` and `notyet` the built tree also tests `NOT_ANY_MORE`
(3 sites), `NOTANYMORE` (2) and `FIXME` (2). Any check that allowlists the
convention has to allowlist the spellings too, or normalise them first.
