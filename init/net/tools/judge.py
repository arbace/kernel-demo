# judge.py OURS C C..: lines of OURS that differ from the first C where the other Cs do not
import sys, difflib, re, os
def rd(f):
    L=[l.rstrip('\r\n') for l in open(f,errors='replace')]; i=next((k for k,l in enumerate(L) if l.startswith('init: begins')),0); return [l for l in L[i:] if not re.search(r'tsc:|clocksource|^kernel: random:',l)]
def pairs(x,y):
    out=[]
    for t,i,j,u,v in difflib.SequenceMatcher(None,x,y,False).get_opcodes():
        if t!='equal':
            for n in range(max(j-i,v-u)): out.append((i+n if i+n<j else None,u+n if u+n<v else None,i))
    return out
o=rd(sys.argv[1]); C=[rd(f) for f in sys.argv[2:]]; c=C[0]; v=set()
key=lambda p:p[0] if p[0] is not None else ('+',p[2])
for k in C[1:]: v|={key(p) for p in pairs(c,k)}
def part(i):
    while i>0 and not re.match(r'init: part \w+$',c[min(i,len(c)-1)]): i-=1
    return c[i][11:]
w=pairs(c,o); q=[p for p in w if key(p) not in v]
print('%s: lines %d; C varies in %d, ours differs in %d, of them %d where no C does'%(sys.argv[1].split('/')[-1],len(c),len(v),len(w),len(q)))
for i,j,b in q[:int(os.environ.get('N','20'))]:
    x=c[i] if i is not None else '(none)'; y=o[j] if j is not None else '(none)'; p=next((q for q in range(min(len(x),len(y))) if x[q]!=y[q]),0); p=max(0,p-50) if p>80 else 0
    print('  [%s] C: %s | ours: %s'%(part(b),(x[:30]+'..' if p else '')+x[p:p+110],y[p:p+110]))
