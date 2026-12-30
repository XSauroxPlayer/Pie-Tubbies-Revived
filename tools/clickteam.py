"""Decoder for the compression of the old Clickteam Install Creator (1999 stub).

It is deflate with another block header: 3 bits of type (5 fixed tables, 6 dynamic tables,
7 stored) followed by 1 bit "last block". Stored blocks have a 16-bit length, no complement.
"""

LENGTH = [(3, 0), (4, 0), (5, 0), (6, 0), (7, 0), (8, 0), (9, 0), (10, 0), (11, 1), (13, 1), (15, 1), (17, 1),
          (19, 2), (23, 2), (27, 2), (31, 2), (35, 3), (43, 3), (51, 3), (59, 3), (67, 4), (83, 4), (99, 4),
          (115, 4), (131, 5), (163, 5), (195, 5), (227, 5), (258, 0)]
DIST = [(1, 0), (2, 0), (3, 0), (4, 0)]
for _extra in range(1, 14):
    for _ in range(2):
        DIST.append((DIST[-1][0] + (1 << DIST[-1][1]), _extra))
ORDER = [18, 17, 16] + list(range(16))          # the installer builds 0x12 - i, then i - 3


class Bits:
    def __init__(self, data, pos=0):
        self.data, self.pos, self.acc, self.n = data, pos, 0, 0

    def need(self, count):
        while self.n < count:
            if self.pos >= len(self.data) + 4:
                raise ValueError('data ended')
            self.acc |= (self.data[self.pos] if self.pos < len(self.data) else 0) << self.n
            self.pos += 1
            self.n += 8

    def get(self, count):
        if not count:
            return 0
        self.need(count)
        value = self.acc & ((1 << count) - 1)
        self.acc >>= count
        self.n -= count
        return value

    def end(self):
        return self.pos - self.n // 8


def table(lengths):
    code, codes = 0, {}
    for size in range(1, 16):
        for symbol, length in enumerate(lengths):
            if length == size:
                codes[(size, code)] = symbol
                code += 1
        code <<= 1
    return codes


def symbol(bits, codes):
    code = 0
    for size in range(1, 16):
        code = code << 1 | bits.get(1)
        if (size, code) in codes:
            return codes[(size, code)]
    raise ValueError('bad code')


FIXED = (table([8] * 144 + [9] * 112 + [7] * 24 + [8] * 8), table([5] * 30))


def dynamic(bits):
    literals, distances, count = bits.get(5) + 257, bits.get(5) + 1, bits.get(4) + 4
    if literals > 286 or distances > 30:
        raise ValueError('bad tables')
    lengths = [0] * 19
    for index in ORDER[:count]:
        lengths[index] = bits.get(3)
    codes, out = table(lengths), []
    while len(out) < literals + distances:
        value = symbol(bits, codes)
        if value < 16:
            out.append(value)
        elif value == 16:
            out += [out[-1]] * (3 + bits.get(2))
        else:
            out += [0] * (3 + bits.get(3) if value == 17 else 11 + bits.get(7))
    return table(out[:literals]), table(out[literals:])


def unpack(data, pos=0):
    """Returns the unpacked bytes and the offset of the first byte not used."""
    bits, out = Bits(data, pos), bytearray()
    while True:
        kind, last = bits.get(3), bits.get(1)
        if kind == 7:
            bits.get(bits.n & 7)
            for _ in range(bits.get(16)):
                out.append(bits.get(8))
        elif kind in (5, 6):
            literals, distances = FIXED if kind == 5 else dynamic(bits)
            while True:
                value = symbol(bits, literals)
                if value < 256:
                    out.append(value)
                elif value == 256:
                    break
                else:
                    base, extra = LENGTH[value - 257]
                    length = base + bits.get(extra)
                    base, extra = DIST[symbol(bits, distances)]
                    start = len(out) - base - bits.get(extra)
                    if start < 0:
                        raise ValueError('bad distance')
                    for index in range(length):
                        out.append(out[start + index])
        else:
            raise ValueError(f'bad block type {kind}')
        if last:
            return bytes(out), bits.end()
