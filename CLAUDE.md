# Septet: project brief

A maintained fork of ISODE 8, the OSI upper-layer suite: modern Linux and
BSD first, properly built and packaged, with the vintage platforms the suite
was written for kept buildable. **[README.md](README.md)** says what it is,
**[plan.md](plan.md)** holds the tree layout and the order of work, and
**[history.md](history.md)** records where the code comes from.

Below the application suite sit the OSI lower layers — CLNS, ES-IS and TP4 —
which remain an aim of the wider ISO/OSI work here and are still unwritten.
ISODE needs none of them in order to run, which is the point set out under
"The one thing to understand first" below and is worth understanding early.

The project reached this point sideways. It began as an experiment in
building ISODE on Plan 9, which went further than expected: as of 27 December
2026 fifteen modules build under APE on Plan 9 4e and `xtsapd` answers an ISO
8073 class 0 connection request with a Connection Confirm over RFC 1006 —
from a probe written here from the standards, not a third-party peer, so it
is not yet interoperation. That work lives in `port/` and was its own reward.
It is not what Septet is for: a maintained ISODE was always the real aim, and
Plan 9 is one vintage target among several rather than the point of the
exercise.

**[isonet.md](isonet.md)** is the source review the project started from and
remains the substance on the lower layers. This file is the brief, not the
detail.

## Status markers

Used in this repo and in isonet.md. They differ from the hardware-oriented
set in the sibling erosynth project — here the evidence is source, not a
bench.

- **[decided]** the owner's choice
- **[proposed]** suggested in discussion, open to change
- **[seen]** read in the source named, cited by file and line
- **[estimate]** rough figure, not measured
- **[check]** must be confirmed by building or running it
- **[std]** from the standards or from memory, not checked against a source

Treat every **[check]** and **[estimate]** as unproven. Update the file
where a claim is settled, and move it to **[seen]** only with a citation.

## The one thing to understand first

The project is two nearly independent halves that meet at a single file.

ISODE 8.0 **has no TP4 of its own** — its own COVER-LETTER lists "TP0 on
top of TCP, X.25 and CONS; TP4 for SunLink OSI" [seen]. It binds to a host
stack through `tsap/ts2bsd.c`, which is written against the very NetBSD
code in question: `socket(AF_ISO, SOCK_SEQPACKET, 0)`, `struct
sockaddr_iso`, `<netiso/tp_user.h>` [seen].

So:

- **Upper layers** (session, presentation, ACSE, ROS, RTS, FTAM, VT,
  quipu) run over plain TCP via `ts2tcp.c` and RFC 1006. They need no OSI
  network layer at all.
- **Lower layers** (CLNP, ES-IS, TP4) are a separate build that nothing in
  ISODE depends on until the last step.

Work them in that order. The first gives something that runs; the second
is where the months go.

## Direction

- **[proposed]** The two halves are sequenced ISODE-first. See the order in
  isonet.md. The target below is ruled on; everything else here is still a
  recommendation, not a choice.
- **[decided]** Target Plan 9 4th edition / 9legacy, **not 9front**. Ruled
  on 24 December 2026; it is no longer inherited from erosynth and is not
  to be revisited. This fixes which APE is the critical path, and so which
  `select` open question 1 is about: 4e's, at `ape/lib/ap/plan9/_buf.c:265`,
  with the write-readiness fiction. 9front's APE needs no comparison.
- **[proposed]** The lower layers go in **user space**, as a 9P file server
  presenting `/net/tp4` in the shape of `/net/tcp`, not as a kernel `Proto`
  under `devip`. The reasoning — `Conv` cannot hold an NSAP, CLNP is a peer
  of IP rather than a transport above it, and the ethernet device is
  equally reachable from user space — is in isonet.md.
- **[proposed]** `netiso` is a reference, not a port. Take the `tp.trans`
  state table and its `xebec` generator; rewrite the actions.
- **[proposed]** Nothing is ported before it has a **third-party**
  interoperation peer. A stack with no second party proves nothing, and a
  second party of one's own proves only that one agrees with oneself.

## Open questions, in order of how much they would change the plan

1. **[check]** Does APE's `select` survive ISODE's use of it? Write fds are
   always reported ready (`_buf.c:265`), and a dozen files call `select()`
   directly rather than through ISODE's own `xselect()` wrapper. This is
   the first thing that could sink track 1.
2. **[check]** Does a NetBSD 6 kernel with `options ISO` still configure and
   build? Without it there is no peer, and the lower-layer work cannot be
   tested at all.
