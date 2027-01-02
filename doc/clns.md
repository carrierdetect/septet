# CLNS under Septet

Septet speaks TP0 over TCP (RFC 1006) because that is what ISODE 8.0 shipped
with a free stack under it. The OSI stack it was written for -- TP4 over
CLNP over 802.2 -- is in the tree too, as a transport provider that has never
been compiled in this fork: `tsap/ts2bsd.c`, "TPM: 4.4BSD OSI TP4 interface",
built with `-DBSD_TP4`.

`netiso` is the stack to go under it: a userspace CLNP/ES-IS/TP4
implementation, at `github.com/carrierdetect/netiso`. This file is Septet's
half of that question -- what the seam is, what is already there, and what had
to be fixed before the seam could even be described.

**Updated 2 January 2027.** Two things this file said have been settled since,
both in the other direction from what it assumed. The project was called
`clns` and was not under version control; it is now `netiso`, after the
interface it answers, with a repository of its own -- the old name described a
service while the project implements protocols. And its own documents said it
"is expected to be absorbed into Septet", which it no longer is: see
[roadmap.md](roadmap.md) and issue #14 for why it stays separate, and for the
seam being the transport service boundary rather than the network service
boundary, which is what puts TP4 on its side of the line rather than in
`tsap/`.

## The contract, and who owns it `[seen]`

ISODE's transport layer is a provider table, which is the whole reason this is
tractable: `ts2tcp.c`, `ts2x25.c`, `ts2tli.c`, `ts2xti.c`, `ts2sunlink.c` and
`ts2bsd.c` are six implementations of one interface, selected by macro.
`ts2bsd.c` consumes the 4.4BSD `AF_ISO` socket interface and nothing else:

| call | |
| --- | --- |
| `socket(AF_ISO, SOCK_SEQPACKET, 0)` | `SOCK_DGRAM` for CLTS |
| `bind`/`connect`/`listen`/`accept` with `struct sockaddr_iso` | `connect` may return `EINPROGRESS` |
| `getsockname`, `getpeername` | |
| `getsockopt`/`setsockopt(SOL_TRANSPORT, TPOPT_PARAMS, struct tp_conn_param)` | negotiated TPDU size, expedited-data flag |
| `sendmsg`/`recvmsg` with `MSG_EOR`, `MSG_OOB` | TSDU boundaries; expedited data |
| control messages at `SOL_TRANSPORT` | `TPOPT_CONN_DATA`, `TPOPT_CFRM_DATA`, `TPOPT_DISC_DATA`, `TPOPT_DISC_REASON` |
| `ioctl(FIONBIO)`, `select`, `close` | |

Measured, not assumed: the identifiers `ts2bsd.c` and `h/tp4.h` actually
reference from `netiso` are 15 in number -- `sockaddr_iso` and its `siso_*`
fields, `iso_addr`, `AF_ISO`, `SOL_TRANSPORT`, five `TPOPT_*`,
`tp_conn_param` (of which it touches only `p_tpdusize` and `p_xpd_service`),
`tp_disc_reason` and `TP_ERROR_MASK`. There is **no library to link**: the
whole provider is system calls. Whoever supplies the headers and answers those
calls is the stack.

`h/tp4.h` includes `<netiso/iso.h>`, `<netiso/iso_errno.h>` and
`<netiso/tp_user.h>` under `BSD_TP4`, so **netiso owns the contract by shipping
those headers**. NetBSD's own copies cannot be reused: they are kernel
headers, `iso.h` includes `<sys/ansi.h>`, and they do not compile on Linux.
netiso therefore publishes its own `include/netiso/`, derived from NetBSD's --
same layouts, field names and values, the BSD notices retained -- written to
compile on any POSIX host.

One detail that bit immediately and is worth knowing before it bites again:
`siso_family` has to be `uint8_t`, not `sa_family_t`. A 4.4BSD `sockaddr`
begins with a one-octet length and a one-octet family; Linux has no `sa_len`
and a 16-bit family, so `sa_family_t` makes `struct sockaddr_iso` 34 octets
instead of 32 and moves every selector offset after it. Measured both ways.
The consequence is that a `sockaddr_iso` must never reach the Linux kernel as
a `sockaddr` -- and it never does, because `AF_ISO` descriptors belong to the
stack.

