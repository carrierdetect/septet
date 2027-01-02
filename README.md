# Septet

A maintained fork of **ISODE**, the ISO Development Environment: an
implementation of the OSI upper layers — ACSE, ROSE, RTSE, the presentation and
session layers, the ASN.1 compilers `pepy` and `pepsy`, and the `quipu` X.500
directory.

Septet aims to be an ISODE that still works: built and packaged properly on
modern Linux and BSD, and still buildable on the platforms the suite was
originally written for.

It is meant for enthusiasts — retro networking projects, vintage hardware,
and preserving or experimenting with OSI as it was actually built. That
audience sets the priorities: making the suite build, run and interoperate
with period equipment matters here, and it is not the same thing as making it
a supported product.

## Not affiliated with Isode Ltd

Septet has no connection to **[Isode Ltd](https://www.isode.com/)** and is
neither endorsed nor supported by them. Isode Ltd is a commercial company
selling fully supported X.400 and X.500 products among others; it grew out of
the ISODE Consortium in 1996 and carries the name forward.

Septet is an unsupported fork of the 1992 public release, and that release is
where any shared ancestry ends — none of Isode Ltd's subsequent work is in
here. Anyone who needs supported, maintained OSI software, or anything
production depends on, should go to Isode Ltd rather than to this project.

## Why

ISODE 8.0, released on 19 June 1992, was the last public release. It is a large
and careful piece of work that implements standards still in use, and it has
been effectively unbuildable for a long time: it is pre-ANSI C, and the idioms
it leans on are ones modern compilers now reject as errors rather than warn
about.

Two revivals got it most of the way back. Francis ANDRE imported the tree in
2016 and reformatted it; Jonathan Wilbur carried it from 2022 to 2026 through
the conversion to prototypes and `stdarg.h`, and the result compiles cleanly
under gcc 14. Septet continues from there, and the full lineage — along with
the licensing position, the whereabouts of the manual, and why there was never
an ISODE 9.x — is in **[history.md](history.md)**.

## Status

**Early, but it builds, and CI watches it.** On Linux, cmake builds 14
libraries and 13 programs with no errors — everything ISODE's own `all` target
builds, including the three ASN.1 compilers and the transport daemon. Every
push and pull request rebuilds it from scratch, checks the artefacts are all
there, and decodes the ASN.1 test vectors. Packaging and an install target are
not done, so nothing here is installable yet, and no vintage platform is in CI
yet either.

- **[plan.md](plan.md)** — the tree layout, the build strategy for straddling
  modern and vintage platforms, and the order of work, with what each phase
  actually found.
- **[history.md](history.md)** — where the code comes from and what is known
  about its licensing.
- **[isonet.md](isonet.md)** — a review of the ISO/OSI networking sources this
  project started from, including the lower layers.
- **[doc/plan9.md](doc/plan9.md)** — building ISODE under Plan 9's APE, and
  the traps that turned up doing it.
- **[doc/ci.md](doc/ci.md)** — the proposed CI topology, and why the vintage
  platforms divide the way they do.
- **[doc/roadmap.md](doc/roadmap.md)** — where the seam with the stack below
  falls, where X.25 goes, and whether the upper layers should one day be
  re-derived from machine-readable ASN.1.

## Building

Modern Linux and BSD, out of tree:

```sh
cmake -B build
cmake --build build
```

Everything the compilers generate, `h/config.h` included, is written into the
build directory; the source tree stays clean and two build directories may
hold different options at once.

The vintage platforms do not run cmake — Plan 9 has no POSIX shell by
default — and keep ISODE's own makefiles instead:

```sh
cp config/plan9.h    h/config.h
cp config/plan9.make config/CONFIG.make
./make all
```

The two builds meet at `h/config.h` and at the object lists, and nowhere else.
`util/check-macros.py` holds the first to its declared vocabulary, and
`util/check-objs.py` compares the second against what cmake actually built.
Note that `./make all` reports success with files uncompiled, because
`CONFIG.make` passes `-k`; check its output, not its exit status.

## Platforms

Modern Linux and BSD are the primary targets and the only ones gated by CI,
with cmake, packaging and the test suite. Solaris, AIX and Plan 9 are kept
buildable through ISODE's existing per-platform configuration, which is what it
was designed for; they get the libraries and daemons, checked by hand. The
tiers and what each promises are set out in [plan.md](plan.md).

## Licence

ISODE is openly available but **is not in the public domain**, a point often
got wrong. It may be used, copied, modified and distributed without fee,
including commercially, provided the per-file notice is retained unaltered,
contributors' names are not used in publicity without permission, and all
contributors are held harmless. The terms are effectively BSD-3-Clause; they
come from the Preface to *The ISO Development Environment: User's Manual,
Volume 1*, and are reproduced in `LICENSE`. See [history.md](history.md) for
the provenance.

New code written for Septet is BSD-3-Clause.

## Credit

ISODE was principally the work of **Marshall T. Rose**, who architected and
wrote it and authored the manual.

**Steve Kille** was president of the ISODE Consortium and the architect of its
X.400 and X.500 components. He designed **QUIPU**, the X.500 directory, with
**Colin Robbins** as lead engineer — work done largely at University College
London, funded by the INCA project and deployed in the Paradise academic
directory pilot. Several of the specifications ISODE implements are his: the
network address representation in `compat/na2norm.c`, and the User Friendly
Naming proposal that `others/quipu/uips/doog` implements. He later founded
Isode Ltd, which is a separate matter from this project — see above.

**Julian Onions**, at the University of Nottingham, is named throughout the
source — the X.25 support, `others/tsbridge`, and the ASN.1 real-number
conversions in `psap/prim2real.c` and `psap/real2prim.c`. **John Pavel**
worked on the X.25 back-ends and **Damanjit Mahl** on QUIPU.

The institutions, as the licence records them, were The MITRE Corporation, The
Northrop Corporation, NYSERNet, Performance Systems International, University
College London, The University of Nottingham, X-Tel Services and The Wollongong
Group, with Northrop providing the initial sponsorship and DARPA and the Rome
Air Development Center funding part of the work.

The revivals Septet builds on are **Francis ANDRE**'s and **Jonathan M.
Wilbur**'s — see [history.md](history.md).
