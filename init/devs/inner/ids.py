# SPDX-License-Identifier: MIT OR GPL-2.0-only
# Copyright (c) the Arbace authors
# ids.py SYSTEM.MAP VMLINUX BUILTIN.MODINFO: the numbers (vendor, device, class) for which this kernel has a fixup or a serial driver, as a C table: facts of the interface, read from the build (init/devs/inner.sh makes ids.h with it, beside the module; never committed)
import sys,struct,re
sym={l.split()[2]:int(l.split()[0],16) for l in open(sys.argv[1])}
f=open(sys.argv[2],'rb'); h=f.read(64); off,=struct.unpack_from('<Q',h,32); es,n=struct.unpack_from('<HH',h,54); f.seek(off); P=[struct.unpack_from('<IIQQQQQQ',f.read(es)) for _ in range(n)]
def at(a,z):
    for t,_,o,v,_,fs,_,_ in P:
        if t==1 and v<=a<v+fs: f.seek(o+a-v); return f.read(z)
out={}
for s in ('early','header','final','enable','resume','suspend','resume_early','suspend_late'):
    a,b=sym['__start_pci_fixups_'+s],sym['__end_pci_fixups_'+s]
    for i in range(0,b-a,20 if (b-a)%20==0 and (b-a)%16 else 16):
        d=at(a+i,16); v,e,c,sh=struct.unpack_from('<HHII',d); out[(v if v!=0xffff else 0x1af5,e if e!=0xffff else 0x0777,0 if c==0xffffffff else (c<<sh)&0xffffff)]=1
print('/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */')
print('static const struct { u16 v, d; u32 c; } fixed[] = {'); L=sorted(out)
for i in range(0,len(L),10): print(' '.join('{0x%x,0x%x,0x%x},'%x for x in L[i:i+10]))
print('};\n/* the serial cards: vendor, device, their subsystem, whether their registers are in memory */\nstatic const struct { u16 v, d, sv, sd; u8 m; } cards[] = {'); S={}
for a in re.findall(rb'(8250_\w+|serial_\w+)\.alias=pci:v([0-9A-F]{8}|\*)d([0-9A-F]{8}|\*)sv([0-9A-F]{8}|\*)sd([0-9A-F]{8}|\*)bc(..|\*)sc(..|\*)i',open(sys.argv[3],'rb').read()):
    x=[int(y,16) if y!=b'*' else None for y in a[1:]]
    if x[0] is not None and x[1] is not None: S[(x[0],x[1],x[2] if x[2] is not None else 1,x[3] if x[3] is not None else 1,int(a[0]!=b'8250_pci'))]=1
S=sorted(S)
for i in range(0,len(S),8): print(' '.join('{0x%x,0x%x,0x%x,0x%x,%d},'%x for x in S[i:i+8]))
print('};')
