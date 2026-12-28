# Licensing

The short version: ISODE may be used, modified and redistributed, including
commercially, provided the per-file notice stays in every module, contributors'
names are not used in publicity, and everyone is held harmless. New Septet code
is BSD-3-Clause. Neither of those is legal advice.

## Where the terms come from

ISODE's per-file notice says only that use is "subject to the restrictions of a
license agreement" and refers the reader to "the Preface in the User's Manual".
That manual was absent from every circulating tarball for years, which is why
the position was unclear for so long.

It is present here. `doc/volume1.pdf` — *The ISO Development Environment:
User's Manual, Volume 1: Application Services* — holds the Preface, and
[`LICENSE`](LICENSE) is its text, transcribed into Markdown by Jonathan M.
Wilbur, who notes the formatting change and a corrected typo in the file
itself.

## What it requires

Three conditions, of which only the first takes any real work:

1. **The notice, and the reference to it, must be retained unaltered in each
   software module.**
2. Contributors' names may not be used in advertising or publicity without
   written permission.
3. All contributors are held harmless; everything is supplied as-is, with
   warranties disclaimed.

The terms are effectively BSD-3-Clause. Wilbur's own view, recorded in
`LICENSE`, is that they are "basically identical to the MIT license"; the
non-endorsement clause makes BSD-3 the closer comparison. He is not a lawyer
and neither is the author of this file.

## ISODE is not public domain

This is the most commonly repeated error about it. Wikipedia has said so, and
the Kampbell repository's own description says so, but the licence text is
explicit: "The ISODE is openly available but is NOT in the public domain."
Treat it as permissively licensed, not unowned.

## The notice restoration

Condition 1 above had stopped being met. Pristine ISODE 8.0 carries the notice
in **1,184 files**. By the time Septet forked, Wildboar's tree carried it in
**one**, the blocks having been removed on 2026-08-11 in a commit titled
`clean up comments` — plainly inadvertent, since the same author transcribed
the licence into `LICENSE` by hand.

Phase 1 of [plan.md](plan.md) restored them. **1,166 files** were repaired: the
1,184 less 18 whose paths no longer exist in this tree. Each file's own block
was copied verbatim from its pristine counterpart rather than synthesised from
a template, so that the notice is genuinely unaltered and carries the right
comment syntax for the file — `/* */`, `#`, or `--` for the ASN.1 sources. The
change is a pure insertion: no line of the tree was removed.

The 18 absent paths break down as: eight generated lexers and parsers that
`extract.sh` regenerates from `*.gnrc` templates, two generated headers, the
A/UX and `template/` modules that upstream removed, and
`config/solaris.{h,h.ucb,make}`. That last group matters — phase 2 restores
those three files from 8.0.5, and they must be brought in **with** their notice
blocks intact rather than copied bare.

## New code in Septet

New files are **BSD-3-Clause**, carrying an SPDX header:

```c
/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com> */
```

Any file deriving from 4.4BSD's `netiso` carries the full Regents of the
University of California, IBM and University of Wisconsin notices in addition.

### The boundary, for contributors

- **Touching an inherited ISODE file**: leave its `NOTICE` block exactly as it
  is. Do not reformat it, do not move it, do not replace it with an SPDX line.
  Adding your own copyright line below it is fine; removing theirs is not.
- **Adding a wholly new file**: use the SPDX header above. It needs no ISODE
  notice, because it is not an ISODE module.
- **Splitting an inherited file**: both halves keep the notice.
- **A new file that embeds inherited text**: carry both. `h/config.h.in` is the
  first of these -- the file is new, but most of its descriptions are Rose's,
  taken from `config/OPTIONS`. It carries the SPDX header for the structure and
  the ISODE notice for the substance, and says so at the top. The second bullet
  above is about a file that is genuinely new throughout; it is not a licence
  to copy prose out of an ISODE module and call the result original.

A CI check should enforce the first rule once phase 5's pipeline exists, since
the whole problem this section documents arose from a single well-meant
cleanup commit.

## No connection to Isode Ltd

Septet is not affiliated with, endorsed by or supported by
[Isode Ltd](https://www.isode.com/), which grew out of the ISODE Consortium,
carries the name forward and sells fully supported X.400 and X.500 products.
The shared ancestry stops at the 1992 public release; none of their subsequent
work is here. See [README.md](README.md) and [history.md](history.md).
