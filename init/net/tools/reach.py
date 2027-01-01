# reach.py HITS|ASM..: the Rust functions of net/ in alp-8 that nothing entered so far (HAVE), and what these files add. LEFT=file: the list written there
import sys,os,json,re,collections
if lack:=[k for k in ('HAVE','REACH') if k not in os.environ]: sys.exit('reach.py: not set: '+' '.join(lack)+' (plant.py says what they are)')
E=os.environ; T=E.get('ENTERED',os.path.dirname(os.path.abspath(__file__))+'/../../../results/k4/boots/alp-8/entered.tsv'); w=json.load(open(E['REACH'])); have={tuple(k) for k in json.load(open(E['HAVE']))}
R=lambda f:[l.rstrip('\n').split('\t') for l in open(f) if l.strip() and l[0] not in ';#']
rust={(r[0],r[1],int(r[3])) for r in R(T)[1:] if r[1]!='-' and r[2]=='rust'}
net={k for k in rust if k[0].startswith('net__') or k[0]=='drivers__net__netkit'}; at=collections.defaultdict(set)
for k,x in w:
    if tuple(k) in rust and x is not None: at[x].add(tuple(k))
got=set()
for f in sys.argv[1:]:
    e=set()
    for l in open(f):
        l=l.strip()
        if re.fullmatch('[0-9a-f]{8,16}',l): e|=at.get(int(l,16),set())
    n=e-have-got; print(os.path.basename(f),'entered',len(e),'net',len(e&net),'new',len(n),'new in net',len(n&net)); got|=e
now=have|got; C=collections.Counter
print('net: %d functions in %d units; before %d in %d units; now %d in %d; all the kernel: before %d now %d'%(len(net),len({k[0] for k in net}),len(net&have),len({k[0] for k in net&have}),len(net&now),len({k[0] for k in net&now}),len(rust&have),len(rust&now)))
if os.environ.get('LEFT'):
    d=collections.defaultdict(list)
    for k in sorted(net-now): d[k[0]].append(k[1])
    T=C(k[0] for k in net); open(os.environ['LEFT'],'w').write(''.join('%s\t%d of %d\t%s\n'%(u,len(v),T[u],' '.join(v)) for u,v in sorted(d.items(),key=lambda x:-len(x[1]))))
