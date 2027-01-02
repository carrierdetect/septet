# Where this is going

Three questions came up together on 2 January 2027, and they turn out to be
one question asked at three scales: where the seam between Septet and the
stack below it falls, what that stack is called and contains, and whether the
upper layers should eventually be re-derived from machine-readable ASN.1
rather than carried forward from 1992 hand transcriptions. None of the three
is settled here. What is settled is the evidence, and the two places where an
earlier answer of mine was wrong.

## 1. The seam, and a contradiction to retract

`doc/clns.md` concluded that the stack below Septet exposes the 4.4BSD
`AF_ISO` socket contract, that `tsap/ts2bsd.c` already consumes exactly that
contract and nothing else, and that the work of last session was to make that
provider compile so that **Septet needs no new transport code at all**. That
is the right conclusion and it is already implemented.

I then said, in conversation, that TP4 would live in Septet's `tsap/` as
another provider beside `ts2bsd.c`. That contradicts the above and is
withdrawn. It cannot be both: either TP4 is ours and sits behind the socket
contract, in which case `ts2bsd.c` is the only Septet-side code and it already
exists; or TP4 is a Septet provider, in which case the eight fixes of
`89ef7f65` were aimed at a file we intend to bypass.

**The seam is the transport service boundary, not the network service
boundary.** The stack below terminates at TP4 and answers
`socket(AF_ISO, SOCK_SEQPACKET, 0)`. Septet's side of it is `ts2bsd.c` and
`h/tp4.h`, both already in tree and now compiling. That also keeps the
property the whole design rests on: anything satisfying those 15 `netiso`
identifiers works, ours or NetBSD's or someone else's.

So the stack below owns layers 2 through 4: 802.2 LLC1, ISO 8473 and ISO
9542, and ISO 8073 class 4.

## 2. The name

`clns` is wrong now and gets wronger. It names a *service* -- the
connectionless network service -- while the repository implements *protocols*;
and once TP4 lands, a project named for a connectionless service will contain
a connection-mode transport. `clnsdump` is the one name in it that is exactly
right and should keep its name whatever happens to the tree around it.

**`quartet` does not survive the arithmetic**, which is the objection that
retired it: LLC1, CLNP/ES-IS and TP4 are three layers, not four. It works only
on the conventional reading that the lower layers are 1 through 4, with the
footnote that layer 1 and the MAC sublayer come from the host's NIC. A name
that needs a footnote about counting is not worth having.

| candidate | for | against |
| --- | --- | --- |
| `netiso` | accurate for network *and* transport; already the namespace we publish headers under (`include/netiso/`); historically the name for precisely this code | confusable with NetBSD's kernel directory, which is also its ancestry |
| `argo` | the actual lineage -- NetBSD's TP4/CLNP descends from the University of Wisconsin ARGO project, whose notice we already reproduce | collides hard with Argo CD and Argo Workflows in any search |
| `quartet` | reads as a sibling of Septet | counts a layer that is not there |
| keep `clns` | zero cost, zero churn | wrong twice over, and wrongest at the moment anyone new arrives |

**Settled, 2 January 2027: `netiso`** -- no arithmetic, already the name of
the header namespace, and true after TP4 lands. The tree was renamed and given
its own repository the same day, at `github.com/carrierdetect/netiso`, having
had no version control at all until then. It stays separate rather than being
absorbed, for the reasons in issue #14.

Three names were deliberately left alone. `clnsdump` is exactly right and
keeps its name. So does `include/clns/`, which accurately names the
connectionless network service codecs inside it, as distinct from
`include/netiso/`, which is the imported 4.4BSD contract. And the planned
daemon is still `clnsd` in that tree's documents; nothing is written behind
that name yet, so it stays open.

The rename cost what this section predicted it would: a pass over
`osimot/CLAUDE.md`, `PLAN.md`, `README.md` and `vendor/PROVENANCE.md` -- 37
references in all -- plus `~/osi/README.md` and this tree's
[clns.md](clns.md).

