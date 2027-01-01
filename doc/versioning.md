# Versioning

`[proposed]` Nothing here is settled. The recommendation is at the end.

## What is there now

An earlier draft of this section said the only version number in the tree was
`project(Septet VERSION 8.0.0)`, and that nothing else carried one. That was
wrong, and wrong in the direction that matters: ISODE has a version mechanism,
it is still running, and what it reports is 8.0.

**Eighteen modules carry checked-in `version.major` and `version.minor`
files**, every one of them reading 8.0. Six of those are stamped into the build
by `util/version.sh`, driven from `septet_version_stamp()` in
`cmake/SeptetLibrary.cmake`: `support` (as `isode`), `dsap`, `quipu`, `pepy`
(shared with `posy`), `pepsy` and `rosy`. The stamp is a C source file holding
one string, with the module's number, a build counter, the host and the date:

```c
char *pepyversion = "pepy 8.0 #1 (ctrl1) of Fri  1 Jan 16:12:52 GMT 2027";
```

And they are reported, in five different ways:

| Where | What |
| --- | --- |
| `pepy`, `posy`, `pepsy`, `rosy` | print the stamp to stderr on every run |
| `pepy`, `rosy` | embed it in generated code, as `pepyid` / `rosyid` |
| `imisc` | `using isode 8.0 ...` when an association comes up |
| `dish -version` | the ISODE, DSAP and DISH stamps together |
| `ros.quipu` | **publishes its stamp in the Directory**, `quipu/ds_init.c:113` |

The last one is the one that matters, and it is worth being precise about why,
because the obvious objection is a good one: **no DUA needs to know what
software a DSA is running, and X.500 does not ask it to.** The edition is
declared at bind -- `DirectoryBindArgument` carries
`versions [1] Versions DEFAULT {v1988}`, and `Versions ::= BIT STRING
{ v1988(0) }` in `dsap/x500as/das.py:211` -- and capability beyond the edition
is in the DIT, as `supportedApplicationContext` and object class. That is
exactly what `quipu_ctx_supported()` reads: DAP only, Internet context, QUIPU
context. `dish -version` prints the stamps for a person to read and does
nothing else with them.

QUIPU then sniffs the peer's implementation version anyway, and the sniff is
load-bearing. `quipu_version_7()` in `quipu/get_dsa_info.c` parses the
`version` attribute of the *other* DSA's entry, and its answer decides:

| Site | Decision |
| --- | --- |
| `shadow.c:74` | whether a master entry is shadowed to that DSA |
| `find_entry.c:112`, `:136` | whether to chain or look up through it |
| `ds_read.c:318` | whether a read needs a pseudo-DSA |

always paired with `quipu_ctx_supported() > 2`, so the standards-based test is
there and this is an extra "and is it a recent enough QUIPU" on top. Which is
historically reasonable -- QUIPU's replication predates X.525, so there was no
standard capability bit to ask for -- and it means the number in the stamp is
part of the interop surface rather than decoration.

The parse is crude: text up to the first space must be exactly `quipu`, and
`major * 10 + minor` must be at least 68. Run against the real function,
compiled out of `get_dsa_info.c`:

```
TRUE    quipu 6.8 #69 (trellis) of Thu Nov 15 ... 1990
TRUE    quipu 8.0 #1 (ctrl1) of Fri 1 Jan ... 2027
TRUE    quipu 2027.1 #1 (ctrl1) of Fri 1 Jan ... 2027
FALSE   quipu(septet) 8.0 #1 (ctrl1) of Fri 1 Jan ... 2027
FALSE   septet 2027.1 #1 (ctrl1) of Fri 1 Jan ... 2027
```

So the **number** is free to move, CalVer included, and the **name** is not.
Marking the fork in that stamp -- by renaming the module or by using
`version.sh`'s note field -- turns the peer test off with no error, no log
line and no symptom except a DSA that quietly stops being shadowed to. That
answers the question this file previously left open: leave it saying `quipu`.

**Decided, and wider than the name.** The stamp keeps ISODE's own string,
`quipu 8.0`, both halves of it. The name because the parse demands it; the
number because 8.0 is what this DSA's replication behaviour *is*, and an
upstream ISODE 8.0 peer is entitled to read the number and believe it.
Interoperating with upstream ISODE is the point of keeping QUIPU at all, and
that is bought with an honest stamp rather than a new one.

