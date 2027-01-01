# dt.py IN OUT FLASH: a device tree of -M virt,dumpdtb= with nodes of our own; and FLASH, the second flash bank (64 MiB) that stands for their registers
import struct, sys
d = open(sys.argv[1], 'rb').read(); _, tot, ost, ostr, omap, ver, lc, cpu, nstr, nst = struct.unpack('>10I', d[:40])
def text(o): return d[ostr + o:d.index(b'\0', ostr + o)].decode()
def parse(p):
    e = d.index(b'\0', p); n = d[p:e].decode(); p = (e + 4) & ~3; props, kids = {}, []
    while 1:
        t, = struct.unpack('>I', d[p:p + 4]); p += 4
        if t == 3: l, o = struct.unpack('>II', d[p:p + 8]); props[text(o)] = d[p + 8:p + 8 + l]; p = (p + 8 + l + 3) & ~3
        elif t == 1: k, p = parse(p); kids.append(k)
        elif t == 2: return (n, props, kids), p
root, _ = parse(ost + 4)
def find(pat, t=root): return next((k for k in t[2] if k[0].startswith(pat)), None)
def C(*a): return struct.pack('>%dI' % len(a), *a)
def S(*a): return b''.join(x.encode() + b'\0' for x in a)
FL = 0x04000000; REG = FL + (33 << 20)
def R(*a): return b''.join(struct.pack('>QQ', x, y) for x, y in a)
gic = find('intc'); its = find('its', gic); G = struct.unpack('>I', gic[1]['phandle'])[0]; T = struct.unpack('>I', its[1]['phandle'])[0]
gic[1].update({'msi-controller': b'', 'mbi-ranges': C(200, 32)})
add = lambda n, kids=(), **p: root[2].append((n, {k.replace('_', '-').replace('--', '#'): v for k, v in p.items()}, list(kids)))
P = 0x7000
add('pmem@78000000', compatible=S('pmem-region'), reg=R((0x78000000, 0x8000000)))
add('clock-gated', compatible=S('gated-fixed-clock'), __clock_cells=C(0), clock_frequency=C(1843200), clock_output_names=S('seventh-gated'), phandle=C(P))
add('serial@%x' % (REG + 0x50000), compatible=S('fsl,16550-FIFO64', 'ns16550a'), reg=R((REG + 0x50000, 8)), clocks=C(P))
add('msix@%x' % (FL + (34 << 20)), compatible=S('al,alpine-msix'), reg=R((FL + (34 << 20), 0x100000)), interrupt_parent=C(G), interrupt_controller=b'', msi_controller=b'', al_msi_base_spi=C(160), al_msi_num_spis=C(32))
root[2][-1][1].update({'al,msi-base-spi': root[2][-1][1].pop('al-msi-base-spi'), 'al,msi-num-spis': root[2][-1][1].pop('al-msi-num-spis')})
add('msix@%x' % (FL + (37 << 20) + 0x800000), compatible=S('al,alpine-msix'), reg=R((FL + (37 << 20) + 0x800000, 0x100000)), interrupt_parent=C(G), interrupt_controller=b'', msi_controller=b'')      # without its numbers: refused with a line
add('iommu@%x' % (FL + (35 << 20)), compatible=S('arm,mmu-500'), reg=R((FL + (35 << 20), 0x20000)), __iommu_cells=C(1), interrupts=C(0, 100, 4, 0, 101, 4), interrupt_parent=C(G)); root[2][-1][1]['#global-interrupts'] = C(1)
add('msi@%x' % (FL + (36 << 20)), compatible=S('apm,xgene1-msi'), reg=R((FL + (36 << 20), 0x900000)), msi_controller=b'', interrupt_parent=C(G), interrupts=b''.join(C(0, 110 + i, 4) for i in range(16)))
add('pcie@%x' % (FL + (48 << 20)), compatible=S('hisilicon,hip06-pcie-ecam'), device_type=S('pci'), reg=R((FL + (48 << 20), 0x100000), (FL + (50 << 20), 0x10000)), bus_range=C(0, 0), __address_cells=C(3), __size_cells=C(2), ranges=C(0x02000000, 0, FL + (52 << 20), 0, FL + (52 << 20), 0, 0x100000)); root[2][-1][1]['linux,pci-domain'] = C(7)
if find('pcie@10000000'): find('pcie@10000000')[1]['linux,pci-domain'] = C(0)
add('collector@%x' % (REG + 0x30000), [('intc-seventh', {'msi-parent': C(T, 0x7c00), 'interrupt-controller': b'', '#interrupt-cells': C(2), 'num-pins': C(32)}, [])], compatible=S('hisilicon,mbigen-v2'), reg=R((REG + 0x30000, 0x10000)))
add('iwb@%x' % (REG + 0x60000), compatible=S('arm,gic-v5-iwb'), reg=R((REG + 0x60000, 0x10000)), msi_parent=C(T, 0x7d00), interrupt_controller=b'', __interrupt_cells=C(2))
fw = find('firmware'); fw = fw or root[2].append(('firmware', {}, [])) or root[2][-1]; fw[2].append(('scm', {'compatible': S('qcom,scm-sm8550', 'qcom,scm')}, []))
strs = bytearray(); at = {}
def sid(n):
    if n not in at: at[n] = len(strs); strs.extend(n.encode() + b'\0')
    return at[n]
def emit(t):
    n = t[0].encode() + b'\0'; o = C(1) + n + bytes(-len(n) % 4)
    for k, v in t[1].items(): o += C(3, len(v), sid(k)) + v + bytes(-len(v) % 4)
    return o + b''.join(map(emit, t[2])) + C(2)
st = emit(root) + C(9); head = 40; rs = bytes(16); a = head + 16; tot = a + len(st) + len(strs)
open(sys.argv[2], 'wb').write(C(0xd00dfeed, tot, a, a + len(st), head, 17, 16, 0, len(strs), len(st)) + rs + st + strs)
f = open(sys.argv[3], 'wb'); f.truncate(64 << 20); f.seek(REG - FL + 0x50000); f.write(bytes([0, 0, 0xc2, 0, 0, 0x60, 0xb0, 0]))        # the 16550: always ready for the next byte, room to send, a line that is there
f.seek(REG - FL + 0x60080); f.write(struct.pack('<I', 3)); f.seek(REG - FL + 0x600c0); f.write(struct.pack('<I', 1)); f.seek((35 << 20) + 0x20); f.write(struct.pack('<III', 1 << 30 | 1 << 27 | 1 << 14 | 1 << 16 | 8 << 9 | 16, 3 << 28 | 1, 0x7555)); f.close()      # the SMMU: stage 1, one context interrupt, 16 streams, one context, 48 bits
