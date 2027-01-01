"""stack.py C.o OURS.o [...]: the bytes of stack that each function of two objects of one unit takes, gcc's and rustc's (plan/STACK.md); x86-64 and arm64.
A line a function: object, function, C's frame, ours, then the two again with the functions counted that the other object does not have (inlined there).
The stack pointer is followed from a function's first instruction along every path of llvm-objdump's text ($KD_OBJDUMP). Nothing is built or run."""
import os, re, sys, subprocess, collections, bisect
OBJ=os.environ.get('KD_OBJDUMP','llvm-objdump')
class F:
    __slots__='name addr size sec depth calls ind alloca align odd n probe last'.split()
def lastname(n):
    n=re.sub(r'\.(cold|part|isra|constprop|llvm)\b.*','',n) if not n.startswith('_R') else n
    if n.startswith('_R'):
        i=len(n); best=None
        # path components: digits, optional _, name
        n=re.sub(r'Cs[0-9A-Za-z]+_(?=\d)','',n[2:],count=1); j=0; last=n
        for m in re.finditer(r'(\d+)_?',n):
            if m.start()<j: continue
            a=int(m[1]); s=m.end(1)
            if n[s:s+1]=='_': s+=1
            if a and s+a<=len(n): last=n[s:s+a]; j=s+a
        return last
    return n
def symbols(path):
    """functions: (section index, value, size, name), and the file each local stands under"""
    out=subprocess.run(['readelf','-sW',path],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True).stdout
    r=[]; f=None
    for l in out.splitlines():
        x=l.split()
        if len(x)<8 or not x[0][:-1].isdigit(): continue
        if x[3]=='FILE': f=x[7]; continue
        if x[3] in('FUNC','NOTYPE') and x[6].isdigit(): r.append((int(x[6]),int(x[1],16),int(x[2],0),x[7],x[3],x[4],f if x[4]=='LOCAL' else None))
    return r
def sections(path):
    out=subprocess.run(['readelf','-SW',path],stdout=subprocess.PIPE,text=True).stdout; r={}
    for m in re.finditer(r'\[\s*(\d+)\] (\S+)\s+\S+\s+([0-9a-f]+) ([0-9a-f]+) ([0-9a-f]+) \S+\s+(\w*)',out): r[int(m[1])]=(m[2],int(m[3],16),int(m[5],16),m[6])
    return r
num=lambda s:int(s.replace('#',''),0)
def x86(op,a,st):
    """st=(sp, bp or None, flags) -> new st; flags: 1 alloca, 2 aligned by and, 4 not understood"""
    sp,bp,fl=st
    if op.startswith('push'): return (sp+8,bp,fl)
    if op.startswith('pop'): return (sp-8,None if a=='%rbp' else bp,fl)
    if op.startswith('leave'): return (bp-8 if bp is not None else 0,None,fl)
    if op.startswith('call') or not a: return st
    if a.endswith('%rsp'):
        src=a[:a.rfind(',')] if ',' in a else ''
        if op.startswith('cmp') or op.startswith('test'): return st
        if src.startswith('$'):
            v=num(src[1:]); v=v-(1<<64) if v>=1<<63 else v
            if op.startswith('sub'): return (sp+v,bp,fl)
            if op.startswith('add'): return (sp-v,bp,fl)
            if op.startswith('and'): return (sp+(-v if v<0 else 0)-8 if -v>8 else sp,bp,fl|2)
            return (sp,bp,fl|4)
        if op.startswith('lea'):
            m=re.fullmatch(r'(-?0x[0-9a-f]+|-?\d+)?\((%\w+)\)',src)
            if m and m[2]=='%rsp': return (sp-num(m[1] or '0'),bp,fl)
            if m and m[2]=='%rbp' and bp is not None: return (bp-num(m[1] or '0'),bp,fl)
            return (sp,bp,fl|1)
        if op.startswith('mov'):
            if src=='%rbp' and bp is not None: return (bp,bp,fl)
            return (sp,bp,fl|1)
        if op.startswith(('sub','add')): return (sp,bp,fl|1)
        return (sp,bp,fl|4)
    if a=='%rsp, %rbp' and op.startswith('mov'): return (sp,sp,fl)
    if a.endswith('%rbp') and not op.startswith(('cmp','test')): return (sp,None,fl)
    return st