## 3. X.25 is not a sibling

It is a layer below, and it already has a slot in the contract we ship.
`tp_user.h:131` defines the network service a TP4 connection runs over as one
of `ISO_CLNS` (connectionless, 8473), `ISO_CONS` (connection-mode, X.25) and
`ISO_COSNS` (the connection-mode service over a connectionless subnet). X.25
is therefore a value of a selector the socket contract already carries, not a
second stack beside it.

Two distinct uses, one implementation:

1. **TP4 or TP0 over X.25 directly** -- the classic X.400 deployment. ISODE
   already has `tsap/ts2x25.c` for the TP0 case, consuming an X.25 socket API
   of its own. An X.25 implementation exposing CONS serves this without
   anything in between.
2. **CLNP over X.25 as a subnetwork** -- ISO 8473's SNDCF. Here X.25 occupies
   the same slot that 802.2-over-Ethernet occupies today, which is the per-OS
   data link dispatch the stack needs anyway (`AF_PACKET` on Linux, BPF on
   BSD, DLPI on Solaris 2, NIT on Solaris 1, `/net/etherN` on Plan 9).

So: a third repository, yes -- and it sits *under* the TP4/CLNP stack as well
as beside it, rather than alongside. This is the split Sun shipped, SunLink
X.25 being its own product with SunLink OSI riding on it, and the shape is the
same for the same reasons.

## 4. Re-deriving from ASN.1

The proposal is to use osimot's vendored ASN.1 and `osi-refs/` to re-derive
the protocol data types with a modern compiler, reading ISODE's C only for the
data model and the procedures -- with current Septet becoming the historical
implementation and the one that runs on vintage hardware.

### What the tree says about the present state

| | |
| --- | --- |
| 95 `.py` modules, 16,682 lines | hand transcriptions, not ITU text: `rosap/ros.py` says "lifted directly from ISO9072-2" |
| pepy's lexer and grammar | contain no `MACRO` token at all, so the macros were flattened by hand in 1992 |
| **1,369** `[[ ]]` annotations | bind published components onto hand-declared C structs: `[0] DistinguishedName [[p dba_dn]]` |
| 290 `%{ %}` prologues, 248 `<< >>` blocks | C implementation code living inside the modules |
| ~90k generated lines under `build/` | ~74k once the compilers' own yacc and lex output is subtracted |
| `quipu`: **0** `decode_*`/`encode_*` calls | the DSA does not use generated codecs at all |
| 54 syntaxes in `dsap/common/` | eight function pointers each: encode, decode, parse, print, copy, compare, free, approx |
| 815 `PE`/`pe_*` uses in application code | presentation-element trees reach all the way up |

Two readings follow. The first favours derivation: Septet's types have **no
audit trail** from published module to C, and pepy is a dead end for anything
after 1988 -- it cannot read MACRO notation, let alone the information object
classes that X.500(1993) onward is written in, and giving it a front end that
can is writing an ASN.1 compiler.

The second bounds the work: the codec is not the hard part. Those 1,369
annotations are the data model, one decision per field about where a protocol
component lands in the implementation, and a modern compiler generates its own
struct shapes, so every one of them is a decision to make again. Behind that
sit **244,746 lines** of hand-written procedure that derivation does nothing
for -- the protocol machines, the applications, `compat/` and `h/`, counting
neither the three compilers (33,069 lines of pepy, pepsy and rosy), nor the
contributed `others/` tree, nor anything generated -- and a directory whose
semantics -- matching rules, approximate match, the
parsing and printing of 54 syntaxes -- are prose in the 1988 texts and appear
in no ASN.1 anywhere.

Those annotations are also the cheapest asset in the tree: a greppable,
machine-readable record of ISODE's data model that can be mined rather than
archaeologised out of a quarter of a million lines of C.

### Titan is not the code generator

