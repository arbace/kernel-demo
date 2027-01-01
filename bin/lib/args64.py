"""args64.py LIST OUT [JOBS]: arm64's: what LLVM did to the arguments and the result of the static functions of LIST's units (unit, gcc's .o, ours, the text; llvm_args.py). OUT/ID.args: `changed` or
`unread`, a function, what; bin/lib/named64.py names by it. Each text is compiled once more, by the options below, with LLVM's last IR beside the object, and the object must be the one that stands
beside the text (ID.o), but for the names of constants without one, which rustc makes of the crate where it writes IR and of the bytes where not. A unit that is there is not made again.
args64.py --record OUT FILE: all of OUT in one file, sorted; of a unit of HIDDEN the number alone.
RUSTC (1.99.1, the pinned one) and SYSROOT64 (core for aarch64-unknown-none-softfloat, built from its own source). Status 1: a unit refused, or another object"""
import concurrent.futures as cf,os,re,struct,subprocess,sys
sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import llvm_args
HIDDEN='lib-vsprintf','arch-x86-kernel-e820'
OPTS=['-Cllvm-args=-force-attribute=null_pointer_is_valid','-Zmerge-functions=disabled','-Zcross-crate-inline-threshold=always','--edition','2024','--crate-type','lib','--target','aarch64-unknown-none-softfloat']
for x in 'target-feature=-strict-align','panic=abort','codegen-units=1','opt-level=2','relocation-model=static','force-frame-pointers=y','force-unwind-tables=no': OPTS+=['-C',x]
def own_name(s):
    """C's name in rustc's name of a crate's own item, or ''"""
    m=re.match(r'_RNvCs[0-9A-Za-z]*_(\d+)_?',s); m=m and re.match(r'(\d+)_?(\w+)$',s[m.end()+int(m[1]):])
    return m[2] if m and int(m[1])==len(m[2]) and not m[2].startswith('c2r_') else ''
def body(p):
    """what an object says: each section's name, kind, flags and bytes, each symbol; constants without a name have none here"""
    b=open(p,'rb').read(); so=struct.unpack_from('<Q',b,40)[0]; n,si=struct.unpack_from('<HH',b,60); H=[struct.unpack_from('<IIQQQQIIQQ',b,so+64*i) for i in range(n)]; r=[]
    nm=lambda k,o:re.sub(rb'\.L(anon|alloc)[._][0-9a-f]{32}(\.\d+)?',b'.Lx',b[H[k][4]+o:b.index(b'\0',H[k][4]+o)])
    for h in H:
        d=b'' if h[1] in (0,3,8) else b[h[4]:h[4]+h[5]]
        if h[1]==2: d=[(nm(h[6],y[0]),)+y[1:] for y in struct.iter_unpack('<IBBHQQ',d)]
        r.append((nm(si,h[0]),h[1],h[2],0 if h[1]==3 else h[5],h[6:],d))
    return r
def one(a):
    i,t,out=a; r='%s/%s.args'%(out,i); o,ll='%s/%s.t.o'%(out,i),'%s/%s.t.ll'%(out,i)
    if os.path.exists(r): return
    try:
        p=subprocess.run([os.environ['RUSTC'],'--sysroot',os.environ['SYSROOT64'],*OPTS,'--remap-path-prefix=%s/='%os.path.dirname(t),'--crate-name','c2r_'+re.sub('[^A-Za-z0-9]','_',i),'-Cmetadata=c2r_'+i,'--emit','obj=%s,llvm-ir=%s'%(o,ll),t],
            capture_output=True,text=True,env=dict(os.environ,RUSTC_BOOTSTRAP='1'))
        if p.returncode: return i+': rustc refuses it'
        if body(o)!=body(t[:-3]+'.o'): return i+': another object than the one beside its text'
        ch,un=llvm_args.changed(open(t).read(),open(ll).read(),own_name,True)
        with open(r+'.new','w') as f: f.writelines('%s\t%s\t%s\n'%(k,*x) for k,w in (('changed',ch),('unread',un)) for x in sorted(w.items()))
        os.rename(r+'.new',r)
    finally:
        for f in (o,ll):
            if os.path.exists(f): os.remove(f)
def record(out,to):
    I=sorted(f[:-5] for f in os.listdir(out) if f.endswith('.args')); n=[0,0]
    with open(to,'w') as f:
        f.write(";; bin/lib/args64.py: a unit of the arm64 kernel or its modules; changed (a static function whose arguments or result LLVM or Rust's convention has otherwise than C's prototype: NAME.isra.0 in the image) or unread (a function whose unread arguments a call of its unit gives nothing for); the function; what. %d units read\n"%len(I))
        for i in I:
            L=[l.rstrip('\n').split('\t') for l in open('%s/%s.args'%(out,i))]
            for q,k in enumerate(('changed','unread')):
                x=[l for l in L if l[0]==k]; n[q]+=len(x)
                if x and i in HIDDEN: f.write('%s\t%s\t-\t%d functions\n'%(i,k,len(x)))
                else: f.writelines('%s\t%s\t%s\t%s\n'%(i,*l) for l in x)
    print('%d units: %d functions changed, %d with an argument unread'%(len(I),*n))
if __name__=='__main__':
    if sys.argv[1]=='--record': record(*sys.argv[2:]); sys.exit()
    out=sys.argv[2]; os.makedirs(out,exist_ok=True); L=[l.rstrip('\n').split('\t') for l in open(sys.argv[1])]
    with cf.ProcessPoolExecutor(int(sys.argv[3]) if len(sys.argv)>3 else 4) as p: bad=[x for x in p.map(one,[(l[0],l[3],out) for l in L]) if x]
    print('%d units, %d not read'%(len(L),len(bad)),*bad[:20],sep='\n  '); sys.exit(bool(bad))