3. **[check]** What does a `compat`-and-`h`-only build of ISODE under APE
   turn up beyond `select` and `varargs.h`? Cheapest useful experiment in
   the project.
4. **[check]** Whether the `tp.trans` skeleton really survives separation
   from its BSD actions, or whether the actions have leaked into the
   predicates.

## Working rules

- Cite source claims by file and line. An uncited claim about Plan 9,
  netiso or ISODE is a **[check]**, not a fact.
- Quote 4th edition / 9legacy source, not 9front, unless the proposed
  target changes. They differ in APE, which is the critical path.
- Keep the back end swappable: simulated, then loopback, then real
  ethernet. Same discipline as erosynth's link back ends.
- Put a timeout on every link read and write.
- The file tree is the interface. A protocol that cannot be driven from
  `/net/<proto>/N/{ctl,data}` by an existing Plan 9 program has been
  implemented in the wrong shape.
- ISODE 8.0 is "not proprietary, but not in the public domain" with a hold
  harmless clause, and its per-file notices point at a User's Manual
  preface that is not in the tarball [seen]. Note this before anything is
  published or redistributed.

## Relationship to erosynth

The sibling project `../erosynth` is a transputer synthesiser hosted by a
Plan 9 PC, using 9P over TCP. It does **not** depend on this work and gains
nothing from CLNS. The two share a host platform, a taste in vintage
hardware, and the principle that the file tree is the fixed interface.
Keep the repositories separate.

## Sources on disk

Materials live **beside the checkout, never inside it**. The parent
directory holds the subject's repositories, one cache and one scratch area:

```
<parent>/
  septet/         this repo
  clns/           a Linux CLNP/ES-IS codec of the owner's — see below
  osi-refs/       third-party material; disposable, re-fetchable
    specs/          ITU X-series, NIST/OIW agreements, the OSI RFCs
    vendor/         Solstice, VSI OSAK, Wireshark ASN.1
    isode-8.0/      Kampbell's ISODE 8.0 **ported to modern Linux** -- not pristine
    osimis/         ISODE 8.0.5 (8.0 + 5 patch sets) and OSIMIS 4.0.12
    netiso-netbsd/  netbsd-6 sys/netiso at 0bcaaa35c4b0
    plan9-4e/       0intro mirror checkout
  vm/             qcow2 images; disposable
```

Refer to it as `../osi-refs/`, relative to this checkout, not by absolute
path: the parent is `~/osi` on ctrl1 and something else on the laptop, and
the relative path holds on both. The name and the subdirectory names are
not ours to choose — clns's README and `doc/` cite `../osi-refs/specs`,
`../osi-refs/netiso-netbsd` and `../osi-refs/isode-8.0` **[seen]**, so
renaming the tree falsifies its documentation. Nothing in `osi-refs/` is
versioned here, and nothing in it is irreplaceable except `fetch-refs.sh`
and the `INDEX.md` files that catalogue it, which belong in a repository.

Two ISODE trees, not one, and the difference matters for track 1.
`isode-8.0/` is **not** pristine 8.0, despite what this file said until
2026-12-29: `fetch-refs.sh` clones `github.com/Kampbell/isode-8.0` at its
modern tip, and its own comment says "ported to modern Linux". Measured
against the verified 1992 import, **923 of its 931 `.c` files and 76 of its
79 headers differ** `[seen]`. It is a useful tree -- it is the upstream our
own import came from -- but it is a *ported* one, and diffing anything
against it attributes the port's changes to whatever else is being compared.
That mistake was made once already, and it made the 8.0.5 patches look 87%
cosmetic when they are not.

**For a pristine baseline use `git show e58b99dc:<path>`**, this repository's
own import, confirmed 1992 by its K&R `void asprintf (), _asprintf ();` where
Kampbell's tree has `#include <stdarg.h>` and `isosprintf` prototypes. The
`isode-8.tar.gz` member inside `osimis/isode-8.0.5.tar` is the other clean
copy.

