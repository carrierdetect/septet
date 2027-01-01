# Septet: building and running

Septet is a maintained fork of ISODE, the 1992 OSI stack, plus the Quipu X.500
Directory System Agent. See [README.md](README.md) for what it is and is not,
[plan.md](plan.md) for where the work is going, and [CLAUDE.md](CLAUDE.md) for
the project brief and working rules. This file is the operational note: how the
build actually behaves, and what to run.

Most of what follows was inherited from Wildboar's `AGENTS.md` and verified
against this tree. It is hard-won and saves a lot of flailing.

## The build

There are two, and which one you want depends on what you are changing.

### cmake, for Linux and BSD

```shell
cmake -B build && cmake --build build
```

Out of tree, and it must be: the legacy makefiles build in place and cmake
refuses to share a directory with them. It generates `h/config.h` into
`build/h/`, and **refuses to configure if `h/config.h` exists in the source
tree**, because a quoted include from inside `h/` would find that one first.
If an earlier `./make` left one there, `rm h/config.h`.

This build has no `-k` and no closing message to misread: a failure is a
failure. It builds 14 libraries and 13 programs. Each module's source list
lives in its `CMakeLists.txt`; `cmake/Septet*.cmake` holds the shared parts,
each with a header saying what it is for.

After changing a source list, run `python3 util/check-objs.py
build/septet-objects.txt`. It compares every library against `CFILES` in the
module's `Makefile` and prints the corrected line when they differ -- the two
builds drifting apart is the failure mode phase 5 exists to prevent, and
neither build would notice it alone.

### ISODE's own makefiles, for everything else

Use the repo wrapper `./make`, not bare `make`. It always loads
`config/CONFIG.make`, which is generated and gitignored, as are `h/config.h`
and `support/*.local`. A working tree is set up by copying a platform's
fragments into place:

```shell
cp config/linux.h   h/config.h
cp config/linux.make config/CONFIG.make
cp config/*.local   support/
```

That third line is not optional and is not obvious: without it `support/all`
stops at `isoaliases`, because each run-time table begins with a `.local` file
that ISODE's generation procedure has the installer copy in by hand. The
cmake build takes the defaults from `config/` by itself.

**Only `./make everything` is a meaningful build.** Subdirectory builds usually
fail, because earlier libraries and generated headers are missing. After
changing `CONFIG.make`, run `./make clean` before rebuilding, or objects
compiled under the old fragment get reused.

`YACC = bison -y` and `LEX = lex` (flex provides `/usr/bin/lex`). The ASN.1
compiler directories `pepy/`, `pepsy/` and `rosy/` are the only ones that
reference `$(LEX)` and `$(YACC)`; a platform fragment that omits them breaks
there and nowhere else.

### `build succeeded` is not a build that succeeded

`./make everything` prints `build succeeded` and **exits 0 even when a source
file failed to compile**. Measured on a clean tree at the merge base:
`support/tsapd.c` failed, eleven of twelve `support/` binaries were produced,
and the build still reported success and returned 0.

So the exit status and the closing message are both worthless as a pass
signal. Grep the log for `error:`, or check that the artefacts you expected
exist. Any CI we add must do the same rather than trusting the return code.

### The strict fragment

`config/linux-dev.make` is a second Linux fragment carrying 69 `-Werror=`
flags, among them `strict-prototypes`, `missing-prototypes`,
`old-style-definition` and `old-style-declaration` — between them, most of the
language-dialect discipline [plan.md](plan.md) wants to enforce.

It does **not** complete a full build: `-Werror=sign-conversion` stops
hundreds of historic conversions, `compat/logger.c` among them.
`config/linux.make` is the fragment that produces a whole tree. Treat
`linux-dev.make` as a conformance probe to run over selected directories, not
as the default.

It also uses `-fdiagnostics-format=sarif-stderr`, which is GCC-only. If a
build dies immediately with `invalid value 'sarif-stderr'`, `cc` is Clang.

### Installing

`./make inst-everything` installs under
`/usr/local/{bin,sbin,etc/septet,lib,include/isode}`. It can exit non-zero at
the end because historic Unix `lint1` is not present; the Quipu, DISH and
`tsapd` binaries still install. `./make lint` and `lint-everything` are
unusable for the same reason.

## What to run

Quipu is the shipped product. It listens on TCP 17003 (ITOT) itself and does
**not** go through `tsapd`. Persistence is EDB files, not a SQL database. The
DSA entry in the EDB must match `mydsaname` in `quiputailor`.