def a64(op,a,st):
    sp,bp,fl=st
    m=re.search(r'\[sp, #(-?0x[0-9a-f]+|-?\d+)\]!$',a)
    if m: return (sp-num(m[1]),bp,fl)
    m=re.search(r'\[sp\], #(-?0x[0-9a-f]+|-?\d+)$',a)
    if m: return (sp-num(m[1]),bp,fl)
    if a.startswith('sp, '):
        m=re.fullmatch(r'sp, (sp|x29), #(0x[0-9a-f]+|\d+)(?:, lsl #(\d+))?.*',a)
        if m:
            v=num(m[2])<<int(m[3] or 0); base=sp if m[1]=='sp' else bp
            if base is None: return (sp,bp,fl|4)
            return (base+v if op=='sub' else base-v,bp,fl)
        if op=='mov':
            if a=='sp, x29' and bp is not None: return (bp,bp,fl)
            return (sp,bp,fl|1)
        if op=='and': return (sp+48,bp,fl|2)
        if op in('sub','add'): return (sp,bp,fl|1)
        return st
    if op=='mov' and a.startswith('x29, sp'): return (sp,sp,fl)
    m=re.fullmatch(r'x29, sp, #(0x[0-9a-f]+|\d+)',a)
    if m and op=='add': return (sp,sp-num(m[1]),fl)
    return st
