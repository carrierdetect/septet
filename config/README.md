# config — Per-platform build skeletons

This directory is not a library. It holds the Makefile fragment and C header
that describe the host OS, compiler flags, and install paths. The generation
procedure is `isode-gen(8)` (`doc/isode-gen.8.md`).

Before building, the usual Linux setup is:

```shell
cp config/linux.h h/config.h
cp config/linux.make config/CONFIG.make
cp config/*.local support/
```

`CONFIG.make` is what every subdirectory Makefile includes (via the `./make`
wrapper). `h/config.h` is what C sources include.

## Files

| Pattern | Role |
| --- | --- |
| `*.h` | C `#define`s for the OS and network stacks (`linux.h`, `sunos4.h`, `sys54.h`, …) |
| `*.make` | Make variables: `CC`, `OPTIONS`, install dirs, `YACC`, `LEX` |
| `linux-dev.make` | Development fragment: stricter `-Werror=…` and GCC SARIF diagnostics |
| `*.local` | Site overlays copied into `support/` (`aliases.local`, `services.local`, `entities.local`, `macros.local`, `objects.local`) |
| `OPTIONS` | Catalogue of compile-time `#define`s (`BSD42`, `TCP`, `X25`, `TP4`, …) |

## Conventions

- All install directories in the `.make` file must be absolute and end with `/`.
- After changing `CONFIG.make`, run `./make clean` before rebuilding so objects
  compiled under a different fragment are not reused.
- `linux.make` is the fragment that currently produces a full `everything` tree.
  `linux-dev.make` is stricter and does not complete under
  `-Werror=sign-conversion`.

## A/UX, and what it costs on Windows

`aux.h` and `aux.make` describe A/UX 1.1, Apple's System V for the 68k
Macintosh, contributed to ISODE by Julian Onions of Nottingham University. They
are kept for the same reason as the other vintage fragments: nobody here runs
A/UX, but someone in the retro-computing community may want to.

The cost is that this repository cannot be checked out with native Git for
Windows. Win32 path parsing still reserves the MS-DOS device names — `CON`,
`PRN`, `AUX`, `NUL`, `COM1`–`COM9`, `LPT1`–`LPT9` — matching on the stem before
the first dot, in any directory, so `config/aux.h` names a character device
rather than a file. Checkout fails on those two paths, and `git status` reports
them deleted ever after. This is the Win32 path layer rather than NTFS: a
`\\?\`-prefixed path bypasses it, and WSL on ext4 is unaffected.

Windows is not a Septet target, so this is accepted rather than worked around.
Anyone needing a tree on Windows can clone under WSL, or use `git clone
--no-checkout` with a sparse-checkout that excludes `config/aux.*`. These two
are the only reserved names in the tree; no tracked path collides on case or
uses a character Windows forbids.
