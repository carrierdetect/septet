# SNMP over OSI transport in Septet

ISODE 8.0's SNMP can run over OSI transport as well as UDP. This records what
that support actually is, why it cannot be exercised on any platform Septet
currently targets, and what it would take to make it work over the owner's
user-space CLNS. SNMP is **parked** rather than planned; this exists so the
findings survive the decision.

## What ISODE's SNMP can do `[seen]`

`snmp/snmpd.c` selects its transport entirely at compile time, lines 50-72:

```c
#ifdef  TCP
#define SMUX
#include "internet.h"
#endif
#ifdef  X25
#include "x25.h"
#define COTS
#endif
#ifdef  TP4
#include "tp4.h"
...
#if     !defined(CLTS) && !defined(COTS)
#define COTS
#endif
#endif
```

So there are three transports and a fourth protocol:

- **UDP**, the ordinary mapping, always available.
- **CLTS**, the OSI connectionless transport service.
- **COTS**, connection-oriented, over either TP4 or X.25.
- **SMUX**, the subagent protocol, which `TCP` switches on separately and
  which `snmpd.c:451` serves with `start_tcp_server()`.

The CLTS support is not vestigial: six `#ifdef CLTS` arms in `snmpd.c` carry a
second listening socket, a dispatch function `doit_clts()`, and teardown
through `close_clts_socket()`. `snmp/snmpi.c` carries them too, so the client
side can speak it as well as the agent -- which matters later, because it
means both ends of a test exist.

This is presumably the SNMP-over-OSI mapping of its era. The RFC numbers are
not in the tree: everything `snmp/` cites is a MIB document -- RFC 1155, 1212,
1213, 1158 and the transmission MIBs -- so the mapping RFC is recalled rather
than sourced, and should be checked before it is quoted. `[check]`

## It needs a kernel OSI stack, not ISODE's own `[seen]`

This is the detail that decides everything else. `h/tp4.h` is an abstraction
over four *kernel* TP4 implementations:

| Macro | Stack |
| --- | --- |
| `BSD_TP4` | 4.3BSD / ARGO `netiso` -- `<netiso/iso.h>`, `<netiso/tp_user.h>` |
| `SUN_TP4` | SunLink OSI 5.2 / 6.0 -- `<netosi/osi.h>`, `TP_MSG` events |
| `XTI_TP` | XTI -- `<xti.h>` |
| `TLI_TP` | TLI -- `<tiuser.h>` |

Only `BSD_TP4` carries `#define CLTS /* have CL-mode transport service */`,
and under it the connectionless operations are macros over ISODE's datagram
helpers -- `read_clts_socket` is `read_dgram_socket`, and so on. So
connectionless SNMP over OSI is specifically the BSD/ARGO path.

ISODE's own user-space TSAP library appears here **only for addressing**.
`gen2tp4()` and `tp42gen()` convert between `struct TSAPaddr` and the kernel's
address form; the PDUs go straight to kernel sockets. Nothing in `snmp/`
references `TUdata` or `tusap` at all. This is real TP4 over CLNP, not RFC
1006 over TCP, and that is the whole point of it.

## No such stack exists on tier 1 `[seen]`

Checked on the NetBSD 11 guest rather than assumed:

- `/usr/include/netiso` does not exist, and there is no `tp_user.h` anywhere
  under `/usr/include`.
- But `sys/socket.h:209` still reads `#define AF_ISO 7`, with `AF_OSI` aliased
  to it on the next line and `PF_ISO`/`PF_OSI` at lines 323-324.

NetBSD still reserves the address family while the `netiso` implementation has
been removed. Linux never carried a mainline OSI stack at all, and this host
has no `/usr/include/netiso` either.

So on both tier 1 targets, `snmp/` would build in its UDP form only. That is
the half of it nobody needs Septet for, and it is why SNMP sits last in the
order of work in `plan.md`.

## Where it would still work `[check]`

The inversion worth noting is that the vintage tiers are the ones with a
chance: **Solaris 1 with SunLink OSI** through `SUN_TP4`, or Solaris 2 through
`TLI_TP` or `XTI_TP` -- if anyone still has the software. Tier 1 gets the
features everywhere else in this tree; here it is tiers 2 and 3 that could run
the interesting build.

## Could the owner's user-space CLNS carry it? `[open]`

`../clns` is a Linux user-space CLNP/ES-IS codec of the owner's, 2,146 lines
across `src/`, `include/` and `tools/`. Its README lists what is **not**
written: the CLNP forwarding engine, segmentation, the SNPA adjacency cache,
TP4, and the socket shim. The question is which of those bite for SNMP, and
the answer is that the connection-oriented and connectionless paths are not
equally far away.

**COTS is out of reach.** It needs TP4 -- connection establishment,
retransmission, flow control, expedited data. That is the expensive item on
clns's list by a wide margin, and nothing in Septet shortens it.

**CLTS is close, because ISODE already has the transport.**
`others/cl/tusap/cltp.c:10` says so in its own header comment: *"This program
implements the ISO 8602 Connectionless-Mode"* protocol. It is 159 lines, with
`T_UnitDataRead (struct tsapblk *, struct TSAPunitdata *, struct
TSAPdisconnect *)` at line 86 and the TPDU validation at line 100. The
connectionless transport protocol on this side is written.