| Goal | Command |
| --- | --- |
| Quipu + DISH smoke test (no install) | `./quipu-e2e.sh` (DSA on `QUIPU_E2E_PORT`, default 21703) |
| FTAM smoke test (no install) | `./ftam-e2e.sh` (needs `bwrap`; tsapd on `FTAM_E2E_PORT`, default 21704) |
| Installed DSA | `/usr/local/sbin/ros.quipu -t /usr/local/etc/septet/quiputailor` |
| DISH (DAP client) | `quipu/dish/xdish` or `/usr/local/bin/dish` |
| ASN.1 encodings | `pepy/pepytest < pepy/test/test1.pe` |
| Classic OSI stack test | install, start `tsapd`, then `./make test` (`isode-test.sh`) |

`cd pepy && ./make tests` is broader than `pepytest` and currently fails
compiling extra helpers such as `mpp`. `tsapd` (TCP 102) is needed only for
FTAM, VT, IMISC, `ftam-e2e.sh` and `isode-test.sh`.

### The three checks

None of these compile anything, all three are fast, and each catches a kind of
drift that no compiler and no test would report:

| Check | Catches |
| --- | --- |
| `python3 util/check-macros.py` | a build macro used or defined outside the declared vocabulary |
| `python3 util/check-objs.py build/septet-objects.txt` | a library's source list differing between cmake and the Makefile |
| `python3 util/check-notices.py` | a file that has lost the ISODE notice it was released with |

The last one is a licence condition rather than hygiene. ISODE 8.0's permission
is conditional on the notice being retained **in each module**, so a file that
loses it is a file we may no longer redistribute. It has happened once already:
see the checker's own docstring.

Two more need something built first, and CI runs both:

| Check | Catches |
| --- | --- |
| `python3 util/check-build.py build` | a target that has quietly stopped being built |
| `sh util/check-install.sh <prefix>` | an install that is incomplete, or complete and unusable |

The second compiles, links and runs `tests/install/consumer.c` against the
given prefix and then has the installed `pepsy` compile an ASN.1 module it has
never seen, because an inventory of files cannot tell whether a header can
actually be reached. It is shell rather than Python so that the NetBSD guest,
which has no python3, can run it too.

## Traps

`*.py` under `pepy/`, `vt/` and `dsap/` are PEPY ASN.1 compiler inputs, **not
Python**. There are 23 of them.

`.gitignore` ignores `[A-Z]*` at every level below the root, to keep the ~330
capital-initial files a build generates out of the way. New capital-initial
files in subdirectories are therefore skipped by `git add -A` in silence —
`cmake/FindFoo.cmake`, say. Check with `git check-ignore -v <path>` when a file
seems not to exist to git, and allowlist the directory when adding one.

Several header dependencies are not obvious, this being a codebase that long
relied on implicit declarations:

- `insque` or `remque` used → include `<search.h>`
- `xselect` used → include `"compat.h"`
- `ps_print` used → include `<string.h>`

## Licence

Every file carrying ISODE code must keep its notice block unaltered; see
[LICENSING.md](LICENSING.md) before moving code between files, and especially
before copying a file in from elsewhere.

Run `python3 util/check-notices.py` before any commit that moves or rewrites
source. It compares the working tree against the 1992 import and reports any
file that has lost its notice, which is the one defect here that no compiler
and no test will ever mention.

## Commits

Use `Assisted-by:` for agent attribution, **not** `Co-authored-by:`:

```
Assisted-by: Claude Opus 5 <noreply@anthropic.com>
```

GitHub treats `Co-authored-by:` as real co-authorship and adds the address to
the repository's contributor list and graph. That is wrong here: the project's
contributors are people, and an agent trailer inflates the record of who built
this. `Assisted-by:` is not a trailer GitHub interprets, so the attribution
stays in the message where it belongs and out of the statistics.

This was applied retroactively: the 52 commits on this project's own line were
rewritten in December 2026 to carry `Assisted-by:`, and the root commit's
author address was corrected from abopen.com to carrierdetect.com at the same
time. The rewrite was deliberately scoped to `main --not cc6b9466`, which is
exactly this project's commits and none of the imported history -- ISODE
arrived as a second root merged in rather than as an ancestor, so Wildboar's
353 commits keep their original hashes and, importantly, their 134 PGP
signatures. `filter-branch` cannot preserve a signature, so anything it
rewrites loses one; scope any future rewrite the same way and check with:

```shell
git rev-list <range> | while read -r c; do
  git cat-file commit "$c" | awk '/^$/{exit} /^gpgsig/{print c}' c="$c"
done
```

Do not put session URLs, local paths or scratch directory names in a commit
message. End the message at the `Assisted-by:` line.
