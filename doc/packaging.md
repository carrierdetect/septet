# Packaging Septet

`[proposed]` The split below is a decision to take, not one taken. The service
files it refers to are in `packaging/` and are installed; no `debian/` or
`.spec` exists yet.

## What there is to divide

One `cmake --install` puts down, under the prefix:

| | |
| --- | --- |
| `lib/` | 22 static archives |
| `include/isode/` | 36 headers, plus `quipu/`, `pepsy/` and `pepy/` |
| `bin/` | 9 programs: 4 ASN.1 compilers, 5 user agents |
| `sbin/` | 14: two listeners, six `isod` names, the responders and gateways, the DSA |
| `etc/septet/` | 12 tailor files and tables |
| `share/man/` | 42 pages |
| `lib/systemd/system/` | 5 units, or `share/examples/rc.d/` on the BSDs |

**There is no runtime library package, and there cannot be one yet.** Every
archive is static: nothing is built with `-fPIC`, nothing carries an soname,
and ISODE's globals are everywhere. So the archives belong with the headers in
a `-dev` package, and a program from any other package has its copy already.
Shared libraries are a later decision with a real cost — an soname policy and
an ABI the fork would then have to keep.

## The split

| package | arch | contents | depends on |
| --- | --- | --- | --- |
| `septet-common` | all | `etc/septet/*` — the tailor files, the five tables, the OID tables; `man5`; `doc/running.md` | — |
| `septet` | any | `tsapd`, the six `isod` names, `isore`, `isoc`, `imisc`, `ros.imisc`; `septet-tsapd.service` | `septet-common` |
| `septet-iaed` | any | `iaed`, `septet-iaed.service` | `septet-common` |
| `septet-ftam` | any | `iso.ftam`, `ftam`, `isodocuments` | `septet-common`, `septet \| septet-iaed` |
| `septet-ftam-gateways` | any | `iso.ftam-ftp`, `in.ftpd-ftam`, the socket units | `septet-common`, `septet \| septet-iaed` |
| `septet-vt` | any | `iso.vt`, `vt` | `septet-common`, `septet \| septet-iaed` |
| `septet-dsa` | any | `ros.quipu`, `quiputailor`, `septet-quipu.service` | `septet-common` |
| `septet-dua` | any | `dish` | `septet-common` |
| `septet-dev` | any | the 22 archives, the headers, the four ASN.1 compilers, `man1` for them and `man3` | — |
| `septet-doc` | all | the nine manuals, 5.1 MB of PDF | — |

### Why `septet` is the listener and not a metapackage

`apt install septet` should leave a machine that speaks OSI transport and can
be shown to. That is `tsapd`, the tables it reads, and something to talk to it
with — which is why `imisc` and its responder are in there rather than in a
package of their own. They are ISODE's own end-to-end test service, and
`imisc 127.0.0.1 utctime` is the one command that exercises every layer.

`septet-common` exists because every program reads `isomacros` before it does
anything else. Without it they do not fail at the first connection, they fail
at startup with `internal error for community` — measured, in 6d.

### Why `septet-iaed` is co-installable with `septet`

The two listeners cannot **run** together: they bind the same transport
addresses. They can perfectly well be **installed** together, and making them
conflict in dpkg would mean an `apt remove` to try the other and another to go
back. The interlock belongs where the running happens, and it is there:
`Conflicts=` in each unit, and a `pgrep` check in each rc.d script.

Both should `Provides: septet-listener`, so a responder package can depend on
`septet-listener` without naming one. `septet-iaed` should `Recommends:
septet-dsa`, not depend on it — the DSA it reads may be another machine's.

### Why the responders are separate and small

`septet-ftam` and `septet-vt` install a binary each and nothing else. They
need no configuration: `isoservices`, shipped whole by `septet-common`,
already names `iso.ftam` at selector #259 and `iso.vt` at #260, so an entry
becomes live when its program appears and dead when it goes. No postinst edits
a table, which is a property of ISODE's design worth keeping rather than
something to work around.

The table names fifteen programs this tree does not build — `ros.cmip`,
`iso.z39-50`, `ros.osh`, `ros.rfa` and the rest, mostly from `others/`. A
connection asking for one of those fails by itself; nothing else is affected.

### What is not packaged

`snmp` (#2) and `lppd` (#10) are not built. `dased` is not built either, so
`ns_enable` in `isotailor` has nothing to talk to. `paradise/` and `others/`
are out of scope. The nine manual PDFs are ISODE's, and carry its licence like
everything else here, which is worth a second look before `septet-doc` is
uploaded anywhere.

## Which name goes where

Settled, and the rule the rest of the tree follows: **what an administrator
sees is named for the fork, and what a compiler sees is not.**

| Septet | ISODE |
| --- | --- |
| `/etc/septet/` | the files in it: `isotailor`, `isoservices`, `isoentities`, ... |
| `/var/log/septet/` | the files in it: `tsapd.log`, `tsap.log`, ... |
| `share/doc/septet/` | `include/isode/`, and every `#include <isode/psap.h>` |
| the package names | `libisode.a` and the other archives |

Renaming the second column would mean renaming the internals, and every
include line with them, for no gain to anyone. The first column is what
somebody has to type, look for in `/etc`, or read in a package list, and
"isode" there would be claiming a name this project does not own.

`/usr/local/etc/septet/` in the hand-built configs, to match. `config/mips.make`
and the other 1992 platform files keep ISODE's paths: they are museum pieces,
not tiers anybody builds.

## Things to settle before any of it is built

- **Version numbering.** `project(Septet VERSION 8.0.0)` in the top-level
  `CMakeLists.txt` is the only version number in the tree, and it is ISODE's,
  not Septet's. Nothing else carries one: no program takes `-V`, no library
  exports a version string, and the manual pages are dated rather than
  numbered -- an earlier draft of this file said every module reported 8.0,
  which is not so. That makes the number cheap to change and means the release
  number has to be invented rather than edited. Open; see
  [versioning.md](versioning.md).
- **`quiputailor` and `dsaptailor` are still ISODE's 1992 examples**, naming a
  DSA at UCL. `isotailor` has been dealt with -- it shipped set to `all` for
  every layer, pointed at the terminal, and is now a working default -- but the
  DSA's two are templates a site must edit, and as conffiles they would be
  wrong on the first boot and wrong again after every upgrade. `septet-dsa`
  should ship a `quiputailor` with a local `mydsaname` and `treedir`, with
  ISODE's originals under `share/doc/septet/examples/`.
- **The DSA's default password.** `docker/run.sh` seeds an entry whose
  password is `asdf`, in the clear in the script (#8). Nothing like that may
  reach a package.
