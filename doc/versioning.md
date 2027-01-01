# Versioning

`[proposed]` Nothing here is settled. The recommendation is at the end.

## What is there now

One number, in one place: `project(Septet VERSION 8.0.0)` in the top-level
`CMakeLists.txt`. Nothing else in the tree carries a version at all -- no
program takes `-V`, no library exports a version string, and the manual pages
are dated rather than numbered. So the number is cheap to change, and the
release number has to be invented rather than edited.

8.0.0 is also the one number Septet should not keep. It is ISODE's, it marks
a release made on 19 June 1992, and Isode Ltd is a going concern selling X.400
and X.500 products today. "Septet 8.1" would read as a continuation of
somebody else's product line, which is the one thing this fork has been
careful not to imply.

## Two numbers, two questions

The thing that makes this look harder than it is, is trying to get one number
to answer both questions:

| Question | Asked by | Answered by |
| --- | --- | --- |
| How old is this, and is mine older? | a person, a package manager | the release version |
| Will the program I linked last year still run? | `ld.so` | the soname |

These are independent. A release can be a year newer and break nothing; a
single afternoon's change to one struct can break every program linked against
the library. A calendar answers the first honestly and says nothing useful
about the second, which is not a flaw in CalVer -- it is the soname's job.

So: **CalVer for releases, soname for the libraries.** Not a compromise
between the two schemes, which is how it can look, but each answering the
question it is for.

## CalVer, and the rewrite worry

`YYYY.N`, and `YYYY.N.P` for a fix to a release: `2027.1`, `2027.2`,
`2027.2.1`. No zero padding -- cmake parses `2027.01` as minor 1, and dpkg and
rpm both compare `01` and `1` as equal, so the padding buys an inconsistency
and nothing else. Checked rather than remembered:
`dpkg --compare-versions 2027.01 eq 2027.1` is true, and so is
`2027.1 gt 8.0.0`. With no Septet release ever made, version comparison starts
clean: no Debian epoch is needed, and `2027.1` sorts after `8.0.0` anyway.

The worry that CalVer leaves nowhere to signal a major rewrite is real but
misplaced: nothing signals a rewrite *in a number* either. Python 3 and Perl 6
were announced, argued about for years and shipped behind a name, and the
major digit only recorded a decision people already knew about. A rewrite of
Septet gets release notes, a branch, probably a second name -- and the
libraries get a soname bump, which is the part that actually protects anyone.

What the calendar does give, for this project specifically, is the thing a
retro-networking user actually wants to know: 2027.1 says when this was built,
which is the question you ask of a tree whose protocol behaviour is frozen in
1992. The implementation's lineage stays visible separately -- see below.

## Shared libraries, when they come

There are none today: 22 static archives, nothing built `-fPIC`, no soname
anywhere. When that changes, two things about this particular codebase should
shape the answer.

**The ABI is far more fragile than an API version suggests.** The headers
expose structures that callers allocate themselves (`struct TSAPaddr`,
`PSAPaddr`, `PE` and the rest), and the libraries carry global variables that
programs link against directly. Adding a field to a struct, or reordering one,
breaks every program compiled against the old header. In practice almost any
change to the interesting parts is a break.

**The archives are not independent.** They share internals freely --
`libisode.a` is assembled out of the others, and `libpsap2lpp.a` exists
because one of them had to be rebuilt differently. Tracking ABI per archive
would mean 22 numbers that move together in all but name.

So: one soname major shared across every Septet library, starting at 0, bumped
on any ABI break, with the release version as the minor. `libisode.so.0`,
`libisode.so.0.2027.1`. That is SemVer's question answered by the soname and
CalVer's answered by the file name behind it, and it is what the
`libfoo0`/`libfoo0-dev` split in Debian expects. Per-library numbers can come
later if any of these libraries ever earns a stable ABI; none has yet.

## One thing to do whichever way it goes

Put the number in a checked-in file that both build systems can read, not in a
generated header. Tier 2 and tier 3 build from hand-written makefiles with no
configure step and no generator: if the version lives only in
`CMakeLists.txt`, or only in a file cmake writes, a Plan 9 or Solaris build
cannot report it. A single-line file -- `VERSION`, read by cmake with
`file(STRINGS)` and by the legacy makefiles with `cat` -- keeps one source of
truth and keeps the tiers honest, the way `h/config.h` does for the build
options.

And give the programs a way to say what they are. `tsapd -V` reporting
`Septet 2027.1 (ISODE 8.0)` would be worth having the first time somebody
files an interop report, and it keeps ISODE's number where it belongs: as the
statement of which protocol implementation this is, not as Septet's release.

## Recommendation

- Release version `2027.1`, in a checked-in `VERSION` file.
- Keep `ISODE 8.0` as a separate, fixed lineage string; report both from `-V`.
- Debian version `2027.1-1`; no epoch, nothing carried over from 8.0.0.
- Defer the soname until shared libraries are actually built, then one major
  for all of Septet, bumped on any break.