## Kernel or userspace `[decided]`

Userspace, which is what netiso already chose, for a reason its own documents
undersell. The usual argument is that Linux removed its in-tree DECnet stack
in 6.1 for want of a maintainer and a new `AF_ISO` family would meet the same
fate, which is true. The argument that settles it for *this* project is the
gate: a userspace daemon runs inside `unshare -rn` on a GitHub runner, which
is exactly how Septet's existing transport probes run, and **a kernel module
cannot be loaded in Actions at all, on any tier**. Choosing the kernel would
make the network layer the only part of this stack with no automated test, in
a project whose distinguishing feature is that everything else has one.

After that: packaging (`setcap cap_net_raw+ep` against DKMS, module signing
and a rebuild per kernel update), debugging (netiso runs every truncation of
every PDU under ASan and UBSan; ring 0 gives you none of that), and blast
radius (1992-era parsers facing a LAN). Performance is not a consideration at
these speeds and it would be dishonest to claim otherwise.

The real cost of userspace is **interposition**, and it is not small:

- `LD_PRELOAD` does not work for static binaries, is ignored for set-user-ID
  binaries, and does not exist at all on Plan 9.
- It does survive `tsapd`'s exec chain, which was worth checking:
  `support/tsapd.c:403` changes uid in-process with `setperms()` before
  `execv`, rather than relying on a setuid bit, so `ld.so` does not enter
  secure mode. The preload library must be readable by the uid each responder
  runs as -- the owner of its binary.
- The architecture doc's second reason for a shim, that "keeping ISODE
  unmodified means the last public release stays the last public release", has
  quietly expired: Septet **is** the maintained fork. It still holds for other
  historical OSI software written to `AF_ISO`, which is a real constituency,
  but it no longer applies to us.

So the shape changes slightly, and the direction does not. **Give `libtp4` an
explicit API -- `tp4_socket()`, `tp4_connect()`, `tp4_sendmsg()` and the rest
-- and make the `LD_PRELOAD` interposer a thin name-mangling wrapper over
it.** Then unmodified `AF_ISO` consumers get the preload, and Septet gets a
provider that links the library directly and needs no interposition at all.
Nothing is implemented twice: the daemon protocol is the real interface either
way.

## Plan 9, Solaris 1 and Solaris 2 `[decided]`

All three are supported targets, which rules out one thing outright: on Plan 9
there is no dynamic linking, so the preload route cannot reach it. A provider
that links the client library is not an optimisation there, it is the only
road. That settles the shape above rather than merely recommending it.

Three seams, and only three, are operating-system specific.

**The data link.** `src/dl_ether.c` is 231 lines and is already marked as the
only Linux-specific file in netiso; everything above it -- CLNP, ES-IS, TP4, the
NSAP handling -- is portable C. One `dl_ops` per system, of about that size:

| system | interface | notes |
| --- | --- | --- |
| Linux | `AF_PACKET`, SAP 0xFE | done |
| NetBSD, FreeBSD | BPF: `/dev/bpf`, `BIOCSETIF`, `BIOCIMMEDIATE` | `[check]` reads are a batch of `bpf_hdr`-prefixed frames, not one frame per read |
| Solaris 2 | DLPI: `DL_ATTACH_REQ`, `DL_BIND_REQ` with SAP 0xFE, `DLIOCRAW` | `[check]` |
| Solaris 1 | NIT: `/dev/nit` with `NIOCBIND`, the `nit_buf` and `nit_if` STREAMS modules | `[check]` |
| Plan 9 | `/net/etherN`: clone, then `connect` on the `ctl` file | `[check]`, see below |

Plan 9 needs thought rather than translation. Its Ethernet device dispatches
by packet type, one connection per type, and 802.2 frames carry a *length* in
the type field -- so there is no type to connect to. `connect -1` takes
copies of packets of every type, and `connect -2` takes the first 64 octets
only, so `-1` plus `promiscuous` is the shape to test; what the kernel puts in
the type field of frames written to such a connection is the open question,
and it decides whether Plan 9 can originate 802.2 at all through this device.
All of this is `[check]` until it runs on the guest.

