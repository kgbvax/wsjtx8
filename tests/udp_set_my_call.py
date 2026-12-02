#!/usr/bin/env python3
"""Send the UDP extension message Set My Call (55) to WSJT-X by hand.

WSJT-X is a UDP client: it sends to the server port (default 2237) and
receives on its own random port. This script takes the place of the
server. It binds the server port, waits for a Heartbeat, sends Set My
Call to the sender of that Heartbeat, and prints the DE call of the
Status messages that follow.

Stop every other program that uses the server port first, for example
75auto, JTAlert or GridTracker.

WSJT-X accepts any callsign, for example DL9ET/P, DL9ET/QRP or DC2W:
1 to 3 parts of letters and digits separated by "/", 3 to 15
characters, with a digit and a letter. The script sends any CALL, so
that you can also test that WSJT-X ignores a call that is not a
callsign.

Usage: udp_set_my_call.py CALL [--port 2237] [--wait 5]
       udp_set_my_call.py DL9ET/A
       udp_set_my_call.py ""      (clears the temporary callsign)
"""

import argparse
import socket
import struct
import time

MAGIC = 0xADBCCBDA
SCHEMA = 3
HEARTBEAT, STATUS, SET_MY_CALL = 0, 1, 55


def utf8(value):
    data = value.encode("utf-8")
    return struct.pack(">I", len(data)) + data


def read_utf8(data, offset):
    (length,) = struct.unpack_from(">I", data, offset)
    offset += 4
    if length == 0xFFFFFFFF:  # null QByteArray
        return "", offset
    return data[offset:offset + length].decode("utf-8", "replace"), offset + length


def header(data):
    magic, schema, kind = struct.unpack_from(">III", data, 0)
    if magic != MAGIC:
        return None, None, None
    ident, offset = read_utf8(data, 12)
    return kind, ident, offset


def de_call(data, offset):
    # Status: Dial (quint64), Mode, DX call, Report, Tx Mode (utf8),
    # Tx Enabled, Transmitting, Decoding (bool), Rx DF, Tx DF
    # (quint32), DE call (utf8)
    offset += 8
    for _ in range(4):
        _, offset = read_utf8(data, offset)
    offset += 3 + 8
    call, _ = read_utf8(data, offset)
    return call


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("call", help='the temporary callsign, "" to clear it')
    parser.add_argument("--port", type=int, default=2237)
    parser.add_argument("--wait", type=float, default=5.0,
                        help="seconds to print Status messages after sending")
    args = parser.parse_args()

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", args.port))
    print(f"waiting for a WSJT-X Heartbeat on UDP port {args.port} ...")
    while True:
        data, sender = sock.recvfrom(65536)
        kind, ident, _ = header(data)
        if kind == HEARTBEAT:
            break
    print(f"Heartbeat from {ident!r} at {sender[0]}:{sender[1]}")

    message = struct.pack(">III", MAGIC, SCHEMA, SET_MY_CALL) + utf8(ident) + utf8(args.call)
    sock.sendto(message, sender)
    print(f"sent Set My Call {args.call!r}")

    sock.settimeout(0.5)
    end = time.monotonic() + args.wait
    while time.monotonic() < end:
        try:
            data, _ = sock.recvfrom(65536)
        except socket.timeout:
            continue
        kind, _, offset = header(data)
        if kind == STATUS:
            print(f"Status DE call: {de_call(data, offset)}")


if __name__ == "__main__":
    main()
