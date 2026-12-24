# Tests

## cotp_probe.py

A minimal RFC 1006 / ISO 8073 class 0 client, for driving ISODE's `xtsapd`
on Plan 9 from outside. It is deliberately **not** ISODE code and shares
nothing with it: the TPKT framing and the Connection Request are written
from RFC 1006 and ISO 8073 directly, so that agreement between the two ends
is evidence rather than one implementation agreeing with itself.

    python3 -I cotp_probe.py <host> <port> [called-tsap-id]

On 24 December 2026, against `xtsapd` on the 4e guest, forwarded to the
host as 127.0.0.1:17102:

    -> TPKT+CR   0300001510e00000000100c10570726f6265c0010b
    <- TPKT      version 3 length 14
    <- TPDU      09d00001208500c0010b
    <- decoded   CC (Connection Confirm)

DST-REF `0001` echoes the client's SRC-REF, `2085` is the responder's own,
class 0, and `c0 01 0b` negotiates a TPDU size of 2048.

To repeat it: start `xtsapd` in the guest (it daemonises, and logs to
`$LOGDIR/tsapd.log`), check it is listening with `netstat | grep iso-tsap`,
and add a forward to the running VM through the QEMU monitor:

    hostfwd_add tcp:127.0.0.1:17102-:102

A bare Connection Request with no called TSAP ID is answered and then
disconnected -- `service not started at ssap` -- because no session entity
is registered for it. That is correct, and is enough to exercise the whole
transport path: APE sockets, APE `select`, ISODE's TP0 state machine and
TPKT framing.