So this is the one version number in the tree deliberately **not** tied to
`VERSION`. `quipu/version.major` and `quipu/version.minor` stay at 8 and 0;
Septet's release number is what `-V` reports, and it has no business on the
wire. The number stays a lever held in reserve: if Septet ever changes the
non-standard replication, the stamp is where to say so, and a peer's
`major * 10 + minor >= 68` is the test that would read it.

`util/check-install.sh` now reads the stamp back out of the installed
`sbin/ros.quipu` -- with `tr` and `grep`, so it runs on the tier 2 guests too
-- and compares it against `quipu/version.major` and `quipu/version.minor`. A
rename or a drift onto the release number fails the check rather than quietly
taking the DSA out of other people's shadowing.

That check earned its keep immediately, and not for versioning. Run against a
`RelWithDebInfo` build it found that `ros.quipu` printed nothing at all for
`-V`, because it was dying with SIGSEGV on the first `calloc` in the process
-- the argv copy at `dsa.c:203`, before `main` reached anything. QUIPU's
`malloc.c` defines `malloc`, `free`, `realloc` and `calloc` for the whole
program, and gcc recognises "malloc, then zero the block" and rewrites it as a
call to `calloc`: inside `calloc` itself, which made it call itself until the
stack ran out. `call <calloc>` sat in its own disassembly. The transform needs
optimisation, so CI -- which configured `Debug` -- had never seen it, and the
DSA could not have started in any build a packager would ship. Not a
Debian-only accident either: gcc 12.5 on the NetBSD guest emits
`R_X86_64_PLT32 calloc` inside `calloc` at `-O2` just as gcc 14 does here, and
with the flags on both emit `malloc` and `memset`. Fixed by
compiling `malloc.c` with `-fno-builtin-malloc -fno-builtin-calloc
-fno-builtin-realloc -fno-builtin-free`, in cmake and in `quipu/Makefile`
(`$(NOBUILTIN)`, set in the platform files whose compiler does this); the
Linux CI job now configures `RelWithDebInfo`, with NetBSD left on `Debug` so
the matrix covers both. After the fix the DSA starts, reads its tables and
reaches its run loop.

Two things fell out of running it. The function edits the string in place and
puts it back, so a version string in read-only memory would crash it -- it is
always `strdup`ed today, at `ds_init.c:113` and `attribute.c:231`, so this is
a hazard rather than a bug. And nothing tests any of it; see issue #12.

What *was* true in that earlier draft: none of this is Septet's number, no
program took `-V`, the formats all differ, and the manual pages are dated
rather than numbered. `-V` is now answered by every program a person types,
from the `VERSION` file, in one format; the module stamps are untouched.

8.0 is also the one number Septet should not adopt as its own. It is ISODE's,
it marks a release made on 19 June 1992, and Isode Ltd is a going concern
selling X.400 and X.500 products today. "Septet 8.1" would read as a
continuation of somebody else's product line, which is the one thing this fork
has been careful not to imply.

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
on any ABI break. Per-library numbers can come later if any of these libraries
ever earns a stable ABI; none has yet.

### Three names, and only one of them is a promise

An earlier draft of this section said "SemVer for the libraries" and then gave
`libisode.so.0.2027.1` as the example, which reads as a library whose name
moves every release. It does not, and the distinction is worth setting out
because it is the whole of the answer:

| Name | Example | Who sees it |
| --- | --- | --- |
| soname | `libisode.so.0` | `ld.so`, and every binary already linked |
| real file | `libisode.so.0.2027.1` | whoever is looking at the disk |
| linker name | `libisode.so` | `-lisode` at build time, from the `-dev` package |

The soname is recorded in the library's `DT_SONAME` and copied into the
`DT_NEEDED` of everything linked against it. **Nothing records the real file
name.** It exists so that two builds can sit on a disk at once and so that a
stripped library found in ten years can still be identified; it binds nobody.
The Debian package name is derived from the soname as well, so that holds
still too: `libisode0`, release after release.

Checked rather than remembered, with a three-line library and a one-line
program:

```
$ readelf -d app | grep NEEDED
 0x0000000000000001 (NEEDED)    Shared library: [libisode.so.0]
```