def analyse(path,want=None,window=()):
    secs=sections(path); syms=symbols(path); arch='a64' if b'\xb7\x00'==open(path,'rb').read(20)[18:20] else 'x86'
    linked=open(path,'rb').read(17)[16]!=1
    base={i:(s[1] if linked else (i<<40)) for i,s in secs.items()}; byname={s[0]:i for i,s in secs.items()}
    starts=collections.defaultdict(list); glob={}
    for sec,v,size,n,t,b,f in syms:
        if sec not in secs or 'X' not in secs[sec][3]: continue
        ad=v if linked else base[sec]+v
        if n.startswith(('$','.L','__pfx_','__cfi_')): continue
        starts[ad].append((t!='FUNC',n.startswith('_R'),b=='LOCAL',n,size,f)); glob.setdefault(n,ad)
    addrs=sorted(starts); res={}
    def func(a):
        i=bisect.bisect_right(addrs,a)-1
        return addrs[i] if i>=0 else None
    step=x86 if arch=='x86' else a64
    name={a:min(v)[3] for a,v in starts.items()}
    # cold parts belong to their function: by jumps
    def resolve(t):
        if isinstance(t,tuple):
            m=re.match(r'(.*?)([-+]0x[0-9a-f]+)?$',t[1]); s,ad=m[1],int(m[2] or '0',16)
            if arch=='x86' and ('PC32' in t[2] or 'PLT32' in t[2]): ad+=4
            if s in byname: return base[byname[s]]+ad
            if s in glob: return glob[s]+ad
            return 'ext:'+s
        return t
    cold={}
    for a,n in name.items():
        if '.cold' in n: cold[a]=n
    def stream(only=None):
        p=subprocess.Popen([OBJ,'-d','-r','--no-show-raw-insn','-z',*window,path],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True)
        cur=[]; sec=None
        lastf=None; nextb=0; ins_last=None
        for l in p.stdout:
            if l.startswith('Disassembly of section '):
                sec=byname.get(l[23:].strip().rstrip(':')); off=0 if linked else base.get(sec,0); nextb=-1; continue
            c=l[:1]
            if c=='\t' or 'R_' in l[:60] and re.match(r'\s*[0-9a-f]+:\s+R_',l):
                m=re.match(r'\s*([0-9a-f]+):\s+R_\S+\s+(\S+)',l)
                if m and ins_last is not None: ins_last[3]=('r',m[2],l)
                continue
            m=re.match(r'\s*([0-9a-f]+):\s+(\S+)(?:\s+(.*?))?\s*$',l)
            if not m: continue
            a=int(m[1],16)+off; op=m[2]; ar=m[3] or ''
            if op in('lock','rep','repne','data16','notrack','cs','ds','addr32','bnd'):
                x=ar.split(None,1); op=x[0] if x else op; ar=x[1] if len(x)>1 else ''
            t=None
            mt=re.search(r'0x([0-9a-f]+) <[^>]*>$',ar)
            if mt: t=int(mt[1],16)+off
            ar=re.sub(r'\s*(<[^>]*>|//.*|# .*)$','',ar).strip()
            f=func(a) if a>=nextb or a<(lastf or 0) or lastf is None else lastf
            if f is None: ins_last=None; continue
            if f!=lastf:
                if cur and (only is None or lastf in only): yield lastf,cur
                cur=[]; i=bisect.bisect_right(addrs,f); nextb=addrs[i] if i<len(addrs) else 1<<70; lastf=f
            ins_last=[a,op,ar,t]; cur.append(ins_last)
        if cur and (only is None or lastf in only): yield lastf,cur
        p.wait()
    code=dict(stream(set(cold))) if cold else {}
    for f,L0 in stream():
        if f in cold or (want and not want(name[f])): continue
        L=list(L0); got=set()
        for i in L0:
            if i[3] is not None and i[1][0] in 'jbct':
                t=resolve(i[3]); g=func(t) if isinstance(t,int) else None
                if g in cold and g not in got and i[1][:4] not in('call','bl'): got.add(g); L+=code.get(g,[])
        idx={i[0]:k for k,i in enumerate(L)}; st={}; todo=[(0,(0,None,0))]; mx=0; fl=0; calls=[]; seen_calls=set(); indj=None; ind=[]
        def run():
            nonlocal mx,fl,indj
            while todo:
                k,s=todo.pop()
                while True:
                    if k>=len(L): break
                    o=st.get(k)
                    if o is not None:
                        if o[0]>=s[0]: break
                        if s[0]-o[0]>1<<16 or len(st)>4*len(L)+100: break
                        if cnt[k]>3: fl|=8; break
                    cnt[k]+=1; st[k]=s
                    a,op,ar,t=L[k]; t=resolve(t) if t is not None else None
                    if arch=='x86':
                        call=op.startswith('call'); jmp=op.startswith('jmp'); cond=op[0]=='j' and not jmp or op.startswith('loop'); ret=op.startswith('ret') or op in('iretq','sysretq','ud2','ud1l','int3','ud1q'); 
                        regj=ar.startswith('*')
                    else:
                        call=op in('bl','blr','blraaz','blrab','blraa'); jmp=op in('b','br'); cond=op.startswith(('b.','cbz','cbnz','tbz','tbnz')); ret=op in('ret','eret','retaa','retab','udf'); regj=op in('blr','br')
                    if call:
                        if regj or t is None: ind.append(s[0])
                        else: calls.append((s[0],t))
                    elif jmp or cond:
                        if regj:
                            if s[0]>0 or arch=='a64' and False: indj=s
                            else: (ind.append(0), None)
                            if s[0]==0: indj=indj or s
                        elif isinstance(t,int) and t in idx: todo.append((idx[t],s))
                        elif t is not None: calls.append((s[0],t))
                        if jmp: break
                    elif ret: break
                    n=step(op,ar,s)
                    mx=max(mx,n[0]); fl|=n[2]
                    if n[0]<0: n=(0,None,n[2]|4); fl|=4
                    if k+1>=len(L): break
                    if arch=='x86' and op=='ud2': break
                    k+=1; s=n
        cnt=collections.Counter(); run()
        guard=0
        nop=lambda i: i[1].startswith(('nop','int3','xchgw','ud2')) and i[1]!='ud2' or (i[1]=='brk')
        while len(st)<len(L):
            k=next((k for k in range(len(L)) if k not in st and not nop(L[k])),None)
            if k is None or guard>2000: break
            guard+=1
            if indj is None:
                c=collections.Counter(s[0] for s in st.values()); d=c.most_common(1)[0][0]; s=next(x for x in st.values() if x[0]==d)
            else: s=indj
            todo.append((k,(s[0],s[1],s[2]))); run()
            if k not in st: st[k]=s
        r=F(); r.name=name[f]; r.addr=f; r.size=len(L); r.depth=mx; r.calls=sorted(set(calls),key=str); r.ind=max(ind,default=None); r.alloca=bool(fl&1); r.align=bool(fl&2); r.odd=bool(fl&12); r.n=len(L); r.last=L0[-1][0]; r.sec=secs[f>>40][0] if not linked else None; r.probe=starts[f][0][5]
        res[f]=r
    return res,name,func
def load(p):
    G={}
    res,name,func=analyse(p)
    for r in res.values():
        q=lastname(r.name); g=G.setdefault(q,[0,[]]); g[0]=max(g[0],r.depth)
        for d,t in r.calls:
            if isinstance(t,int) and func(t) in res: g[1].append((d,lastname(name[func(t)])))
    return G
def eff(G,other):
    m={}
    def e(q,on=()):
        if q in m: return m[q]
        x=G[q][0]
        for d,c in G[q][1]:
            if c in G and c not in other and c not in on and c!=q: x=max(x,d+8+e(c,on+(q,)))
        m[q]=x; return x
    return {q:e(q) for q in G}
if __name__=='__main__':
    p=sys.argv[1:]
    if not p or len(p)%2: sys.exit(__doc__)
    for c,o in zip(p[::2],p[1::2]):
        a,b=load(c),load(o); x,y=eff(a,b),eff(b,a)
        for q in sorted(set(a)&set(b)): print(os.path.basename(o)[:-2],q,a[q][0],b[q][0],x[q],y[q],sep='\t')