**How a client reaches the daemon.** `AF_UNIX` on Linux, the BSDs and
Solaris 2. Plan 9 has no Unix domain sockets, and the idiomatic answer there
is better than an emulation: **the daemon serves a file tree** in the shape of
`/net/tcp` -- `clone`, then per-connection `ctl`, `data`, `local`, `remote` --
which gives multiple clients, namespace-scoped access control and APE
programs a familiar interface, all for free. That makes the client library's
backend the second per-system seam, and a small one: the protocol it speaks is
ours on both sides.

One decision to take now rather than later: **do not depend on `AF_UNIX
SOCK_SEQPACKET`.** netiso already moves `MSG_EOR` and the `SOL_TRANSPORT`
control messages into its own framing header, because Linux does not carry
`MSG_EOR` over `AF_UNIX` usefully -- which means a length-prefixed
`SOCK_STREAM` costs nothing and removes a portability cliff on the older
targets, where `SOCK_SEQPACKET` support is doubtful and would have to be
checked per system.

**Privileges.** `CAP_NET_RAW` on Linux, `/dev/bpf` ownership on the BSDs,
`PRIV_NET_RAWACCESS` on Solaris 2, and on Plan 9 the namespace itself. That is
packaging work, not code.

## What exists today `[seen]`

Turning TP4 on was the first thing to try, and it did not compile. Five
defects, all of one kind: **a modernisation that stopped at the `#ifdef`.**
Each was invisible with TP4 off and fatal with it on, because no compiler had
ever been pointed at this path.

| where | what |
| --- | --- |
| `tsap/tsaplisten.c:51` | a block of prototypes parked inside `#ifdef TP4`, duplicating the guarded per-transport declarations below it and declaring `chldser` as `SFD` (`int` on Linux) where the declaration that applies says `void`. Four conflicting-types errors |
| `compat/dgram.c:263` | `set_check_fd(sd, check_dgram_socket, ...)` where every converted call site passes `check_dgram_socket_with_data`; `set_check_fd` takes an `int (*)(int, void *)` |
| `compat/dgram.c:244` | two `action()` calls missing the `(struct sockaddr *)` cast every other call site has |
| `compat/dgram.c:698` | `isoprint` in a function-pointer table without the cast `inetprint` has beside it |
| `h/tp4.h:47` | `start_clts_server` declared taking `struct sockaddr_iso *` where `compat/dgram.c` defines it taking `union sockaddr_osi *` and both callers pass one |
| `h/tpkt.h:487` | `tp4save` declared with only the XTI signature; `ts2bsd.c` and `ts2sunlink.c` define a different one and `tsaplisten.c` calls it that way. "Too few arguments" |
| `tsap/ts2bsd.c:166` | `sendCmsg(fd, data, cc, TPOPT_CONN_DATA)` against a definition of `(fd, cc, type, data)`. The other two calls are right |
| `tsap/tsaplisten.c:1729` | `copyTSAPaddrY(&tb->tb_responding, &lb2->lb_rem_tsock)` with the arguments the wrong way round for a `TSAPaddr -> tsapADDR` copy |

All fixed. cmake also gained the missing half of the switch:
`SEPTET_WITH_TP4` used to set `TP4` alone, which compiles the
transport-independent half and none of the three provider implementations, so
the build failed on `tp4listen` with nothing to point at. There is now
`SEPTET_TP4_PROVIDER` -- `bsd`, `sunlink`, `tli` or `xti` -- and for `bsd` a
configure-time check for `netiso/iso.h` that fails with the reason rather than
in the middle of a compile.

With netiso's headers on the include path, the measured state is:

```
$ make -C ../netiso install PREFIX=$HOME/.local
$ PKG_CONFIG_PATH=$HOME/.local/lib/pkgconfig \
  cmake -B build -DSEPTET_WITH_TP4=ON
-- netiso 0.1.0 via pkg-config: /home/you/.local/include
-- Looking for netiso/iso.h - found
$ cmake --build build
...
build complete: 22 libraries, 26 programs, all present
$ tsapd -V
tsapd: Septet unreleased (ISODE 8.0)
```

