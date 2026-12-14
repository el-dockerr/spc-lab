"""Minimal ground station: prints telemetry, sends telecommands typed on stdin."""
import socket
import struct
import sys
import threading

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("127.0.0.1", 5000))            # telemetry arrives here
SIM = ("127.0.0.1", 5001)                  # the twin listens for telecommands here
seq = 0


def send_tc(payload: bytes) -> None:
    global seq
    word1 = (1 << 12) | 100                # version 0, type 1 = telecommand, APID 100
    word2 = (0b11 << 14) | (seq & 0x3FFF)  # unsegmented, sequence count
    sock.sendto(struct.pack(">HHH", word1, word2, len(payload) - 1) + payload, SIM)
    seq += 1


def read_commands() -> None:
    for line in sys.stdin:
        cmd = line.split()
        if not cmd:
            continue
        if cmd[0] == "on":
            send_tc(bytes([1]))
        elif cmd[0] == "off":
            send_tc(bytes([2]))
        elif cmd[0] == "scale" and len(cmd) == 2:
            send_tc(bytes([3, int(cmd[1])]))


threading.Thread(target=read_commands, daemon=True).start()
print("commands: on | off | scale N   (Ctrl+C to quit)")
while True:
    pkt, _ = sock.recvfrom(1024)
    _, word2, _ = struct.unpack(">HHH", pkt[:6])
    t, x, y, z, alt, soc, flags = struct.unpack(">6dB", pkt[6:])
    print(f"#{word2 & 0x3FFF:<5} t={t / 60:7.1f} min  alt={alt:6.1f} km  "
          f"battery={soc * 100:5.1f}%  payload={'ON ' if flags & 1 else 'off'}  "
          f"{'ECLIPSE' if flags & 2 else 'sun'}")