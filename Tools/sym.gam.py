import struct
import sys

s = open(sys.argv[1], "rb").read()
magic, ver, flags, symc, clsc, strsz, res, imgbase = struct.unpack_from(
    "<4sHHIIIIQ", s, 0
)
classes = [struct.unpack_from("<IIIII", s, 32 + i * 16) for i in range(clsc)]
heap = s[32 + clsc * 16 + symc * 28 : 32 + clsc * 16 + symc * 28 + strsz]


def st(o, l):
    return heap[o : o + l].decode("utf-8", "replace")


off = 32 + clsc * 16
for i in range(symc):
    dOff, dLen, kind, fl, mOff, mLen, cls, rva, sigOff, sigLen, rsv = (
        struct.unpack_from("<IHBBIHHIIHH", s, off + i * 28)
    )
    d = st(dOff, dLen)
    cn = st(classes[cls][0], classes[cls][1]) if cls < clsc else "?"
    print(f"{rva:08X} k={kind} cls={cn} {d} || {st(sigOff, sigLen)[:120]}")
