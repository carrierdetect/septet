# Tests

Two kinds live here, and they answer different questions.

## Unit tests

`test_*.c`, built against [Unity](unity/). They test one function at a time,
in the tree's own dialect, and they run anywhere the tree builds.

Both builds run them, from one set of sources:

- **Tier 1**, through cmake and ctest, as part of the ordinary build:

      cmake --build build && ctest --test-dir build --output-on-failure

- **Tiers 2 and 3**, through this directory's `Makefile`, with
  `./make unit-test` from the top of the tree.

Each build assembles the same `unittests` binary -- one generated runner
calling `run_test_<name>()` for each `test_<name>.c`, with the unit under test
linked as an object rather than through a library, so that a unit test stays
about one unit and a missing dependency cannot hide inside `libpsap`.

Adding a test differs between the two, and the difference is guarded rather
than left to be noticed. The `Makefile` finds `test_*.c` with `$(wildcard)`
and the unit itself with `vpath` over `SRCDIRS`. cmake cannot glob safely at
configure time, so `tests/CMakeLists.txt` declares the list in
`SEPTET_UNIT_TESTS` and the sources in `SEPTET_SUT_<name>`, then globs the
directory and fails the configure if the two disagree -- naming what it found
and what was declared. So a new test will not be silently skipped by one build
while the other runs it.

## `cotp_probe.py` -- an end-to-end probe

A minimal RFC 1006 / ISO 8073 class 0 client, for driving `xtsapd` from
outside the tree.

**It is not Plan 9-specific.** It is the Python standard library and a TCP
socket; the target is wherever `host` and `port` point, and it drives a tier 1
`xtsapd` exactly as well. It was first used against a Plan 9 guest, which is
why it exists and why the transcript below is from one.

It is deliberately **not** ISODE code and shares nothing with it: the TPKT
framing and the Connection Request are written from RFC 1006 and ISO 8073
directly. That is the whole point. A test built from ISODE's own headers
proves that ISODE agrees with itself; this one proves it agrees with the
standard, which is the claim worth making for a stack whose peers are other
people's implementations.

    python3 -I cotp_probe.py <host> <port> [called-tsap-id]

Against `xtsapd` on a Plan 9 4th edition guest, forwarded to the host as
`127.0.0.1:17102`, on 24 December 2026:

    -> TPKT+CR   0300001510e00000000100c10570726f6265c0010b
    <- TPKT      version 3 length 14
    <- TPDU      09d00001208500c0010b
    <- decoded   CC (Connection Confirm)

`DST-REF 0001` echoes the client's `SRC-REF`, `2085` is the responder's own,
class 0, and `c0 01 0b` negotiates a TPDU size of 2048.

A bare Connection Request with no called TSAP ID is answered and then
disconnected -- *service not started at ssap* -- because no session entity is
registered for it. That is correct, and it still exercises the whole transport
path: the platform's sockets and `select`, ISODE's TP0 state machine, and TPKT
framing.

To repeat it, start `xtsapd` (it daemonises and logs to `$LOGDIR/tsapd.log`),
check it is listening with `netstat | grep iso-tsap`, and if the target is a
QEMU guest add a forward through the monitor:

    hostfwd_add tcp:127.0.0.1:17102-:102

### Why this one matters for CI

It needs no compiler on the machine under test and no ISODE libraries on the
machine running it, only a socket between them. That makes it the test that
can be pointed at a vintage guest from a modern runner, which is the only
practical way to check tiers 2 and 3 automatically.

It needs a `tsapd` that will start, and for a long time there was none to
point it at. The tailor file's path is compiled in -- `compat/tailor.o` is
built with `-DBINPATH=` and friends -- so a daemon run straight out of a build
tree finds no tailoring and gives up after complaining about each community in
turn. That is what the install target fixed.

Against an installed tier 1 tree, on 31 December 2026:

    $ /usr/local/sbin/tsapd -p 18102
    $ python3 -I tests/cotp_probe.py 127.0.0.1 18102
    -> TPKT+CR   0300001510e00000000100c10570726f6265c0010b
    <- TPKT      version 3 length 14
    <- TPDU      09d00001290500c0010b
    <- decoded   CC (Connection Confirm)

and with a called TSAP ID that no service claims, the listener says so rather
than ignoring it:

    $ python3 -I tests/cotp_probe.py 127.0.0.1 18102 probe
    <- decoded   DR (Disconnect Request)
    <- DR reason 0xb5

whose data decodes to `OSI service tsap/"probe" not found`. `tsapd`'s own log
records the other half of each exchange, a `T-CONNECT.INDICATION` and then
`service not started at ssap: Transport disconnect`.

`-p` keeps it off privileged port 102, which is the only concession needed to
run the whole thing as an ordinary user.
