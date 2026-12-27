# Septet: building and running

Septet is a maintained fork of ISODE, the 1992 OSI stack, plus the Quipu X.500
Directory System Agent. See [README.md](README.md) for what it is and is not,
[plan.md](plan.md) for where the work is going, and [CLAUDE.md](CLAUDE.md) for
the project brief and working rules. This file is the operational note: how the
build actually behaves, and what to run.

Most of what follows was inherited from Wildboar's `AGENTS.md` and verified
against this tree. It is hard-won and saves a lot of flailing.

## The build

Use the repo wrapper `./make`, not bare `make`. It always loads
`config/CONFIG.make`, which is generated and gitignored, as are `h/config.h`
and `support/*.local`. A working tree is set up by copying a platform's
fragments into place:

```shell
cp config/linux.h   h/config.h
cp config/linux.make config/CONFIG.make
cp config/*.local   support/
```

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
`/usr/local/{bin,sbin,etc/isode,lib,include/isode}`. It can exit non-zero at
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
| Installed DSA | `/usr/local/sbin/ros.quipu -t /usr/local/etc/isode/quiputailor` |
| DISH (DAP client) | `quipu/dish/xdish` or `/usr/local/bin/dish` |
| ASN.1 encodings | `pepy/pepytest < pepy/test/test1.pe` |
| Classic OSI stack test | install, start `tsapd`, then `./make test` (`isode-test.sh`) |

`cd pepy && ./make tests` is broader than `pepytest` and currently fails
compiling extra helpers such as `mpp`. `tsapd` (TCP 102) is needed only for
FTAM, VT, IMISC, `ftam-e2e.sh` and `isode-test.sh`.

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
