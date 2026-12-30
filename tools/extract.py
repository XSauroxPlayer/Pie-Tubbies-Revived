"""Unpacks the game files from the original installer, without running it.

usage: python tools/extract.py [installer] [output folder]
"""
import datetime
import hashlib
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import clickteam

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OVERLAY = 61440
FILE_LIST, FILE_DATA = 0x1243, 0x7F7F


def dos_time(date, time):
    return datetime.datetime(1980 + (date >> 9), date >> 5 & 15, date & 31, time >> 11, time >> 5 & 63, (time & 31) * 2)


def entries(table):
    count, pos = struct.unpack_from('<I', table)[0], 4
    for _ in range(count):
        size = struct.unpack_from('<I', table, pos)[0]
        yield table[pos:pos + size]
        pos += size


def main():
    source = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'original', 'tubbies.exe')
    target = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'extracted')
    data = open(source, 'rb').read()
    pos, table = OVERLAY, None
    while True:
        kind, size = struct.unpack_from('<HxxI', data, pos)
        if kind == FILE_DATA:
            pos += 12
            break
        if kind == FILE_LIST:
            table, _ = clickteam.unpack(data, pos + 12)
        pos += 8 + size
    os.makedirs(target, exist_ok=True)
    for entry in entries(table):
        content, end = clickteam.unpack(data, pos)
        name = entry[0x2E if entry[0x0D] & 6 else 0x1A:].split(b'\0')[0].decode('latin-1')
        print(f'{name:24} {len(content):8} at {pos:7} packed {end - pos:7} {hashlib.sha256(content).hexdigest()}')
        print('   ', entry[:0x2E].hex(' '))
        with open(os.path.join(target, os.path.basename(name)), 'wb') as output:
            output.write(content)
        pos = end
    print('left over:', len(data) - pos)


if __name__ == '__main__':
    main()