### Three of the four gaps do not bite

**Segmentation -- does not arise.** `snmp/snmpd.c:78` is
`#define MAXSNMP 484`, used as `tooBig` at line 82 and passed to `dg_setup()`
at line 708. SNMP PDUs are capped at 484 octets; add a CLTP UD header and a
CLNP header and the result is a third of an Ethernet MTU. The segmentation
path never triggers.

**The forwarding engine -- does not arise.** An end system does not forward.
On a single segment there is nothing to route.

**The SNPA adjacency cache -- bites, but it is small.** Something has to
decide which MAC address to send to. `clnsdump` already emits End System
Hellos and parses the ISHs that come back, so the information arrives at the
process; what is missing is retaining it and using it as a send decision. That
is a table, not a protocol.

### The fourth gap is the join, and it is the work

`snmpd.c` calls `start_clts_server()`, `join_clts_client()`,
`read_clts_socket()`, `write_clts_socket()` and `select_clts_socket()`, which
`h/tp4.h` resolves onto ISODE's datagram helpers over kernel `AF_ISO` sockets.
With CLNS in user space there is no kernel socket to resolve onto. clns has
the primitives either side of the hole -- `clnp_encode()` at
`include/clns/clnp.h:178` builds a PDU and `dl_send()` at `src/dl_ether.h:63`
puts a frame on the wire -- but nothing that presents them as a socket.

### Two ways to bridge it

**(a) Write the `AF_ISO` shim.** clns lists it as not written. It means
intercepting socket calls or providing a replacement layer beneath ISODE:
emulating a kernel interface to satisfy one caller.

**(b) Re-point snmpd at ISODE's own connectionless transport.**
`others/cl/tusap` already abstracts the connectionless transport service --
`T_UnitDataRead`, `struct TSAPunitdata`, with the service interface in
`tsapunitdata.c`, 1,132 lines -- and `ts2udp.c` is a worked back end for it.
Write the sibling against clns's encode and send, and have snmpd use the
unitdata calls in place of the socket macros.

(b) fills in an abstraction ISODE already drew rather than inventing one, and
it has an existing back end to copy the shape from. It also pays for itself
twice: the rest of `others/cl` sits on the same abstraction -- connectionless
session, presentation, ACSE and ROSE -- so a CLNS back end under `tusap` is a
path to CMIP over real CLNS, not only SNMP.

Two costs to be honest about. `ts2udp.c` is **857 lines**, so the back end is
a substantial piece of work rather than a shim; much of that is address
handling and UDP specifics, but not all of it. And `others/cl` is ISODECL, a
separate archive that does not currently compile -- its own README calls it
"the non-compiling `others/cl` archive" -- so there is porting before there is
writing.

## What this is not: CLTP over UDP `[seen]`

`others/cl/tusap/ts2udp.c` already maps the connectionless transport service
onto UDP, and `others/cl/support/tsapud.c` is an "ISO UNITDATA transport
server". Reaching for those instead would be much less work and would **not**
be SNMP over OSI: it would be ISO 8602 tunnelled over IP, which no
contemporary implementation would answer.

The CLNS route is the real stack -- SNMP over CLTS over CLNP over LLC1 on
802.3, with the specified PDUs on a real wire. That distinction is the only
reason this is worth recording at all.

## The peer problem `[open]`

Per clns's own `doc/HANDOVER.md`, it has been tested against no other
implementation, and two instances of one's own code agreeing is the weak form
of evidence. For this stack in particular:

- The lab's **Cisco 2522a** would validate the network layer -- ES-IS
  exchange, CLNP -- but IOS is not a transport endpoint, so it cannot
  terminate CLTP, let alone answer SNMP. `[check]`
- **VSI OSAK** does TP4/CLNP. Whether it implements ISO 8602 is unknown and
  probably no, and it does not speak SNMP over it in any case. `[check]`
- **ISODE against ISODE** is available, because `snmpi.c` carries the CLTS
  arms as well as `snmpd.c`. Running the pair over real LLC1 frames with
  `clnsdump` watching is not third-party interop, but it would exercise
  considerably more of clns than its present self-consistent unit checks do.
- The real candidate is **osimot**. A TTCN-3 test port on `AF_PACKET` is
  ordinary Titan practice, so the conformance suite could be the independent
  implementation. If that is the plan, CLTP and CLNP belong in the suite's
  scope rather than only the X.500 upper layers. `[open]`

## Licensing `[decided]`

clns is BSD-3-Clause; ISODE is the restricted licence whose per-file notices
must survive unaltered. A combined binary carries ISODE's terms, so a CLNS
back end belongs on the ISODE side of the line, or in a clns-licensed library
that ISODE calls rather than the reverse. New files follow clns's convention:
an SPDX header and `Copyright (c) 2026 Andrew Back
<andrew@carrierdetect.com>`.

## Status

Parked `[decided]`. The order of work puts the unbuilt directories ahead of
it, and QUIPU through 1988 conformance ahead of those. Recorded here against
the day the answer changes.
