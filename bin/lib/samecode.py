"""samecode.py A B: two links of the same objects under other names (vmlinux.unstripped, System.map beside them): every loaded section but kallsyms' tables is the same, word for word, once each
address is read as (object's symbol, distance): what differs must be an address's own field. Prints the counts; what isn't explained is listed, status 1."""
import bisect,collections,re,struct,sys
def elf(d):
    b=open(d+'/vmlinux.unstripped','rb').read(); so=struct.unpack_from('<Q',b,40)[0]; n,si=struct.unpack_from('<HH',b,60); H=[struct.unpack_from('<IIQQQQIIQQ',b,so+64*i) for i in range(n)]
    nm=lambda k,o:b[H[k][4]+o:b.index(b'\0',H[k][4]+o)].decode(); S={}
    for i,h in enumerate(H):
        if h[2]&2: S[nm(si,h[0])]=(h[3],h[5],h[1],b[h[4]:h[4]+h[5]] if h[1]!=8 else None)
    y=next(h for h in H if h[1]==2); Y=[]
    for t in struct.iter_unpack('<IBBHQQ',b[y[4]:y[4]+y[5]]):
        if t[3] not in(0,0xfff1) : Y.append((nm(y[6],t[0]),t[1],t[2],t[4],t[5]))
    return S,Y
A,YA=elf(sys.argv[1]); B,YB=elf(sys.argv[2])
norm=lambda n:re.sub(r'\.(isra|rust)\.0$','',n)
print('sections',list(A)==list(B),'symbols',len(YA),len(YB))
# a symbol's fellow: the same section, kind and size, the name but for .isra.0/.rust.0 and a static's number; several such by their addresses
def keyed(Y):
    r=collections.defaultdict(list)
    for t in Y:
        if t[0] not in('$x','$d') and not t[0].startswith('kallsyms_'): r[re.sub(r'\.\d+$','',norm(t[0])),t[1]&15,t[2],t[4]].append((t[3],t[0]))
    return {k:sorted(v) for k,v in r.items()}
KA,KB=keyed(YA),keyed(YB); odd=[(k,len(KA.get(k,())),len(KB.get(k,()))) for k in KA.keys()|KB.keys() if len(KA.get(k,()))!=len(KB.get(k,()))]
Z=[(x[1],y[1],x[0],y[0]) for k in KA for x,y in zip(KA[k],KB.get(k,()))]; other=[(a,b) for a,b,_,_ in Z if a!=b]
print('symbols without a fellow',len(odd),odd[:6]); k=collections.Counter('isra' if b==norm(a)+'.isra.0' else 'other' for a,b in other); print('other names',dict(k),[x for x in other if x[1]!=norm(x[0])+'.isra.0'][:12])
sh=collections.defaultdict(collections.Counter)
sec=sorted((v[0],v[0]+v[1],n) for n,v in A.items())
for _,_,x,y in Z: sh[x][y-x]+=1
bad=[(hex(x),dict(c)) for x,c in sh.items() if len(c)>1]; print('addresses that went two ways',len(bad),bad[:3])
P=sorted(sh); D=[sh[p].most_common(1)[0][0] for p in P]
print('shifts',collections.Counter(D).most_common(8))
steps=[(hex(P[i]),D[i-1],D[i]) for i in range(1,len(P)) if D[i]!=D[i-1]]; print('they change at',steps[:20])
def shift(x):
    i=bisect.bisect_right(P,x)-1; r={D[i]}
    if i+1<len(P): r.add(D[i+1])
    if i>0: r.add(D[i-1])
    return r
def kall(S,Y):
    m={n:v for n,_,_,v,_ in Y if n.startswith('kallsyms_')}; lo=min(m['kallsyms_num_syms'],m['kallsyms_names']); hi=min(v for n,_,_,v,s in Y if v>m['kallsyms_seqs_of_names']); return lo,hi
