"""Prints headers, sections (with entropy), imports and version info of PE files."""
import math, sys, time
import pefile

def entropy(d):
    if not d: return 0
    n = len(d); return -sum(c/n*math.log2(c/n) for c in (d.count(bytes([i])) for i in range(256)) if c)

for f in sys.argv[1:]:
    p = pefile.PE(f)
    h = p.FILE_HEADER; o = p.OPTIONAL_HEADER
    print(f"== {f}\n   time {time.strftime('%Y-%m-%d %H:%M:%S', time.gmtime(h.TimeDateStamp))} (0x{h.TimeDateStamp:08x}) base {o.ImageBase:x} entry {o.AddressOfEntryPoint:x} subsys {o.Subsystem} size {o.SizeOfImage:x}")
    for s in p.sections:
        print(f"   {s.Name.rstrip(bytes(1)).decode('latin1'):9} va {s.VirtualAddress:8x} vs {s.Misc_VirtualSize:8x} raw {s.PointerToRawData:8x} rs {s.SizeOfRawData:8x} ent {entropy(s.get_data()):.2f} fl {s.Characteristics:08x}")
    for i in getattr(p, 'DIRECTORY_ENTRY_IMPORT', []):
        names = [(x.name or b'#%d' % (x.ordinal or 0)).decode() for x in i.imports]
        print(f"   {i.dll.decode()}: {len(names)}: {' '.join(names[:12])}{' ...' if len(names) > 12 else ''}")
