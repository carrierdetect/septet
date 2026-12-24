# An ISO networking stack on Plan 9: feasibility

Can CLNS/TP4 and the ISODE application suite be made to work on Plan 9?
Yes. But not by porting NetBSD's `netiso`, and not by starting with the
lower layers.

Findings from a source review on 24 December 2026. Nothing has been built
or run. Items are marked:

- **[seen]** read in the source named, with file and line
- **[estimate]** rough figure, not measured
- **[check]** must be confirmed by building or running it
- **[std]** from the standards or from memory, not checked against a source

Trees read: Plan 9 4th edition (0intro mirror — **not 9front**), NetBSD's
`netbsd-6` branch `sys/netiso`, and pristine ISODE 8.0 from UCL. See
[References](#references).

## The shape of the problem

The question contains two projects that are almost independent, and they
meet at exactly one file.

```
ISODE applications  (FTAM, VT, quipu, ROS/RTS)
      |
   acsap / rosap / rtsap / ssap / psap        <- portable, no OSI below
      |
   tsap/  TP0 engine + TPKT framing
      |
   +-- ts2tcp.c   RFC 1006 over TCP  ........ works on Plan 9 today
   +-- ts2bsd.c   AF_ISO / sockaddr_iso ..... wants netiso
   +-- ts2plan9.c (to be written) ........... wants /net/tp4
      |
   CLNP / ES-IS / TP4                         <- the second project
      |
   802.2 LLC1 over Ethernet
```

**ISODE 8.0 has no TP4 of its own.** From its own `COVER-LETTER`, listing
the modules [seen]:

> OSI transport service (TP0 on top of TCP, X.25 and CONS; TP4 for
> SunLink OSI)

and, a few lines up, "No kernel modifications are required."

So ISODE never implemented TP4; it binds to a host stack that has one. And
the back end it binds through was written against precisely the code in
question: under `#ifdef BSD_TP4`, `h/tp4.h` includes `<netiso/iso.h>`,
`<netiso/iso_errno.h>` and `<netiso/tp_user.h>` and carries a
`struct sockaddr_iso`; `tsap/ts2bsd.c:917` calls
`socket(AF_ISO, SOCK_SEQPACKET, 0)` [seen].

The two halves of the question were built to fit each other. `ts2bsd.c` is
therefore the template for a `ts2plan9.c`, and the whole lower-layer
question is deferrable: take `ts2tcp.c` and the OSI upper layers run over
Plan 9's existing `/net/tcp` with no OSI network layer at all.

## Track 1: ISODE under APE

Pristine tree verified: 2,004 files; top `Makefile` RCS header
`Revision 9.0 1992/06/16 Release 8.0` [seen].

`tsap/` holds the TP0 engine (`tp0ts.c`, "TPM: TP0 engine") and TPKT
framing (`fd2tpkt.c`, "read/write a TPDU thru a socket") over a switch of
back ends: `ts2tcp.c` (RFC 1006, `sockaddr_in`), `ts2bsd.c`, `ts2tli.c`,
`ts2xti.c`, `ts2x25.c`, `ts2sunlink.c` [seen].

### select

APE has one, in `ape/lib/ap/plan9/_buf.c`: a copy process per fd
(`_copyproc`) fills a shared `Muxbuf`, woken by rendezvous [seen]. Three
limits matter, all three now read on a running 4e system rather than on
the mirror — `select()` begins at `_buf.c:266` there [seen]:

- **Write fds are always reported ready.** `_buf.c:297` says so in terms:
  `/* check wfds;  for now, we'll say they are all ready */`, and the loop
  at 299-301 sets every requested write fd without testing anything
  [seen]. Nothing detects write blocking.
- Read and exception fds passed to `select` become `FD_BUFFERED` and are
  read through the copy process from then on.
- `fd_set` is three longs — `/sys/include/ape/sys/select.h:15` is
  `long fds_bits[3]`, and `_buf.c:42` carries the matching
  `/* assume FD_SETSIZE is 96 */` — so fd numbers must stay under 96
  [seen].

ISODE wraps select in `xselect()` (`compat/select.c`, referenced across 30
files), but about a dozen files call `select()` directly —
`ssap/ssapselect.c`, `psap2/psapselect.c`, `rosap/rosapselect.c`,
`tsap/tsaprovider.c`, `ftam/ftamselect.c`, `rosap/ro2*.c` [seen]. So there
is no single chokepoint to reimplement: APE's own select has to hold up.

The premises are therefore settled; the question itself is not.
**[check]** whether the write-readiness fiction breaks `tsaplisten.c` and
the ROS/RTS layers under load, or merely makes them block. That needs
ISODE running, not a source read.

### Dialect

Pure K&R: 82 files include `<varargs.h>`, none include `<stdarg.h>`, and
function definitions are old-style [seen]. APE has `stdarg.h` and no
`varargs.h`.

The Plan 9 compilers *reject* unprototyped functions by default; `8c(1) -B`
accepts them, and `pcc` passes `-B` through to the compiler (`pcc.c:81`)
[seen]. On a 4e system `stdarg.h` is architecture-specific — it is
`/386/include/ape/stdarg.h`, not under `/sys/include/ape/` — and there is
no `varargs.h` in either place [seen]. The `va_alist`/`va_dcl` conversions are the one part that is not
mechanical: a K&R varargs function has no named last parameter for
`va_start` to key on.

### Build

`config/<platform>.h` + `config/<platform>.make` pairs — aix, bsd42, bsd43,
bsd44, apollo and more — driven by a `/bin/sh` wrapper that runs
`make -f config/CONFIG.make -f Makefile` [seen]. Add `plan9.h` and
`plan9.make`.

The machinery is there, with one correction to an earlier reading of the
APE source tree. Installed in `/bin/ape` on a 4e system: `make`, `sed`,
`patch`, `diff`, `diff3`, `expr`, `tar`, `cc`, `psh` (the pdksh) and `sh`
[seen]. `pax` is **not** among them — it exists only as source, at
`/sys/src/ape/cmd/pax`, and must be built before it can be used [seen].
`tar` covers the need. `pcc` and `8c` are both installed [seen].

Shims belong in that config header: `bzero` (203 files), `index` (132),
`rindex` (73) [seen]. `libbsd` already has `bcopy` and `getdtablesize`, and
covers `socket`, `bind`, `connect`, `accept`, `listen`, `send`, `sendto`,
`getpeername`, `ioctl` and `gethostby*` for `PF_INET` (`SOCK_STREAM` →
`/net/tcp`, `SOCK_DGRAM` → `/net/udp`) and `PF_UNIX` [seen]. That listing
is not exhaustive and shows no `setsockopt`; expect further gaps. No
`PF_ISO`, which only `ts2bsd.c` wants.

Build order: `compat`, `h`, `psap`, `ssap`, `rtsap`, `rosap`, `acsap`,
`tsap`, `pepy`, `pepsy`, `support`. Leave `quipu`, `ftam`, `vt`, `snmp`
and `paradise` until that much stands up.

### Licence

From `COVER-LETTER` [seen]:

> The ISODE is not proprietary, but it is not in the public domain. This
> was necessary to include a "hold harmless" clause in the release. The
> upshot of all this is that anyone can get a copy of the release and do
> anything they want with it, but no one takes any responsibility
> whatsoever for any (mis)use.

The per-file notices instead point at the User's Manual preface for terms.
`doc/` in the tarball holds only a man-page update, so that preface is not
included [seen]. **[check]** the five-volume manual if the terms ever
matter.

## Track 2: the lower layers are a rewrite, not a port

`netiso` on the `netbsd-6` branch: 67 files, 776 KB; absent from
`netbsd-7` onward [seen]. The core `.c` subset is about 13,200 lines.

BSD coupling sits in exactly the wrong places [seen]:

| File | Lines | mbuf refs | socket refs |
|---|---|---|---|
| `clnp_frag.c` | 934 | 68 | 3 |
| `tp_input.c` | 1735 | 49 | 20 |
| `tp_emit.c` | 1078 | 40 | 3 |
| `clnp_input.c` | 585 | 34 | 7 |
| `tp_usrreq.c` | 821 | 45 | 63 |
| `iso_pcb.c` | 667 | 24 | 47 |

Plan 9 has `Block` and `Queue`, `Conv` and `Proto`. Nothing maps.

`Conv` cannot hold the endpoint in any case: `laddr`/`raddr[IPaddrlen=16]`
plus `ushort lport`/`rport` (`9/ip/ip.h`) [seen], against an NSAP of up to
20 octets with a variable selector and no port [std]. And CLNP is a *peer*
of IP, not a transport above it — `9/ip/ip.c:445` demuxes on the IP
protocol number into `Proto.rcv(Proto*, Ipifc*, Block*)` [seen]. So a new
`Proto` under `devip` is structurally the wrong answer.

### What is worth taking

`tp.trans`: 1,339 lines whose state/event/predicate skeleton is the ISO
8073 state table in declarative form, with its generator `xebec` in the
same directory [seen]:

```
SAME            <==     TP_CRSENT                       AK_TPDU
    ($P.tp_class == TP_CLASS_0)
    {
        (void) tp_goodack($P, $$.e_cdt, $$.e_seq, $$.e_subseq);
    }
;
```

The actions inside are inline BSD C — 27 mbuf and 19 socket references
within the table itself [seen] — so the skeleton carries over and the
actions get rewritten. That skeleton is the fiddly, specification-dense
part, and it is the single most valuable artefact in the tree.

Licence: UC Regents 3-clause plus an IBM 1987 permissive notice; ARGO
Project, Computer Sciences Dept., University of Wisconsin–Madison [seen].
Freely derivable from.

## Where it should live: user space

Plan 9's own IP stack reaches the wire the way any user program would:
`9/ip/ethermedium.c:162` dials `ether0!0x800` and `:201` dials `!0x806`;
`9/port/devaoe.c:2281-2282` chandials `#l0/ether0` by its own ethertype
[seen].
There is no privileged path to the NIC, so a user-level server has the same
access the kernel's IP stack has.

Raw 802.3/LLC1 is reachable unpatched. CLNP and ES-IS ride LLC with SAP
0xFE (`LLC_ISO_LSAP`, `netbsd-6 sys/net/if_llc.h:154`) [seen], where the
Ethernet type field is a length:

- `9/pc/devether.c:174`, `if(f->type == type || f->type < 0)` — writing
  `connect -1` to `/net/ether0/N/ctl` delivers every frame, so a length
  field in place of an ethertype is no obstacle [seen].
- `9/port/netif.c:273`, `typeinuse()` returns 0 for `type <= 0`, so several
  all-types readers coexist and `snoopy` keeps working alongside [seen].
- `addmulti 09002B000004` registers All End Systems; `etheriq` gates
  multicast on `activemulti()` unless promiscuous [seen]. ESHs go *to* All
  Intermediate Systems, `09:00:2B:00:00:05` (`iso_snpac.c:162-163`;
  `esis.c:859` picks `all_is_snpa` when the node is an ES) [seen].
- On write, `9/pc/devether.c:294` overwrites only the source MAC;
  destination and the length/type field stay as written [seen].

The cost is that you receive copies of all IP traffic and filter in user
space.

### The file tree

Serve `/net/tp4` in the shape of `/net/tcp` — `clone`, `N/ctl`, `N/data`,
`N/listen`, `N/local`, `N/remote`, `N/status` — and `mount -b` it into
`/net`. In-tree precedent twice over: `cmd/ssh2/netssh.c:1605-1617` builds
the same file set per connection, and `telco(4)` is a whole user-level dial
network [seen].

**`cs` needs no patch.** `cmd/ndb/cs.c:1241-1254`: for a network it does
not know, it declines to translate and returns `/net/<net>/clone
<host>!<serv>` verbatim [seen]. So `dial("tp4!...")` works the moment
`/net/tp4` exists. Adding `{ "tp4", clnslookup, clnstrans, 1 }` to
`network[]` — beside the existing non-IP entry
`{ "telco", telcolookup, telcotrans, 1 }` — buys only name translation and
an `nsap=` attribute in ndb; **[estimate]** tens of lines.

For debugging, `cmd/ip/snoopy`'s `Proto`/`Mux` dissector table takes
`clnp.c`, `esis.c` and `tp4.c` [seen].

## Scope

- ES-IS (ISO 9542) is needed. IS-IS is not: this is an end system.
- Start with full ISO 8473 headers, SP cleared, no segmentation and no
  routing, static NSAP-to-SNPA on one subnet. That matches what `netiso`
  does, which demuxes on the NLPID through `clnl_protox[cnf_proto_id]` and
  always carries addresses [seen]. **[estimate]** a few hundred lines.
- Then full 8473: segmentation, reassembly, options, error reports.
- TP4 class 4 is the bulk of the work: checksum, retransmission, credit and
  flow control, resequencing, frozen references [std].

## Questions to answer first

1. **[answered]** Does APE's `select` survive ISODE's use of it? **Yes.**
   On 24 December 2026 ISODE's `xtsapd` ran as a daemon on the 4e guest,
   listened on `iso-tsap` (TCP 102) and completed an ISO 8073 class 0
   connection with a non-ISODE client on the Linux host -- see "What
   actually ran" below. The write-readiness fiction never arose, and the
   copy-process-per-fd architecture is plainly visible: the daemon shows as
   three processes in `ps`, one in `Rendez`, one in `Open`, one in `Pread`.
   That is the cost, and for a daemon of this shape it is affordable. It
   remains untested under many simultaneous connections, which is where a
   process per descriptor would start to tell.
2. **[check]** Does a NetBSD 6 kernel with `options ISO` still configure and
   build? The tree has `sys/netiso`; that it compiles is unverified, and
   without a peer there is nothing to interoperate with.
3. **[check]** Does Wireshark's CLNP, ES-IS and COTP dissection still work
   on a current build? [std] says yes.
4. **[answered]** How many APE gaps beyond `select` and `varargs.h` does a
   `compat`-only build turn up? **Seven functions and four definitions, for
   the whole tree, not just `compat`** -- `syslog`/`openlog`/`closelog`,
   `sigblock`/`sigsetmask`/`sigpause`, `snprint`, `ecvt`, `insque`/`remque`,
   `yydebug`, and typed read/write wrappers; plus `HUGE`, `toascii`,
   `SIGEMT` and `vfork` as definitions. `setsockopt` is declared by APE but
   absent from libbsd, and never came up, because nothing in the transport
   path calls it. The build mechanics cost far more than the gaps did: see
   `port/README.md`. `varargs.h` was a non-issue -- the 8.0.5 patches
   convert the tree to `stdarg.h`, though two of those conversions are
   defective.
5. **[check]** Is there a second TP4 implementation worth reading beside
   ARGO — the Wisconsin original, or the 4.4BSD-Lite2 `netiso`?

## What actually ran

On 24 December 2026, on the 9legacy 4e guest described in `../vm/README.md`
[seen]:

- Fifteen ISODE modules build -- `compat`, `h`, `psap`, `ssap`, `tsap`,
  `pepy`, `pepsy`, `rtsap`, `rosap`, `acsap`, `rosy`, `ronot`, `psap2`,
  `support` -- giving `libisode.a` at 6,144,460 bytes and the programs
  `xtsapd`, `xisoc`, `xisod`, `xisore`, `xpepy`, `xposy`, `xpepsy`,
  `xrosy`. `dirent` is deliberately not built: APE has POSIX directory
  reading and ISODE's module is a replacement for platforms that do not.
- The ASN.1 machinery works in both directions. `xpepy` compiled
  `hello_world.py` into 118 lines of C; `hex2pe` and `psaptest` round-trip
  BER, with `30 03 02 01 2a` decoding to `( UNIV SEQ ( UNIV INT 0x1 0x2a )
  )`.
- **`xtsapd` served an ISO 8073 class 0 connection over RFC 1006.** It
  listened on TCP 102 and answered a Connection Request from a client on
  the Linux host -- written from ISO 8073 and RFC 1006 directly, in Python,
  so that agreement means something -- with

      09 d0 0001 2085 00 c0010b

  a Connection Confirm: DST-REF echoing the client's SRC-REF, its own
  SRC-REF, class 0, TPDU size 2048 negotiated. Its log records the service
  primitive by name:

      T-CONNECT.INDICATION: <5, "probe"/Internet=10.0.2.2+55266,
                            Internet=10.0.2.15+102, 0, 2041>
      service not started at ssap: Transport disconnect

  the disconnect being correct -- no session entity is registered for the
  called TSAP.

This settles Track 1 as far as a single connection goes. It is not
interoperation with a third-party OSI stack, which the Direction rule
requires and which remains to be done, and it says nothing about Track 2:
the connection ran over TCP, not over CLNP and TP4. `ts2bsd.o` is in
`libtsap.a` but is a two-symbol stub, `TP4` being undefined.

## Suggested order

1. Build ISODE's `compat` and `h` under APE. Count the gaps.
2. ISODE over RFC 1006/TCP: `ts2tcp.c`, up through `acsap`. First
   milestone, and it needs no OSI network layer.
3. `/net/clnp` as a user-level 9P server: unsegmented, one subnet, static
   address mapping.
4. ES-IS, so the thing can find a router and be found.
5. TP4 over CLNS, keeping `tp.trans` and rewriting the actions.
6. `ts2plan9.c`, so ISODE rides the stack instead of TCP.

## References

Claims marked [seen] against a running system were read on the 9legacy
QEMU disk image (Last-Modified 2019-04-21), booted headless under
qemu-system-i386 on ctrl1, 24 December 2026. Its `/NOTICE` is the Lucent
2002 one, so it is 4th edition. Provenance and the invocation are in
`../vm/README.md`. Line numbers there may differ by a little from the
0intro mirror, which is where the rest of the Plan 9 citations come from.

### Plan 9 (4th edition, 0intro mirror)

- Kernel IP stack: `sys/src/9/ip/{ip.h,ip.c,devip.c,ethermedium.c}`
- Ethernet device: `sys/src/9/pc/devether.c`, `sys/src/9/port/netif.c`
- Non-IP precedent in the kernel: `sys/src/9/port/devaoe.c`
- User-level dial networks: `sys/src/cmd/ssh2/netssh.c`,
  `sys/src/cmd/telco/`, `sys/man/4/telco`
- Connection server: `sys/src/cmd/ndb/cs.c`
- APE: `sys/src/ape/lib/ap/plan9/_buf.c`, `sys/src/ape/lib/bsd/`,
  `sys/src/ape/cmd/`, `sys/include/ape/sys/select.h`
- Compiler: `sys/man/1/8c`, `sys/src/cmd/pcc.c`
- https://github.com/0intro/plan9

### NetBSD CLNS/TP4

- `sys/netiso/` on the `netbsd-6` branch; gone by `netbsd-7`
- `sys/net/if_llc.h` for the LLC SAPs
- https://github.com/NetBSD/src/tree/netbsd-6/sys/netiso

### ISODE 8.0

- Base plus five patch archives, 3.6 MB:
  https://www.ee.ucl.ac.uk/~uceegp0/projects/Emanics/osimis/isode-8.0.5.tar
- OSIMIS project page:
  https://www.ee.ucl.ac.uk/~uceegp0/projects/Emanics/osimis
- A port to modern Linux, useful as a second opinion on the hard parts:
  https://github.com/Kampbell/isode-8.0
- RFC 1006, ISO Transport Service on top of the TCP, version 3:
  https://www.rfc-editor.org/rfc/rfc1006.txt
