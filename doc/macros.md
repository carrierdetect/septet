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

| Category | Macros | Sites | Belongs in the vocabulary? |
| --- | --- | --- | --- |
| Dead-code markers | 4 | 195 | No -- these disable code |
| Vendor compiler predefines | 69 | 136 | No -- the compiler supplies them |
| System header probes | 28 | 71 | No -- the system headers supply them |
| Orphan build options | 190 | 475 | **This is the problem** |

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
