# SPDX-License-Identifier: MIT OR GPL-2.0-only
# Copyright (c) the Arbace authors
# keys.py: an RSA key of 1024 bits, drawn by a fixed seed: its private and public DER forms (PKCS #1) as C arrays. For the demo's tests only, no secret.
import random
r=random.Random(1228)
def prime(n):
    while 1:
        p=r.getrandbits(n)|1|3<<(n-2)
        if p%65537!=1 and all(pow(r.randrange(2,p-1),p-1,p)==1 for _ in range(20)): return p
p,q=prime(512),prime(512); p,q=max(p,q),min(p,q); n=p*q; e=65537; d=pow(e,-1,(p-1)*(q-1))
def tl(t,b): return bytes([t])+(bytes([len(b)]) if len(b)<128 else bytes([0x81,len(b)]) if len(b)<256 else b'\x82'+len(b).to_bytes(2,'big'))+b
num=lambda v: tl(2,v.to_bytes(v.bit_length()//8+1,'big'))
print('/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */')
for name,b in (('rsa_priv',tl(0x30,b''.join(map(num,(0,n,e,d,p,q,d%(p-1),d%(q-1),pow(q,-1,p)))))),('rsa_pub',tl(0x30,num(n)+num(e)))): print('static const u8 %s[] = { %s };'%(name,', '.join(map(str,b))))
