"""Extract the four FF2 cartridge slots from one archived D-R35 .svN.

Use only a known Chaos Rush overworld snapshot, outside the save/overwrite
menu. FF2 temporarily swaps the live party and an occupied slot in that menu.
Never infer which of several snapshots is newest or replace an existing bank.
"""
import argparse
from pathlib import Path
import struct
import zlib


def unpack(data):
    if len(data) < 5:
        raise ValueError("missing state header")
    length, = struct.unpack_from("<I", data)
    if not 0 < length <= len(data) - 4:
        raise ValueError("invalid compressed length")
    decoder = zlib.decompressobj()
    state = decoder.decompress(data[4:4+length], 65536)
    if not decoder.eof or decoder.unused_data or state[:4] != b'FCS\xff':
        raise ValueError("expected one complete FCEUmm state")
    size, = struct.unpack_from("<I", state, 4)
    if size != len(state) - 16:
        raise ValueError("incorrect state length")
    pos, banks = 16, []
    while pos < len(state):
        kind, size = struct.unpack_from("<BI", state, pos)
        pos += 5
        end = pos + size
        if end > len(state):
            raise ValueError("invalid chunk")
        if kind == 0x10:  # mapper extra state
            while pos < end:
                name, count = struct.unpack_from("<4sI", state, pos)
                pos += 8
                if pos + count > end:
                    raise ValueError("invalid mapper field")
                if name == b'WRAM':
                    banks.append(state[pos:pos+count])
                pos += count
        pos = end
    if len(banks) != 1 or len(banks[0]) != 8192:
        raise ValueError("expected exactly one 8 KiB mapper WRAM")
    return banks[0]


def extract(ram):
    result = bytearray(3072)
    found = []
    for i in range(4):
        slot = ram[768*(i+1):768*(i+2)]
        if len(slot) == 768 and slot[-2] == 0x5a and sum(slot) % 256 == 255:
            result[i*768:(i+1)*768] = slot
            found.append(i+1)
    if not found:
        raise ValueError("no valid FF2 cartridge slots")
    return result, found


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("snapshot", type=Path)
    parser.add_argument("output", type=Path, nargs="?", help="new local bank, omit to inspect")
    args = parser.parse_args()
    if args.snapshot.stat().st_size > 1024*1024:
        raise ValueError("unexpectedly large NES snapshot")
    data, slots = extract(unpack(args.snapshot.read_bytes()))
    print("Valid FF2 slots", *slots)
    if args.output:
        with args.output.open("xb") as output:
            output.write(data)
        if args.output.read_bytes() != data:
            raise IOError("failed bank readback")
