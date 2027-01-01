"""named64.py LIST DIR C.map [ARGS]: arm64's (bin/arm64-kernel): the objects of LIST (unit, gcc's .o, ours, the text) as a kernel gets them, DIR/ID.o: tables in gcc's order (tables_in_order.py), c2r's weak helpers gone, C's names given back, local (k3.py's own functions,
with LLVM's objcopy and objdump, which stand in LLVM_BIN). DIR/ID.names: old and new names. DIR/list: the list with these objects. ARGS/ID.args, where there: `changed`, a function,
what LLVM did to its arguments or its result (bin/lib/args64.py): that function is NAME.isra.0; a name there that the object doesn't have is said.
Status 1: a table not alike, a weak helper kept, or a function that the print lists standing under rustc's name alone"""
import collections,concurrent.futures as cf,os,re,shutil,subprocess,sys
sys.dont_write_bytecode=True; H=os.path.dirname(os.path.abspath(__file__)); os.environ['PATH']=H+'/arm64-tools/llvm:'+os.environ['PATH']; sys.path.insert(0,H)
import checks,k3,tables_in_order
def syms(o): return [p for p in (l.split() for l in k3.out(['readelf','-sW',o]).splitlines()) if len(p)==8 and p[0].endswith(':') and p[0]!='Num:']
COUNT=collections.Counter(l.split()[2] for l in open(sys.argv[3]) if len(l.split())==3 and l.split()[1] in 'tTwW')
def one(l):
    i,g,o,t=l; to='%s/%s.o'%(D,i); w=to+'.new'; shutil.copyfile(o,w); said=[]; moved=0
    try: tab=tables_in_order.order(g,w,w)
    except tables_in_order.Refused as e: tab=[]; said.append('tables: %s'%e)
    for n,k,d,v,why in tab:
        if v=='moved': moved+=1
        elif v!='same': said.append('table %s: %s'%(n,why))
    k3.one_name(w); said+=['weak helper %s: %s'%x for x in k3.two_names(w).items() if not x[0].startswith('.')]
    c=syms(g); mine={p[7] for p in c if p[6]!='UND'}; sizes={}
    for p in c:
        if p[3]=='OBJECT': sizes.setdefault(re.sub(r'\.\d+$','',p[7]),set()).add(int(p[2],0))
    f=ARGS and '%s/%s.args'%(ARGS,i); ch={x.split('\t')[1] for x in open(f) if x.startswith('changed\t')} if f and os.path.exists(f) else set()
    new=k3.plain_names(w,changed=ch,twice={n for n,k in COUNT.items() if k==1 and n not in mine},sizes=sizes)
    f=t[:-3]+'.fns.tsv'; fns={x.split('\t')[0] for x in open(f)} if os.path.exists(f) else set(); have={p[7] for p in syms(w) if p[3]=='FUNC' and p[6]!='UND'}
    have|={x[:-7] for x in have if x.endswith('.rust.0')}
    said+=['changed, but not in the object: '+x for x in sorted(ch) if x+'.isra.0' not in have]; have|={x[:-7] for x in have if x.endswith('.isra.0')}
    for x in sorted(fns&{checks.own(x) for x in have if x.startswith('_R')}-have): said.append('under rustc\'s name alone: '+x)
    said+=['global under rustc\'s name: '+p[7] for p in syms(w) if p[4]=='GLOBAL' and p[6]!='UND' and p[7].startswith('_R')]
    open('%s/%s.names'%(D,i),'w').writelines('%s\t%s\n'%(n,r) for r,n in sorted(new.items(),key=lambda x:x[1])); os.rename(w,to)
    return i,moved,len(new),len(fns&have),said
D=sys.argv[2]; ARGS=sys.argv[4] if len(sys.argv)>4 else None
if __name__=='__main__':
    os.makedirs(D,exist_ok=True); L=[l.rstrip('\n').split('\t')[:4] for l in open(sys.argv[1])]
    with cf.ProcessPoolExecutor(6) as p: R=list(p.map(one,L,chunksize=4))
    open(D+'/list.%s'%os.path.basename(sys.argv[1]),'w').writelines('\t'.join((l[0],l[1],'%s/%s.o'%(D,l[0]),l[3]))+'\n' for l in L)
    print('%d units: tables moved in %d; %d names given; %d functions under their C names'%(len(R),sum(1 for r in R if r[1]),sum(r[2] for r in R),sum(r[3] for r in R)))
    bad=[(r[0],x) for r in R for x in r[4]]
    for b in bad[:40]: print('  %s: %s'%b)
    sys.exit(1 if bad else 0)