`osimis/` is 8.0.5, that plus the five UCL patch archives, which
clns's `doc/vendor-implementations.md` establishes are **overwhelmingly
portability work** — Linux and Solaris config, flex/bison, gcc 4 fallout —
with small fixes in `tsap/tp0ts.c` and `tsap/tsaprovider.c`, and nothing
touching `ts2bsd.c` **[seen]**. So **build from 8.0.5 and cite 8.0**: the
patches add the newest `config/<platform>.{h,make}` pairs in existence,
which are the closest available template for the `plan9` pair this project
has to write. **[seen]** They do convert K&R definitions to prototypes, but
**only the variadic ones**, and that is the answer this check wanted: the
conversion is confined to what `varargs.h` → `stdarg.h` forces, because a
variadic function cannot be defined K&R-style under stdarg. `tsaplose` goes
from `(va_alist) va_dcl` to `(struct TSAPdisconnect* td, ...)`; ordinary K&R
definitions in the same files are left untouched. So 8.0.5 does **not** cut
the wrong way for Plan 9, and `8c -B` keeps what it wants.

Plan 9 4th edition and NetBSD `netbsd-6` are both still on GitHub. URLs in
isonet.md.

## clns: a codec and a decoder, not a stack

`../clns` is the owner's own OSI work for Linux userspace, begun August
2026 with the same end in view as this project — ISODE 8.0 built
`-DBSD_TP4` over native CLNS instead of TP0 over TCP. Read its
`doc/HANDOVER.md` first, then `doc/architecture.md` and
`doc/profile-agreements.md`. **Its scope is much narrower than its name
suggests, and narrower than this brief first assumed.**

What is there, 2,589 lines of C in all **[seen]**:

- IEEE 802.3 / 802.2 LLC1 on `AF_PACKET`, SAP 0xFE, both group addresses
  joined, frames trimmed by the 802.3 length field.
- An ISO 8473 header codec — fixed part, addresses, segmentation part,
  options, Fletcher checksum.
- An ISO 9542 codec — ESH, ISH, Redirect and options.
- `clnsdump`, a decoder for everything on SAP 0xFE that can also emit
  periodic End System Hellos.

What is **not** there, by its own README **[seen]**: the CLNP forwarding
engine, segmentation, the SNPA adjacency cache, TP4, and the `AF_ISO`
socket shim. So there is no transport at all and no network-layer
endpoint — it announces itself and decodes what comes back.

It builds and passes on ctrl1: `make clean && make check` gives 211 checks,
0 failures under gcc 14.2, 24 December 2026 **[seen]**. But every one of
those checks has this code on both sides, and **it has been tested against
no other implementation**. Its own HANDOVER.md makes the point before this
brief did — testing TP4 against OpenVMS/OSAK "beats two instances of our
own code agreeing with each other" **[seen, `doc/HANDOVER.md`]**.

So its usefulness here is real but bounded, and it is **not** an
interoperation peer in any sense this project needs:

- **`clnsdump` is a decoder for the wire**, and on ctrl1 it is the only
  one — there is no tshark or wireshark on this host **[seen]**. That
  makes it the instrument for bringing up a Plan 9 `/net/clnp`, which is
  worth more than a peer would be at that stage: it says what went out.
- **The codecs are a second reading of the PDU formats**, useful to
  compare against when the Plan 9 encoder disagrees with a capture.
- **`doc/profile-agreements.md`** digests the NIST/OIW agreements, which
  is portable knowledge and the expensive part to re-derive.
- **`NOTICE`** gives a file-by-file account of what each file takes from
  netiso. That is the model to copy here, not just the licence text.

Three things it cannot do: answer a CLNP packet, complete a TP4
connection, or tell anyone whether either stack is right about the wire.
A third-party peer is still owed. Candidates, none verified:

- **[check]** VSI OSAK V3.1-2, which still ships with OpenVMS x86-64
  V9.2-3 — a current TP4/CLNP implementation under a community licence.
  The only candidate that covers TP4 end to end, and clns's own pick.
- **[check]** NetBSD 6 with `options ISO`. See open question 2.
- **[check]** the lab's Cisco 2522a (10.1.1.66, IOS 12.2(32) C2500-JS-L).
  The enterprise feature set should carry ISO CLNS and ES-IS; one command
  settles it, `cisco run 2522a 'show clns'`. The box was powered off on
  24 December 2026 **[seen]**, and its console is not cabled, so do not
  write startup-config. CLNP and ES-IS only — IOS is not a TP4 endpoint.

If code is written here, match clns's licensing: BSD-3-Clause, an SPDX
header per file, `Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>`
— the carrierdetect.com address, not the one in git config — and the full
Regents/IBM/Wisconsin notices on any file taking from netiso, with the
per-file account `NOTICE` sets the pattern for.

As copied to ctrl1 the tree carries **no `.git`** **[seen]**, so there is
no history here and this copy is not the place to change it.