Then `libisode.so.0.2027.1` was deleted, `libisode.so.0.2027.2` built in its
place with the same soname, and the symlink repointed. The program, not
relinked, still ran. So across `2027.1`, `2027.2` and `2028.1` an application
developer links `-lisode`, their binary asks for `libisode.so.0`, and their
dependency is `libisode0`. Three names that do not move while the ABI does not
break, which is the headache being asked about, and it is not there.

In cmake the whole thing is two properties -- `SOVERSION 0` and
`VERSION 0.2027.1` -- and it produces that file, that symlink and that linker
name.

### What the numbers do not protect

One real gap, and it is not one a version number closes. A program built
against a library that has just gained a function, run against an older
library with the same soname, fails at load:

```
./app2: symbol lookup error: ./app2: undefined symbol: answer2
```

The soname matched, because adding a symbol breaks nothing for anyone already
linked, so `ld.so` loaded it -- and then the symbol was not there. A minor
version in the file name would not have helped; nothing reads it. The two
things that do address it are a symbol version script upstream, and on the
distribution side a `debian/*.symbols` file recording the release each symbol
first appeared in, which is what makes `dpkg-shlibdeps` emit
`libisode0 (>= 2027.2)` for a program that uses one of the new ones. That is
the mechanism to reach for, whenever there is a shared library to point it at.

## One thing to do whichever way it goes

Put the number in a checked-in file that both build systems can read, not in a
generated header. Tier 2 and tier 3 build from hand-written makefiles with no
configure step and no generator: if the version lives only in
`CMakeLists.txt`, or only in a file cmake writes, a Plan 9 or Solaris build
cannot report it. A single-line file -- `VERSION`, read by cmake with
`file(STRINGS)` and by the legacy makefiles with `cat` -- keeps one source of
truth and keeps the tiers honest, the way `h/config.h` does for the build
options.

**Done**, both halves. `VERSION` holds one line, read by cmake with
`file(STRINGS)` and by `compat/Makefile` with a backquoted `cat` -- which needs
nothing of make itself, so APE's make and Sun's make are as happy as GNU's --
and compiled into `compat/tailor.c` beside the install paths, which are the
same kind of build-time constant. No new object file, so ISODE's module
manifest and `util/check-objs.py` still agree about what `libcompat.a` holds.

And every program a person types answers `-V`:

```
$ tsapd -V
tsapd: Septet unreleased (ISODE 8.0)
```

`unreleased` is the honest content until the scheme is settled, and it is one
line to change. The responders are left out on purpose: `tsapd` execs
`iso.ftam` and the rest with magic arguments, and nobody types them.

One scan in `tailor.c` rather than a case in each of twelve hand-rolled
parsers -- `switch (*++ap)` in one, a chain of `strcmp` in the next, and `vt`
reads the terminal modes before it looks at `argv` at all. It runs before
`isodetailor()`, so `-V` answers on a half-installed tree, which is when the
question usually comes up; and it stops at the first argument that is not an
option, so `imisc myhost -V` still asks that host for an operation called
`-V`, as it always did. `util/check-install.sh` checks all twelve agree, and
was tested by making one of them disagree.

## Recommendation

- The `VERSION` file and `-V` are built and in place; it holds `unreleased`,
  which is accurate and is one line to change.
- Release version `2027.1` when there is a release.
- `ISODE 8.0` stays as a separate, fixed lineage string; `-V` reports both.
- Debian version `2027.1-1`; no epoch, nothing carried over from 8.0.0.
- Defer the soname until shared libraries are actually built, then one major
  for all of Septet, bumped on any break -- `SOVERSION 0`, with the release in
  the file name behind it, which binds nobody.
- When there is a shared library, a `symbols` file rather than a minor
  version: added symbols are the gap a version number cannot close.
- Leave the per-module stamps at 8.0: they name the ISODE module a file came
  from, and carry their own counter, host and date. `-V` is where Septet's
  release belongs.
- **The DSA's stamp keeps ISODE's string, `quipu 8.0`.** It goes into the
  Directory where peers read it, and `quipu_version_7()` requires that exact
  word, and a number of at least 6.8, before it will shadow to, or chain
  through, another DSA. The name may not change; the number may, but does not,
  until the non-standard replication it describes does. Measured, not assumed
  -- see above. `util/check-install.sh` checks the installed binary still says
  it.