ka,kb=kall(A,YA),kall(B,YB); print('kallsyms',[hex(x) for x in ka+kb],ka[1]-ka[0],kb[1]-kb[0])
def adrp(w,pc): i=(w>>29&3)|(w>>5&0x7ffff)<<2; i-=(i>>20&1)<<21; return (pc&~0xfff)+(i<<12)
def tail(a,b):
    # behind kallsyms' tables: a piece for each stretch that moved by one distance; where it grows, what is between is filling, and must be 0
    cut=[(ka[1],kb[1]-ka[1])]+[(int(x,16),d) for x,_,d in steps if ka[1]<int(x,16)<a[0]+a[1] and d!=kb[1]-ka[1]]; r=[]
    for i,(x,d) in enumerate(cut):
        e,f=(cut[i+1][0],cut[i+1][0]+cut[i+1][1]) if i+1<len(cut) else (a[0]+a[1],b[0]+b[1]); l,m=e-x,f-x-d; k=min(l,m)
        assert not any(a[3][x+k-a[0]:e-a[0]]) and not any(b[3][x+d+k-b[0]:f-b[0]]),(hex(x),l,m); r.append((x,k,x+d,k)); print('  .rodata behind kallsyms: %d bytes at %x moved by %d, filling %d and %d'%(k,x,d,l-k,m-k))
    return r
def relr(b):
    r=[]; at=0
    for (w,) in struct.iter_unpack('<Q',b):
        if not w&1: r.append(w); at=w+8
        else: r+=[at+8*i for i in range(63) if w>>i+1&1]; at+=8*63
    return r
C=collections.Counter(); left=[]; SH=set(D)
for n in A:
    if n not in B: left.append(n); continue
    a,b=A[n],B[n]
    if a[3] is None: C['nobits '+('same' if a[1]==b[1] else 'OTHER')]+=1; continue
    if n=='.relr.dyn':
        x,y=relr(a[3]),relr(b[3]); ok=len(x)==len(y) and all(q-p in shift(p) for p,q in zip(x,y)); C['places in .relr.dyn, each moved as its symbol' if ok else 'OTHER .relr.dyn']+=len(x); ok or left.append((n,len(x),len(y))); continue
    if n=='.notes':
        p=[i for i in range(len(a[3])) if a[3][i]!=b[3][i]]; C['bytes of the build id in .notes']+=20; (len(a[3])==len(b[3]) and 'GNU' in a[3][p[0]-4:p[0]].decode('latin-1') and p[-1]-p[0]<20) or left.append((n,p)); continue
    pieces=[(a[0],a[1],b[0],b[1])]
    if n=='.rodata': pieces=[(a[0],ka[0]-a[0],b[0],kb[0]-b[0]),*tail(a,b)]
    for x,l,y,m in pieces:
        if l!=m: left.append((n,'length',l,m)); continue
        p,q=a[3][x-a[0]:x-a[0]+l],b[3][y-b[0]:y-b[0]+l]
        if p==q: C['same bytes: '+n]+=l; continue
        code=n in('.text','.init.text','.exit.text','.head.text','.rodata.text')
        h=-x%4 if n=='.rodata' else 0
        if p[:h]!=q[:h]: left.append((n,'head'))
        for i in range(h,(l-h&~3)+h,4):
            if p[i:i+4]==q[i:i+4]: continue
            u,v=struct.unpack_from('<I',p,i)[0],struct.unpack_from('<I',q,i)[0]; pa,pb=x+i,y+i; w=None
            if code:
                if u&0x9f00001f==v&0x9f00001f and u&0x9f000000==0x90000000:
                    d=adrp(v,pb)-adrp(u,pa); w='adrp' if any(d in (s&~0xfff,(s&~0xfff)+0x1000,(s+0xfff)&~0xfff) for s in SH) else None
                elif (u^v)&~(0xfff<<10)==0 and (u&0x7f800000==0x11000000 or u&0x3b000000==0x39000000):
                    z=0 if u&0x7f800000==0x11000000 else u>>30; d=((v>>10&0xfff)-(u>>10&0xfff)<<z)%4096; w='low 12 bits' if any(s%4096==d for s in SH) else None
                elif u&0x7c000000==0x14000000 and v&0xfc000000==u&0xfc000000: w='branch'
            if w is None:
                d=(v-u+(pb-pa))&0xffffffff
                if any((s&0xffffffff)==d for s in SH): w='32 bits relative'
                elif any((s&0xffffffff)==(v-u)&0xffffffff for s in SH): w='address or offset'
            C[(w or 'OTHER')+' in '+n]+=1
            if w is None: left.append((n,hex(pa),hex(u),hex(v)))
        if p[(l-h&~3)+h:]!=q[(l-h&~3)+h:]: left.append((n,'tail'))
for k,v in sorted(C.items()): print('  %9d %s'%(v,k))
print('not explained',len(left),left[:30]); sys.exit(bool(left or odd))