**How the headers are found, settled 2 January 2027.** Neither a submodule nor
a vendored copy: Septet depends on the 4.4BSD interface, not on any one
implementation of it, and pinning a supplier would make the build assert
something false. So a supplier installs itself and Septet looks for the
contract, in two steps:

- `pkg_check_modules(NETISO QUIET netiso)`, a convenience for the common case.
  netiso ships `netiso.pc` from its `install` target. When it answers, the
  include directories land on `septet_common` and are re-stated on `isode`,
  because `tsapd.c`, `isod.c` and `isoc.c` reach `h/tp4.h` through the merged
  archive rather than through `septet_common`.
- `check_include_file("netiso/iso.h")`, which stays the floor because it is
  the one true everywhere. NetBSD with `sys/netiso` restored satisfies the
  contract with no package at all, and Plan 9, Solaris 1 and Solaris 2 have no
  pkg-config for it to answer -- there the headers go on the include path by
  hand, in `config/*.make`, as everything else does on those platforms.

The old `-DCMAKE_C_FLAGS=-I/path/to/netiso/include` still works and is what to
use when there is no `.pc` file.

Zero errors, and the TP0-over-TCP round trip still works from the same
binaries (`imisc 127.0.0.1 utctime` -> `270101230202Z`), which is the
regression that mattered. **ISODE's 4.4BSD TP4 provider compiles.** It cannot
yet do anything: there is no stack answering `AF_ISO`, and the `copyTSAPaddrY`
site above is type-correct but of uncertain intent -- the TLI/XTI accept path
puts the peer in `tb_initiating` and the local address in `tb_responding`,
which is the sense the names carry, and settling that needs a peer to talk to.

## CLTS comes with it `[seen]`

`h/tp4.h` defines `CLTS` inside `#ifdef BSD_TP4`, and the only consumers of
`CLTS` in the tree are `snmp/snmpi.c`, `snmp/snmpd.c` and `compat/dgram.c`.
So connectionless transport over CLNP arrives with the same switch, and
[issue #2](https://github.com/carrierdetect/septet/issues/2) -- SNMP over OSI,
parked for want of a network layer -- is unblocked by this work rather than
being a separate effort. Three of the five `compat/dgram.c` defects above were
in that path.

## Addresses `[seen]`

A CLNS site needs real NSAPs, and the tables mostly handle themselves:
`isoentities` takes `NS+<hex>` form, `compat/isoaddrs.c` parses and prints it,
and `nsap_default_stack` already defaults to `CLNS` (`compat/isotailor.c:307`;
only SunLink X.25 without TP4 defaults to `CONS`), so a CLNS-only site needs
no tailoring at all.

`isonsapsnpa` is the exception and is a small gap: `compat/isonsapsnpa.c` is
built, `isonsapsnpa.5` installs, and **no example table ships or is
installed**. Absent, `getnsapinfo()` returns NULL and `tsap/tsapinitiate.c:244`
falls back to `nsap_default_stack`. A mixed CONS/CLNS site needs the file, so
it belongs with the other tables when the package split lands -- see
[packaging.md](packaging.md).

## Order of work `[proposed]`

1. ~~Make `TP4` compile, and let cmake pick a provider.~~ done
2. ~~Publish the `netiso/` headers; get the whole tree to build
   `-DBSD_TP4`.~~ done
3. netiso: the ES-IS protocol machine and SNPA cache, then CLNP forwarding,
   segmentation and reassembly with Echo so there is a CLNS ping. No Septet
   work in this step.
4. netiso: TP4, by transliterating NetBSD's `tp.trans` state machine.
5. `libtp4` with an explicit API, the `LD_PRELOAD` interposer over it, and a
   Septet provider that links it -- the provider first, because Plan 9 and
   static links cannot use the interposer and because it is the one CI can
   test without privileges.
6. ~~Absorb netiso into this tree behind an option defaulting OFF.~~ **Reversed,
   2 January 2027.** It stays a separate repository; Septet pins it instead,
   and how is still open. Issue #14 has the reasoning: reach beyond OSI
   applications, a BSD-3 artefact unencumbered by ISODE's terms, and keeping a
   kernel implementation possible.
7. SNMP over CLTS, closing #2.
