# plant.py SEED N: N places drawn by the seed in functions of net/ that only this program enters, each an instruction the control start did translate; every third a number raised by one, the others a condition turned round. S/pl/K/what: offset in vmlinux, old, new bytes
# From the environment: S, the scratch folder (env.sh), with all/r1.asm of the control start (A=1 run.sh all CPIO r1); RUNG, the kernel (vmlinux, System.map); HAVE, a JSON list of [unit, function, bytes], those entered before;
# REACH, one of [[unit, function, bytes], address or null] for all of the kernel's; ENTERED, that kernel's entered.tsv (default: alp-8's in results/)
import sys,os,json,re,random,subprocess
if lack:=[k for k in ('S','RUNG','HAVE','REACH') if k not in os.environ]: sys.exit('plant.py: not set: '+' '.join(lack))
E=os.environ; G=E['RUNG']+'/'; V=G+'vmlinux'; H=E['S']+'/'; T=E.get('ENTERED',os.path.dirname(os.path.abspath(__file__))+'/../../../results/k4/boots/alp-8/entered.tsv')
seed,n=int(sys.argv[1]),int(sys.argv[2]); R=lambda f:[l.rstrip('\n').split('\t') for l in open(f) if l.strip() and l[0] not in ';#']
have={tuple(k) for k in json.load(open(E['HAVE']))}; w=json.load(open(E['REACH']))
rust={(r[0],r[1],int(r[3])) for r in R(T)[1:] if r[1]!='-' and r[2]=='rust'}
hit={int(l,16) for l in open(H+'all/r1.asm') if re.fullmatch('[0-9a-f]{8,16}',l.strip())}
F=sorted({(tuple(k),x) for k,x in w if x is not None and tuple(k) in rust and tuple(k) not in have and k[0].startswith('net__') and x in hit}); print(len(F),'functions to draw from')
S=[l.split() for l in subprocess.run(['readelf','-SW',V],capture_output=True,text=True).stdout.replace('[ ','[').splitlines() if ' PROGBITS ' in l]; S=[(int(s[3],16),int(s[4],16),int(s[5],16)) for s in S]
off=lambda a:next(o+a-b for b,o,z in S if b<=a<b+z)
A=sorted(int(l.split()[0],16) for l in open(G+'System.map') if l.split()[1] in 'tT'); import bisect
r=random.Random(seed); r.shuffle(F); k=0; B=open(V,'rb')
for (key,x) in F:
    if k==n: break
    e=A[bisect.bisect_right(A,x)]; D=subprocess.run(['objdump','-d','--no-show-raw-insn',f'--start-address={x}',f'--stop-address={e}',V],capture_output=True,text=True).stdout.splitlines()
    I=[(int(m[1],16),m[2]) for l in D if (m:=re.match(r'\s*([0-9a-f]+):\s+(.*)',l))]; kind='number' if k%3==2 else 'condition'; c=[]
    for j,(a,t) in enumerate(I):
        if a not in hit or j+1>=len(I): continue
        L=I[j+1][0]-a; B.seek(off(a)); b=B.read(L)
        if kind=='condition':
            if L==2 and 0x70<=b[0]<=0x7f: c.append((a,t,b,bytes([b[0]^1,b[1]])))
            elif L==6 and b[0]==0x0f and 0x80<=b[1]<=0x8f: c.append((a,t,b,bytes([0x0f,b[1]^1])+b[2:]))
        elif (m:=re.match(r'(mov[lqwb]?|movabs|cmp[lqwb]|and[lqwb]?|or[lqwb]?)\s+\$0x([0-9a-f]+),',t)) and int(m[2],16)<0x7f:
            v=int(m[2],16); p=[q for q in (L-1,L-4,L-8,L-2) if 0<q<L and b[q]==v and not any(b[q+1:])]
            if p: q=p[0]; c.append((a,t,b,b[:q]+bytes([v+1])+b[q+1:]))
    if not c: continue
    a,t,b,nb=r.choice(c); k+=1; d=H+'pl/%02d'%k; os.makedirs(d,exist_ok=True); s=f'{off(a)}\t{b.hex()}\t{nb.hex()}\t{key[0]}\t{key[1]}\t{kind}\t{t}\t+{a-x:#x}'; open(d+'/what','w').write(s+'\n'); print('%02d'%k,s)
