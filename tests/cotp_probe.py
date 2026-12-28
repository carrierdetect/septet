# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
# A minimal RFC 1006 / ISO 8073 class 0 client, to drive ISODE's xtsapd from
# outside the tree.  Deliberately not ISODE code: the framing is written from
# the standards, so that agreement between the two ends is evidence rather
# than one implementation agreeing with itself.
#
# Nothing here is platform-specific -- it is the Python standard library and a
# TCP socket, and the target is wherever host and port point.  It was first
# used against a Plan 9 guest, which is why it exists, but it drives a tier 1
# xtsapd just as well, and the runner needs no compiler and no ISODE at all.
#
#     python3 -I cotp_probe.py <host> <port> [called-tsap-id]
import socket, sys, binascii

TPKT_VERSION = 3

def tpkt(payload: bytes) -> bytes:
    n = len(payload) + 4
    return bytes([TPKT_VERSION, 0, (n >> 8) & 0xff, n & 0xff]) + payload

def cr_tpdu(called: bytes, calling: bytes, src_ref: int = 1) -> bytes:
    # ISO 8073 Connection Request, class 0
    body = bytearray()
    body += b'\xe0'                                   # CR, CDT 0
    body += b'\x00\x00'                               # DST-REF
    body += bytes([(src_ref >> 8) & 0xff, src_ref & 0xff])
    body += b'\x00'                                   # class 0, no options
    if called:
        body += bytes([0xc2, len(called)]) + called   # called TSAP ID
    if calling:
        body += bytes([0xc1, len(calling)]) + calling # calling TSAP ID
    body += bytes([0xc0, 1, 0x0b])                    # TPDU size 2048
    return bytes([len(body)]) + body                  # LI then header

NAMES = {0xd0: 'CC (Connection Confirm)', 0x80: 'DR (Disconnect Request)',
         0xe0: 'CR (Connection Request)', 0xf0: 'DT (Data)',
         0x70: 'ER (Error)'}

def main():
    host, port = sys.argv[1], int(sys.argv[2])
    called = sys.argv[3].encode() if len(sys.argv) > 3 else b''
    s = socket.create_connection((host, port), timeout=10)
    req = tpkt(cr_tpdu(called, b'probe'))
    print('-> TPKT+CR  ', binascii.hexlify(req).decode())
    s.sendall(req)

    head = s.recv(4)
    if len(head) < 4:
        print('<- short/no TPKT header:', binascii.hexlify(head).decode())
        return 1
    ver, _, hi, lo = head
    total = (hi << 8) | lo
    rest = b''
    while len(rest) < total - 4:
        chunk = s.recv(total - 4 - len(rest))
        if not chunk:
            break
        rest += chunk
    print('<- TPKT      version', ver, 'length', total)
    print('<- TPDU      ', binascii.hexlify(rest).decode())
    if rest:
        code = rest[1] & 0xf0 if (rest[1] & 0xf0) in NAMES else rest[1]
        print('<- decoded   ', NAMES.get(code, 'unknown 0x%02x' % rest[1]))
        if code == 0x80 and len(rest) > 5:
            print('<- DR reason  0x%02x' % rest[5])
    s.close()
    return 0

sys.exit(main())
