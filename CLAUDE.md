# plan9-isonet: project brief

An attempt to put an ISO/OSI networking stack on Plan 9: CLNS and TP4
below, the ISODE application suite above. Period-correct 1980s networking
on an operating system that was, in part, a reaction against it.

No code exists. As of 24 December 2026 the project is one source review:
**[isonet.md](isonet.md)**, which is the substance and should be read
before anything else here. This file is the brief, not the detail.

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
  isonet.md. Nothing in this repo is **[decided]** yet — the review has been
  read but not ruled on.
- **[proposed]** Target Plan 9 4th edition / 9legacy, **not 9front** —
  carried over from the sibling erosynth project, where it is a decision.
  Nothing here has tested that choice, and the APE differences between the
  two are exactly where this project lives, so revisit it rather than
  inherit it blindly.
- **[proposed]** The lower layers go in **user space**, as a 9P file server
  presenting `/net/tp4` in the shape of `/net/tcp`, not as a kernel `Proto`
  under `devip`. The reasoning — `Conv` cannot hold an NSAP, CLNP is a peer
  of IP rather than a transport above it, and the ethernet device is
  equally reachable from user space — is in isonet.md.
- **[proposed]** `netiso` is a reference, not a port. Take the `tp.trans`
  state table and its `xebec` generator; rewrite the actions.
- **[proposed]** Nothing is ported before it has an interoperation peer.
  A stack with no second party proves nothing.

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

The trees read for isonet.md were fetched to a session scratchpad, which
does not survive a reboot. Durable copies worth keeping:

- ISODE 8.0, base plus five patches, 3.6 MB, from UCL's OSIMIS page —
  **[check]** whether a copy has been put in `~/Home/Computers/OSI/`
  alongside the existing ISODE Ltd material.
- Plan 9 4th edition and NetBSD `netbsd-6` are both still on GitHub, so
  they need no local copy. URLs in isonet.md.
