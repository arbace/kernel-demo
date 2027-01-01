# trapcheck.py [-q] RS...: every bare trap of the printed Rust, judged by the text alone: is its condition false at every call, by the numbers the calls hand
# (literals, lets, parameters followed to the callers)? Each trap of the text is one place. A place's calls: away (false for certain), comes (true for certain), unsaid (the tool
# can't tell); uncalled: a trap in a function that is not exported and whose name stands nowhere else in the text, or only in functions of which that is true.
# Status 0: every trap is away or uncalled; 1: some comes or is unsaid; 2: a text is gone, or the places are not as many as the text's traps.
# A value is a set of what it may be, None in it: anything. What isn't understood is None; a condition that isn't found only makes the answer weaker (never "away").
# It sees the calls of this text, not those of C code: a function that is exported, or whose name stands without a call (its address), is judged with nothing known too.
import re,sys
U=(1<<64)-1; ANY=frozenset([None]); BOTH=frozenset([True,False]); MAX=64
TOK=re.compile(r'(?P<c>b?\'(?:\\[^\'\n]+|\\\'|[^\'\\])\')|\s+|//[^\n]*|(?P<n>\d[\d_]*(?:0x[0-9a-f]+)?(?:u8|u16|u32|u64|u128|usize|i8|i16|i32|i64|i128|isize)?)|(?P<i>[A-Za-z_]\w*)|(?P<s>[bc]?"(?:\\.|[^"\\])*")|(?P<o>::|&&|\|\||==|!=|<=|>=|<<|>>|->|=>|\.\.=?|[-+*/%&|^!<>=.,;:?#@\'()\[\]{}$~])',re.S)
TRAP=re.compile(r'asm!\(\s*"(?:ud2|brk #0x800)",\s*options\(noreturn\)\s*\)')
BITS={'u8':8,'u16':16,'u32':32,'u64':64,'usize':64,'i8':-8,'i16':-16,'i32':-32,'i64':-64,'isize':-64}
class Bad(Exception): pass
def cast(v,t):
    if v is None or t not in BITS: return None
    b=BITS[t]; v=int(v)&((1<<abs(b))-1)
    return v-(1<<-b) if b<0 and v>>(-b-1) else v
def lift(f,*a):
    r=set()
    def go(i,xs):
        if len(r)>MAX: return
        if i==len(a):
            try: r.add(f(*xs))
            except (TypeError,ZeroDivisionError,ValueError,OverflowError): r.add(None)
        else:
            for x in a[i]: go(i+1,xs+[x])
    go(0,[])
    return frozenset(r) if len(r)<=MAX else ANY
def kn(f): return lambda *x: None if any(y is None for y in x) else f(*x)
def truth(v): return frozenset(b for x in v for b in ([bool(x)] if x is not None else [True,False]))
def lt(a,b):  # (no value is above the largest of 64 bits, so whatever b is, it isn't greater)
    if a==U and a is not True: return False
    return None if a is None or b is None else a<b
def fit(f):  # an operator whose type isn't known here: a result that no wrapping can have touched, or nothing
    def g(a,b):
        if a is None or b is None or isinstance(a,bool)!=isinstance(b,bool): return None
        r=f(a,b); return r if isinstance(r,bool) or 0<=r<(1<<31) or (0<=r<=U and max(a,b)>=(1<<31)) else None
    return g
def andb(a,b):
    if a is False or b is False or (a==0 and a is not None) or (b==0 and b is not None): return False if isinstance(a,bool) or isinstance(b,bool) else 0
    return None if a is None or b is None else a&b
