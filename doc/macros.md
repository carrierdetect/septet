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

**Orphan build options** are the live issue: 190 macros across 475 sites that
no config header, no make fragment and no documentation sets. The largest are
`NO_STATS` (40 files), `TURBO_DISK` (25), `HULA` (17), `BRIDGE` (16),
`ULTRIX_X25_DEMSA` (16), `MGMT` (12), `CAMTEC_CCL` (11), `ISOCONN` (11),
`QUIPU_CONSOLE` (10), `ULTRIX_X25` (10). The only way to turn any of them on is
to hand-edit `CFLAGS`, and nothing records that they exist or what they do.

This is the surface a closed vocabulary has to account for. Each one is a
feature that was built, is still compiled around, and cannot currently be
reached.

## Consequences for `h/config.h.in`

1. The vocabulary is the 49 boolean macros plus `ANON` and `TSDU_COPY_LIMIT`,
   documented one by one.
2. The four categories above are allowlisted in the CI check rather than
   admitted to the vocabulary, each for a different reason, and the check must
   distinguish them: a new vendor predefine is a portability bug, a new orphan
   option is an undocumented feature, and a new dead-code marker is fine.
3. `SOLARIS`, `FEDORA`, `TSBRIDGE` and `aiws` are either wired up or removed.
   Leaving a platform macro defined but unread is worse than not defining it.
4. The 190 orphan options need a decision that is not purely mechanical: each
   is a feature to document and expose, or dead code to excise. That is a
   separate body of work from the contract itself and should not block it.