Recorded because it was nearly assumed. osimot's compiler of record is a
patched Eclipse Titan, and its ASN.1 front end exists to feed TTCN-3 test
suites: it emits C++ bound to Titan's own runtime -- its type hierarchy,
`TTCN_Buffer`, logging, verdicts. None of that is droppable into Septet, and
writing a C back end for a compiler that already needed eighteen patches just
to read the published text is a bad trade.

**What osimot gives a derivation effort is the source material and the audit
trail, not the generator.** 674 modules across 245 editions, vendored and
hash-pinned against an ITU that edits in place; the knowledge of which patches
the published text needs; and the `modules/` discipline -- provenance header
per module, deviations recorded, semantic check clean.

The generator is a separate choice, and osimot has already done that
evaluation: asn1c cannot read the published class-based modules, but
**handles hand-flattened ones fine**, and emits plain C. So the pipeline
composes rather than conflicts:

    published ITU module  ->  flattened by hand in osimot/modules/, with
                              provenance and deviations, checked by Titan
                          ->  asn1c  ->  C for Septet

Titan validates and pycrate cross-checks; asn1c ships. Two caveats, both
measured:

- **`osimot/modules/` currently holds no modules** -- only `README.md` and
  `DECISIONS.md`. The flattening stage is the human-judgement one (the X.511
  Annex A pass found 73 OCR defects and 14 defects in ITU's own printed text)
  and it has produced nothing yet. The pipeline's first stage is unbuilt.
- **asn1c's runtime is 108 files and ~17,300 lines of C**, assuming a hosted
  C99 environment: `<inttypes.h>`, `alloca`, `snprintf`, with per-OS blocks
  for Win32, VxWorks and Solaris but nothing for Plan 9. On tier 1 that is
  free. On Plan 9's APE and on Solaris 1 it is real work, quite possibly more
  than the generated codecs are worth.

### Which is the actual reason a 2.0 tree might exist

Not modernity. **Derived codecs and vintage targets pull in opposite
directions**, and that tension -- not the ASN.1 -- is what would eventually
force a split. A codec generator's runtime is written for hosted C99; Septet's
distinguishing property is that it builds on Plan 9 and Solaris 1. One tree
cannot have both without carrying two codec paths, which is its own kind of
expensive.

Two further things to weigh before declaring anything:

**The X.500 half has already been done, by the same people.** Meerkat DSA is a
maintained X.500 directory generated from ITU's 2019 modules by Wildboar's own
compiler, speaking DAP over ACSE, presentation and ITOT, MIT-licensed
(`osimot/PLAN.md` section 5 item 7, citing `libs/osi-net/src/lib/itot.ts`).
For X.500 specifically, a from-ASN.1 rewrite largely duplicates free existing
work. Where that ground is genuinely empty is **FTAM, VT, X.400 and the lower
layers** -- PP 6.0 is a resurrection of the old C rather than a rewrite, and
nobody has a generated FTAM or VT at all.

**"1.0 becomes historical" is how second systems kill their predecessors
before the successor runs.** Septet's one irreplaceable property is that it
builds on Plan 9 and Solaris 1. No derived-codec tree will have it.

### What to do instead of declaring a 2.0

Unbundle the three goals. Later editions, a modern language, and derivation
from machine-readable spec are separable, and only the third needs the ASN.1
work -- which is achievable inside the present tree.

Prove it on one layer. **ACSE is the candidate**: ~5k lines, already compiled
in osimot, and the TTCN-3 slice against `tsapd` already returns `pass` with an
AARE of `result := 0`, so there is a working oracle on both sides. The order
is: flatten ACSE-1 into `osimot/modules/` with its provenance header; run
asn1c over it; compare the generated encoder's output against pepsy's on the
AARQ the slice already produces, byte for byte; and only then consider
replacing `acsap`'s tables and seeing whether `imisc` and the FTAM round trip
still pass. That measures the real conversion ratio on a representative layer,
for the price of one layer rather than a tree. If it fights, that is the
answer and it cost one layer.