BIN={'||':1,'&&':2,'==':3,'!=':3,'<':3,'>':3,'<=':3,'>=':3,'|':4,'^':5,'&':6,'<<':7,'>>':7,'+':8,'-':8,'*':9,'/':9,'%':9}
OPS={'<':lt,'>':lambda a,b:lt(b,a),'<=':lambda a,b:None if lt(b,a) is None else not lt(b,a),'>=':lambda a,b:None if lt(a,b) is None else not lt(a,b),
     '==':kn(lambda a,b:a==b),'!=':kn(lambda a,b:a!=b),'&':andb,'|':fit(lambda a,b:a|b),'^':fit(lambda a,b:a^b),'<<':fit(lambda a,b:a<<b if b<64 else None),'>>':fit(lambda a,b:a>>b),
     '+':fit(lambda a,b:a+b),'-':fit(lambda a,b:a-b),'*':fit(lambda a,b:a*b),'/':fit(lambda a,b:a//b),'%':fit(lambda a,b:a%b)}
METH={'saturating_sub':kn(lambda a,b:max(0,a-b) if a>=0 and b>=0 else None),'min':kn(min),'max':kn(max),'wrapping_add':fit(lambda a,b:a+b),'wrapping_sub':fit(lambda a,b:a-b),
      'wrapping_mul':fit(lambda a,b:a*b),'wrapping_shr':fit(lambda a,b:a>>b if b<32 or (b<64 and a>>32) else None),'wrapping_shl':fit(lambda a,b:a<<b if b<32 else None)}
class Text:
    def __init__(t,s):
        t.s=s; t.k=[]; t.at=[]; t.end=[]; i=0
        while i<len(s):
            m=TOK.match(s,i)
            if not m: i+=1; continue
            if m.lastgroup: t.k.append((m.lastgroup,m.group(m.lastgroup))); t.at.append(i); t.end.append(m.end())
            i=m.end()
        t.mate={}; st=[]
        for i,(g,x) in enumerate(t.k):
            if g=='o' and x in '([{': st.append(i)
            elif g=='o' and x in ')]}':
                if not st: raise Bad('brackets')
                j=st.pop()
                if t.k[j][1]+x not in('()','[]','{}'): raise Bad('brackets')
                t.mate[j]=i
        t.up=[-1]*len(t.k); st=[-1]   # (the open brace around each token)
        for i,(g,x) in enumerate(t.k):
            if g=='o' and x=='}': st.pop()
            t.up[i]=st[-1]
            if g=='o' and x=='{': st.append(i)
        t.fn={}; t.dup=set()
        for i,(g,x) in enumerate(t.k):
            if x=='fn' and g=='i' and t.k[i+1][0]=='i':
                j=i+2
                while j<len(t.k) and t.k[j][1]!='(': j+=1
                e=t.mate[j]; b=e+1
                while b<len(t.k) and t.k[b][1] not in('{',';'): b=t.mate[b]+1 if t.k[b][1] in '([' else b+1
                if b>=len(t.k) or t.k[b][1]==';': continue
                n=t.k[i+1][1]; ps=[]; q=j+1
                while q<e:
                    if t.k[q][1]=='mut': q+=1
                    ps.append(t.k[q][1])
                    while q<e and t.k[q][1]!=',': q=t.mate[q]+1 if t.k[q][1] in('(','[','{') else q+1
                    q+=1
                if n in t.fn: t.dup.add(n)
                h=i  # what stands before `fn`: attributes, pub, extern
                while h>0 and t.k[h-1][1] not in(';','}'): h-=1
                w=[y for _,y in t.k[h:i]]
                t.fn[n]=(ps,b,t.mate[b],'no_mangle' in w or 'export_name' in w or 'pub' in w or 'extern' in w)
        t.uses={}; field=set()   # (a field's name in offset_of! is no use of a function)
        for i,(g,x) in enumerate(t.k):
            if x=='offset_of' and t.k[i+1][1]=='!': field.update(range(i+2,t.mate[i+2]))
        for i,(g,x) in enumerate(t.k):
            if i not in field and g=='i' and x in t.fn and t.k[i-1][1]!='fn' and t.k[i-1][1]!='.' and t.k[i+1][1]!=':': t.uses.setdefault(x,[]).append(i)
        t.order=sorted((b,z,n) for n,(p,b,z,x) in t.fn.items())
        t.ifs={}
    def tok(t,i): return t.k[i][1] if i<len(t.k) else ''
    def around(t,o,i):
        while i>=0 and i!=o: i=t.up[i]
        return i==o
    def within(t,i):
        return next((n for b,z,n in t.order if b<=i<=z),None)
    # an expression at I in ENV of function FN: [values, the token after it]
    def prim(t,i,e):
        g,x=t.k[i]
        if g=='n':
            m=re.match(r'(0x[0-9a-f_]+|[\d_]+)([ui]\w+)?$',x)
            v=frozenset([int(m.group(1).replace('_',''),0)]) if m and not re.match(r'0\d',x) else ANY; i+=1
        elif x in('true','false'): v=frozenset([x=='true']); i+=1
        elif x=='(':
            v,j=t.expr(i+1,e,0)
            if j!=t.mate[i]: v=ANY
            i=t.mate[i]+1
        elif x=='{': v=t.block(i,e); i=t.mate[i]+1
        elif x=='unsafe' and t.tok(i+1)=='{': v=t.block(i+1,e); i=t.mate[i+1]+1
        elif x=='if': v,i=t.iff(i,e)
        elif x=='match':
            _,j=t.expr(i+1,e,0)
            if t.tok(j)!='{': raise Bad('match')
            v=ANY; i=t.mate[j]+1
        elif x=='!':
            # (of a number the bits turn, as many as its own type has: known here of a literal alone, and of what these methods give of it)
            m=re.match(r'\d[\d_]*(u8|u16|u32|u64|usize)$',t.tok(i+1)); j=i+2
            while m and t.tok(j)=='.' and t.tok(j+1).startswith('wrapping_') and t.tok(j+2)=='(': j=t.mate[j+2]+1
            v,i=t.post(i+1,e); w=(1<<BITS[m.group(1)])-1 if m and j==i else None
            return lift(kn(lambda a: not a if isinstance(a,bool) else None if w is None else a^w),v),i
        elif x=='-': v,i=t.post(i+1,e); return lift(kn(lambda a:-a),v),i
        elif x in('*','&','&&'):
            i+=1
            while t.tok(i) in('raw','mut','const'): i+=1
            _,i=t.post(i,e); return ANY,i
        elif x=='[': v=ANY; i=t.mate[i]+1
        elif g in 'sc': v=ANY; i+=1
        elif g=='i':
            j=i+1; path=False
            while t.tok(j)=='::':
                path=True; j+=1
                if t.tok(j)=='<': j=t.angle(j)
                elif t.k[j][0]=='i': j+=1
                else: raise Bad('path')
            if t.tok(j)=='!' and t.tok(j+1) in('(','[','{'): return ANY,t.mate[j+1]+1
            v=ANY if path or t.tok(j) in('(','!') else t.name(x,i,e); i=j
        else: raise Bad('token '+x)
        return v,i
    def angle(t,i):
        d=0
        while True:
            x=t.tok(i)
            if x=='<': d+=1
            elif x=='>': d-=1
            elif x=='>>': d-=2
            elif x in('(','[','{'): i=t.mate[i]
            elif x in(';',''): raise Bad('angle')
            i+=1
            if d<=0: return i
    def post(t,i,e,block=False):
        v,i=t.prim(i,e)
        while True:
            x=t.tok(i)
            if x=='.':
                n=t.tok(i+1); i+=2
                if t.tok(i)=='::': i=t.angle(i+1)
                if t.tok(i)=='(':
                    z=t.mate[i]
                    if n in METH:
                        a,j=t.expr(i+1,e,0); v=lift(METH[n],v,a) if j==z else ANY
                    elif n=='trailing_zeros' and i+1==z: v=lift(kn(lambda a: (a&-a).bit_length()-1 if a>0 else None),v)
                    else: v=ANY
                    i=z+1
                else: v=ANY
            elif x in('(','['): v=ANY; i=t.mate[i]+1
            elif x=='?': v=ANY; i+=1
            elif x=='as':
                j=i+1; ty=t.tok(j)
                if ty=='*':
                    j+=1
                    while t.tok(j) in('mut','const','*'): j+=1
                    if t.tok(j) in('(','['): j=t.mate[j]+1
                    elif t.tok(j) in('unsafe','extern','fn'):
                        while t.tok(j)!='(': j+=1
                        j=t.mate[j]+1
                    else:
                        j+=1
                        while t.tok(j)=='::': j+=2
                    v=ANY
                else:
                    j+=1
                    while t.tok(j)=='::': j+=2; ty=''
                    if t.tok(j)=='<' and ty not in BITS: j=t.angle(j)
                    v=lift(lambda a:cast(a,ty),v)
                i=j
            else: return v,i
    def expr(t,i,e,p):
        v,i=t.post(i,e)
        while True:
            x=t.tok(i); q=BIN.get(x)
            if t.k[i][0]!='o' or q is None or q<=p: return v,i
            w,i=t.expr(i+1,e,q)
            if x=='&&': a,b=truth(v),truth(w); v=frozenset(c and d for c in a for d in b)
            elif x=='||': a,b=truth(v),truth(w); v=frozenset(c or d for c in a for d in b)
            else: v=lift(OPS[x],v,w)
    def iff(t,i,e):
        """an `if` at I: its value, the token after it; its condition's place and its two blocks are kept"""
        if t.tok(i+1)=='let': raise Bad('if let')
        c,o=t.expr(i+1,e,0)
        if t.tok(o)!='{': raise Bad('if')
        c=truth(c); a=t.block(o,e); z=t.mate[o]; j=z+1; b=ANY; els=None
        if t.tok(j)=='else':
            if t.tok(j+1)=='if': b,k=t.iff(j+1,e); els=(j+1,k-1); j=k
            elif t.tok(j+1)=='{': b=t.block(j+1,e); els=(j+1,t.mate[j+1]); j=t.mate[j+1]+1
            else: raise Bad('else')
        t.ifs[i]=((o,z),els,c)
        return (a if c=={True} else b if c=={False} else a|b),j
    def block(t,o,e):
        z=t.mate[o]
        if e.get('deep',0)>40: return ANY
        i=o+1; e=dict(e,deep=e.get('deep',0)+1)
        try:
            while t.tok(i)=='let':   # (each name is looked up again from where it stands)
                while i<z and t.tok(i)!=';': i=t.mate[i]+1 if t.tok(i) in('(','[','{') else i+1
                i+=1
            v,j=t.expr(i,e,0)
            return v if j==z else ANY
        except Bad: return ANY
    def name(t,x,at,e):
        """what the variable X is at AT: its let nearest above in a block around AT, or the parameter; None when anything may write it"""
        fn=e['fn']; p,b,z,_=t.fn[fn]
        if e.get('names',0)>30: return ANY
        key=(fn,x)
        if key not in t.memo:
            lets=[]; bad=False
            for i in range(b,z):
                if t.k[i]!=('i',x) or t.tok(i-1)=='.' : continue
                q=t.tok(i-1); r=t.tok(i-2)
                if q=='let' or (q=='mut' and r=='let'): lets.append(i)
                elif q in('mut','const') and r=='raw' : bad=True
                elif q in('mut','&','ref','|','&&') and q!='&&' and not (q=='&' and t.binary(i-1)): bad=True
                elif t.tok(i+1)=='=' or (t.tok(i+1) in('+','-','*','/','|','&','^','%','<<','>>') and t.tok(i+2)=='='): bad=True
            t.memo[key]=(lets,bad)
        lets,bad=t.memo[key]
        if bad: return ANY
        for i in reversed(lets):
            if i>=at: continue
            o=t.up[i]; u=t.up[at]
            while u!=o and u>b: u=t.up[u]
            if u!=o: continue
            j=i+1
            if t.tok(j)==':':
                while t.tok(j) not in('=',';'): j=t.mate[j]+1 if t.tok(j) in('(','[','{') else j+1
            if t.tok(j)!='=': return ANY
            k=j
            while t.tok(k)!=';': k=t.mate[k]+1 if t.tok(k) in('(','[','{') else k+1
            if k>at: continue        # (inside its own initializer: the one before)
            v,k2=t.expr(j+1,dict(e,names=e.get('names',0)+1),0)
            return v if k2==k else ANY
        return e['env'].get(x,ANY) if x in p else ANY
    def binary(t,i): return t.k[i-1][0] in('i','n') and t.tok(i-1) not in('return','if','in','else','match') or t.tok(i-1) in(')',']')
    def envs(t,fn,d,seen):
        """what each call hands FN: [parameter -> values], one an entry; the empty one where the callers aren't all seen"""
        p,b,z,out=t.fn[fn]; r=[]
        if fn in t.dup: return [{}]
        if out: r.append({})
        for i in t.uses.get(fn,[]):
            g=t.within(i)
            o=i+1   # (its arguments' bracket, past a const parameter's `::<..>`)
            if t.tok(o)=='::' and t.tok(o+1)=='<':
                try: o=t.angle(o+1)
                except Bad: pass
            if t.tok(o)!='(' or g is None:
                if {} not in r: r.append({})
                continue
            ups=t.envs(g,d+1,seen|{fn}) if d<6 and g not in seen else [{}]
            for u in ups:
                v={}; j=o+1; q=0; e={'fn':g,'env':u}
                while j<t.mate[o]:
                    try: w,k=t.expr(j,e,0)
                    except Bad: w=ANY; k=j
                    if k<t.mate[o] and t.tok(k)!=',':
                        w=ANY
                    while k<t.mate[o] and t.tok(k)!=',': k=t.mate[k]+1 if t.tok(k) in('(','[','{') else k+1
                    if q<len(p) and w!=ANY: v[p[q]]=w
                    q+=1; j=k+1
                if v not in r: r.append(v)
            if len(r)>400: return [{}]
        return r
def bare(s): return s.count('"ud2"')+s.count('"brk #0x800"')   # (counted apart from what is judged)
def judge(path,s,quiet):
    n=dict(away=0,comes=0,unsaid=0,uncalled=0,places=0); marks=[m.start() for m in TRAP.finditer(s)]
    at=[None]; done=set()
    def say(k,fn,line,what):
        n[k]+=1
        if at[0] not in done: done.add(at[0]); n['places']+=1
        if k!='away' and not quiet: print(k.upper(),path.split('/')[-1],fn,'line',line,what)
    try: t=Text(s); t.memo={}
    except (Bad,KeyError) as x:
        for m in marks: at[0]=m; say('unsaid','?',s.count('\n',0,m)+1,'the text is not read: %s'%x)
        return bare(s),n
    import bisect
    for m in marks:
        at[0]=m; i=bisect.bisect_right(t.at,m)-1; fn=t.within(i); line=s.count('\n',0,m)+1
        if fn is None: say('unsaid','?',line,'in no function'); continue
        p,b,z,out=t.fn[fn]
        es=t.envs(fn,0,frozenset())
        if not es: say('uncalled',fn,line,''); continue
        # (a `return` that is a statement of a block around the trap, before it: nothing comes past it)
        o=t.up[i]; gone=False
        while o>=b and not gone:
            gone=any(t.up[j]==o and t.k[j]==('i','return') and t.tok(j-1) in(';','{','}') for j in range(o+1,i)); o=t.up[o]
        if gone: say('away',fn,line,''); continue
        for env in es:
            e={'fn':fn,'env':env}; res=set([True]); why=[]
            for j in range(b,i):
                if t.k[j]!=('i','if'): continue
                try: t.iff(j,e)
                except Bad: continue
                (o,c),els,v=t.ifs[j]
                if o<i<c: pass
                elif els and els[0]<=i<=els[1]: v=frozenset(not x for x in v)
                # (an `if` that is a statement before it and returns: past it the condition is false)
                elif c<i and t.up[i]!=o and t.around(t.up[j],i) and t.tok(j-1) in(';','{','}') and any(t.up[q]==o and t.k[q]==('i','return') and t.tok(q-1) in(';','{','}') for q in range(o+1,c)): v=frozenset(not x for x in v); o=i
                else: continue
                res={x and y for x in res for y in v}; why.append(('' if o<i<c and i!=o else 'not ')+' '.join(s[t.end[j]:t.at[t.ifs[j][0][0]]].split())[:90])
            k='away' if res=={False} else 'comes' if res=={True} and why else 'unsaid'
            say(k,fn,line,'[%s] %s'%(' and '.join(why),{a:('U' if x=={U} else sorted(map(str,x))) for a,x in env.items()}) if k!='away' else '')
    return bare(s),n
if __name__=='__main__':
    sys.setrecursionlimit(20000); a=sys.argv[1:]; quiet='-q' in a; each='-u' in a; a=[x for x in a if x not in('-q','-u')]; tot=dict(away=0,comes=0,unsaid=0,uncalled=0,places=0); P=G=D=0
    for path in a:
        try: s=open(path,errors='replace').read()
        except OSError: print('GONE',path); G+=1; continue
        k,n=judge(path,s,quiet); P+=k
        if k!=n['places']: D+=1; print('DIFFER',path.split('/')[-1],'traps in the text',k,'places judged',n['places'])
        for x in n: tot[x]+=n[x]
        if each: print('UNIT',path.split('/')[-1],k,n)
    print('texts',len(a)-G,'gone',G,'traps',P,tot); sys.exit(2 if D or G or P!=tot['places'] else 1 if tot['comes'] or tot['unsaid'] else 0)
