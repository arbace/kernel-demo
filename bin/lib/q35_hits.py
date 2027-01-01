#!/usr/bin/env python3
"""q35_hits.py SYSTEM.MAP PLACES SOCKET OUT.asm: count where a start under /dev/kvm comes to (there -d in_asm says nothing): at the kernel's first C function a breakpoint goes to each of the places of PLACES (an address and the byte there, a line), and out again at its first hit.
OUT.asm: the addresses, then `end`, as bin/boot-q35 writes them for TCG. QEMU is started with -S and its gdb stub on SOCKET."""
import sys, socket, os, time
y, l, s, o = sys.argv[1:]; at = {n: int(a, 16) for a, t, n in (x.split() for x in open(y))}
P = [v for v in (x.split() for x in open(l)) if len(v) == 2]; F = at['x86_64_start_kernel']; T0 = time.time()
while not os.path.exists(s) and time.time() - T0 < 20: time.sleep(.05)
c = socket.socket(socket.AF_UNIX); c.connect(s); c.settimeout(170); buf = b''
def recv():
    global buf
    while True:
        i = buf.find(b'$'); j = buf.find(b'#', i)
        if i >= 0 and j >= 0 and len(buf) >= j + 3: r = buf[i + 1:j].decode(); buf = buf[j + 3:]; c.sendall(b'+'); return r
        d = c.recv(65536)
        if not d: raise EOFError
        buf += d
def ask(x): c.sendall(b'$' + x.encode() + b'#%02x' % (sum(x.encode()) & 255)); return recv()
ask('?'); assert ask('Z1,%x,1' % F) == 'OK'; r = ask('c'); assert ask('z1,%x,1' % F) == 'OK'; bad = 0; left = set()
for a, b in P:
    a = int(a, 16)
    if ask('m%x,1' % a) != b.lower() or ask('Z0,%x,1' % a) != 'OK': bad += 1
    else: left.add(a)
print('%d places, %d not as in the image' % (len(left), bad), flush=True); hit = []; odd = 0
try:
    while True:
        r = ask('c')
        if r[0] in 'WX': break
        t = r.split('thread:')[1].split(';')[0] if 'thread:' in r else '01'; ask('Hg' + t); g_ = bytes.fromhex(ask('g')); pc = int.from_bytes(g_[128:136], 'little')
        if pc in left: left.discard(pc); hit.append(pc); ask('z0,%x,1' % pc)
        else:
            odd += 1; print('a stop at %x: %s' % (pc, r[:40]))
            if odd > 20: break
except (EOFError, ConnectionError): pass
open(o, 'w').write(''.join('%x\n' % x for x in hit) + 'end\n'); print('%d hit, %d other stops, %d s' % (len(hit), odd, time.time() - T0))
