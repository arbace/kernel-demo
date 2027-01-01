# compare_held.py C RUST OUT [OUT...]: holds each judged difference that x86m compare printed in OUT against both images (ELF, as they were compared), by a check of its kind:
# the same jump label, static call, symbol, page or call site by each image's own tables and symbols. It prints how many rows each check holds, then the rows that no
# check holds, grouped; status 1 when there are any. A check says why two numbers may differ, not that the code is right: what isn't in OUT, it doesn't see.
# Written for alp-9v on 2026-12-28 (results in Arbace's doc/asm/KERNEL-EMU-SURVEY.md); the first processor's variables lie at 0x3ea00000 of 1 GiB there.
import re,sys,struct,subprocess,collections,bisect
class I:
    def __init__(s,p):
        b=s.b=open(p,'rb').read(); so,=struct.unpack_from('<Q',b,40); es,n=struct.unpack_from('<HH',b,58)
        s.H=[struct.unpack_from('<IIQQQQIIQQ',b,so+i*es) for i in range(n)]
        s.S=[]; s.of={}
        for h in s.H:
            if h[1]!=2: continue
            st=s.H[h[6]][4]
            for o in range(h[4],h[4]+h[5],24):
                nm,inf,oth,shn,v,sz=struct.unpack_from('<IBBHQQ',b,o)
                if inf&15 in (3,4) or not nm: continue
                k=b[st+nm:b.index(b'\0',st+nm)].decode(); s.S.append((v,sz,k)); s.of.setdefault(k,v)
        s.S.sort(); s.A=[x[0] for x in s.S]; s.J=None
    def rd(s,v,l):
        for h in s.H:
            if h[1]==1 and h[3] and h[3]<=v<h[3]+h[5]: o=h[4]+v-h[3]; return s.b[o:o+l]
        return b''
    def name(s,v):
        i=bisect.bisect_right(s.A,v)-1; r=set()
        j=i-200
        while i>=0 and i>j and s.A[i]>v-(1<<20) and len(r)<4:
            a,z,k=s.S[i]
            if v==a or a<=v<a+z: r.add((re.sub(r'^(_RN\w*?\d+(?=c2r_ra_))?(c2r_ra_(\d+q_)?)|(\.\d+|\.constprop.*|\.isra.*|\.part.*|\.cold.*|\.llvm.*)+$','',k),v-a))
            i-=1
        return r
    def jumps(s):
        if s.J is None:
            s.J=collections.defaultdict(set); a,z=s.of['__start___jump_table'],s.of['__stop___jump_table']; t=s.rd(a,z-a)
            for o in range(0,z-a,16):
                c,g,k=struct.unpack_from('<iiq',t,o); c+=a+o; g+=a+o+4; k=(a+o+8+k)&~3&(1<<64)-1
                for n in s.name(k) or {('?',0)}:
                    s.J[2,(g-c-2)&0xffffffff].add(n); s.J[5,(g-c-5)&0xffffffff].add(n)
        return s.J
    def calls(s,v):
        r=s.rd(v-5,5)
        return {('indirect',0) if n.startswith(('__x86_indirect_thunk','__pi___x86_indirect_thunk')) else (n,o) for n,o in s.name(v+struct.unpack('<i',r[1:])[0])} if len(r)==5 and r[0]==0xe8 else {('indirect',0)} if len(r)==5 and (r[3]==0xff and r[4]&0xf8==0xd0 or r[2]==0x41 and r[3]==0xff and r[4]&0xf8==0xd0) else set()
    def fn(s,v): return {n for n,_ in s.name(v-1)}
im=[I(sys.argv[1]),I(sys.argv[2])]
def labels(s): # {address: (names of the label, width)}
    r={}; a,z=s.of['__start___jump_table'],s.of['__stop___jump_table']; t=s.rd(a,z-a)
    for o in range(0,z-a,16):
        c,g,k=struct.unpack_from('<iiq',t,o); c+=a+o; k=(a+o+8+k)&~3&(1<<64)-1; b=s.rd(c,1)[:1]
        r[c]=(frozenset(s.name(k)),2 if b in(b'\xeb',b'\x66') else 5)
    return r
def sites(s): # {address: names of the static call}
    r={}; a,z=s.of['__start_static_call_sites'],s.of['__stop_static_call_sites']; t=s.rd(a,z-a)
    for o in range(0,z-a,8):
        c,k=struct.unpack_from('<ii',t,o); r[c+a+o]=frozenset(s.name((a+o+4+k)&~3&(1<<64)-1))
    return r
FN=lambda i,a: im[i].name(a)
def desc(i,v): # what a page of the image, by its descriptor, holds: (names with distance, the distance in the descriptor)
    if v>>36!=0xffffea000 and v>>40!=0xffffea: return None
    o=v-0xffffea0000000000; q=(o>>6<<12)+0xffffffff80000000
    return (frozenset(im[i].name(q)),o&63) if q<im[i].of['_end'] else None
TB=[(i.of['__start___ex_table'],i.of['__stop___ex_table']) for i in im]
TEXT=''.join(open(p,errors='replace').read() for p in sys.argv[3:]) # further files are asked for what their rows say, not judged
ROWS=[l for l in open(sys.argv[3],errors='replace') if re.match(r'\S+, call \d+, ',l)]
told={(m[1],m[2],m[3]) for l in ROWS for m in [re.match(r'(\S+), call (\d+), (the result|argument \d+)',l)] if m}
pages=set()
for l in ROWS:
    m=re.search(r': (0xffffea[0-9a-f]+) in the first.*?\), (0xffffea[0-9a-f]+) in the second',l)
    if m:
        a,b=desc(0,int(m[1],16)),desc(1,int(m[2],16))
        if a and b and a[1]==b[1]: pages|=a[0]&b[0]
LB=[labels(i) for i in im]; SC=[sites(i) for i in im]; poke={}
IN=[collections.defaultdict(list),collections.defaultdict(list)]
for i in (0,1):
    for a,k in SC[i].items():
        for n,p in im[i].name(a): IN[i][n].append((p,k))
def two(t): # the two words of a row
    m=re.search(r'of the word (0x[0-9a-f]+) in the first.*of the word (0x[0-9a-f]+) in the second',t) or re.search(r'^(0x[0-9a-f]+).*? in the first.*?\), (0x[0-9a-f]+).*? in the second',t)
    return [int(x,16) for x in m.groups()] if m else None
sets=collections.defaultdict(lambda:[collections.Counter(),collections.Counter()])
for l in ROWS:
    m=re.match(r'(\S+), call \d+, argument 1: (.*)',l); w=m and two(m[2])
    if w:
        for k in (0,1): sets[m[1],w[k]>>30][k][w[k] if w[k]>>30==0x3ffffffff else tuple(sorted(im[k].name(w[k])))]+=1
bid=[]
for k in (0,1):
    n=im[k].b; q=b'\4\0\0\0\x14\0\0\0\3\0\0\0GNU\0'; h=next(h for h in im[k].H if h[1]==7 and n[h[4]:h[4]+h[5]].find(q)>=0 and h[3]>>40); o=n.index(q,h[4]); bid.append(n[o+16:o+36])
ends=[0xffffffff82000000,0xffffffff83c00000]; txt=[i.of['_etext']+4095&~4095 for i in im]
def gap(k,v): # a page that the kernel frees behind the text, by its descriptor: how many pages after the text's end; None for any other
    if v>>24!=0xffffea0000: return None
    q=((v-0xffffea0000000000)>>6<<12)+0xffffffff80000000
    return (q-txt[k]>>12,v&63) if txt[k]<=q<ends[0] else None
def rel(k,at,w): # where the call or jump leads whose distance is written at `at`, in the word w that holds it
    o=at&7
    return at+4+struct.unpack('<i',struct.pack('<Q',w)[o:o+4])[0]&(1<<64)-1 if o<=4 else None
def small(f,call,what,t):
    w=two(t); two_=re.match(r'(0x[0-9a-f]+).*? in the first.*?\), (0x[0-9a-f]+).*? in the second',t)
    if w and gap(0,w[0]) and gap(0,w[0])==gap(1,w[1]): return "the page as far behind the end of each image's own text"
    if f=='pfn_range_is_mapped' and what in('argument 1','argument 2') and w and all(0<=w[k]-((txt[k]&0x7fffffff)>>12)<=ends[0]-txt[k]>>12 for k in (0,1)) and w[0]-w[1]==txt[0]-txt[1]>>12: return "the page as far behind the end of each image's own text"
    m=re.match(r'what it left at (0xffffea000[0-9a-f]{7})$',what)
    if f=='free_reserved_pages' and m and (gap(0,int(m[1],16)) or gap(1,int(m[1],16))): return "in the descriptor of a page that the kernel frees behind the end of each image's own text"
    if f=='bsearch' and what=='argument 3' and two_ and all(int(two_[k+1],16)==(TB[k][1]-TB[k][0])//12 for k in (0,1)): return "the number of each image's own table of exceptions"
    if f=='bsearch' and what=='the result' and w and all(TB[k][0]<=w[k]<TB[k][1] and (w[k]-TB[k][0])%12==0 for k in (0,1)) and {n for n,_ in im[0].name(struct.unpack('<i',im[0].rd(w[0],4))[0]+w[0])}&{n for n,_ in im[1].name(struct.unpack('<i',im[1].rd(w[1],4))[0]+w[1])}: return "the entry of a place in the same function, in each image's own table"
    if w and w[0]==w[1] and w[0]>>31==0x1ffffffff and re.search(r'[(][^)]*[)]',t): return 'the same number, which the two images name otherwise'
    if f=='free_reserved_area' and what=='the result' and w and all(w[k]==ends[0]-txt[k]>>12 for k in (0,1)): return "the number of pages from the end of each image's own text"
    if re.search(r'0xffff88803ea37d84$',what) and w and (w[1]-w[0])==(txt[0]-txt[1]>>12)<<32 and re.search(r'^free_reserved_area, call \d+, the result: 0xd0 given.*0xd1 given',TEXT,re.M):
        if int(re.search(r'instruction (\d+)',t)[1])>int(re.search(r'^free_reserved_area, call \d+, the result.*?instruction (\d+)',TEXT,re.M)[1]): return "the pages on the processor's own list of free ones, more by those that were freed behind the shorter text"
    if what=='argument 1+0x80' or what.endswith('left at argument 1+0x80'):
        if w and all(v>>31==0x1ffffffff for v in w) and im[0].fn(w[0]+1)&im[1].fn(w[1]+1) or w and {n for n,_ in im[0].name(w[0])}&{n for n,_ in im[1].name(w[1])}: return 'where a fault goes on, in the same function'
    if f=='__kvm_handle_async_pf' and what=='argument 2' and two_ and im[0].name(int(two_[1],16)|0xffffffff<<32)&im[1].name(int(two_[2],16)|0xffffffff<<32): return 'the low half of the address of the same symbol'
    if two_ and two_[1]==two_[2] and what.startswith('argument') and re.findall(r': (".*?")\)',t) and len(set(re.findall(r': (".*?")\)',t)))==1: return 'the same address and text, which the two images name otherwise'
    m=re.match(r'what it left at (0xffffffffc[0-9a-f]{7})$',what)
    if f=='apply_relocate_add' and m and w:
        x=[rel(k,int(m[1],16),w[k]) for k in (0,1)]
        if None not in x and im[0].name(x[0])&im[1].name(x[1]): return 'the distance to the same function, in a module'
    g=re.findall(r'\((the first place of the static call [^)]*)\)',t)
    if len(g)==2 and re.sub(r':.*','',g[0])==re.sub(r':.*','',g[1]): return 'the first place of the same static call'
    if f in('vmcoreinfo_append_str','crash_save_vmcoreinfo_init') and w and all(len(x)>=6 and x in bid[k].hex() for k in (0,1) for x in [struct.pack('<Q',w[k]).lstrip(b'=').decode('latin1')]): return "each image's own build id, as text"
    if (f=='__local_bh_enable_ip' and what=='argument 1' or f in('__get_vm_area_node','__vmalloc_noprof')) and w and {n for n,_ in im[0].name(w[0])}&{n for n,_ in im[1].name(w[1])}: return "the caller's own address, handed on for a trace: a place in the same function"
    if f in('vmcoreinfo_append_str','crash_save_vmcoreinfo_init') and w:
        x=[struct.pack('<Q',v).rstrip(b'\0').rstrip(b'\n').decode('latin1') for v in w]
        if all(re.fullmatch('[0-9a-f]{4,}',y) for y in x) and any('%x'%a and ('%x'%a).endswith(x[0]) and ('%x'%im[1].of.get(n,0)).endswith(x[1]) for n,a in im[0].of.items()): return 'the address of the same symbol, as text'
    if f=='__local_bh_enable_ip' and what=='argument 1' and w and im[0].calls(w[0])&im[1].calls(w[1]): return "return to a call of the same function (the caller is part of another in one image: the function isn't held)"
    if f in('_printk','prb_read_valid','printk_get_next_message') and w:
        x=[struct.pack('<Q',v) for v in w]
        if sum(a!=b for a,b in zip(*x))==1 and all(chr(a).isdigit() and chr(b).isdigit() for a,b in zip(*x) if a!=b): return 'a digit of the printed time or of a size of the image (the two consoles were held against each other)'
    w=two(t)
    if f in('unwind_get_return_address','kernel_text_address','__kernel_text_address') and what in('the result','argument 1') and w and (im[0].fn(w[0])&im[1].fn(w[1])): return 'a step of the same backtrace: the same function'
    if f in('unwind_next_frame','__unwind_start') and re.match(r'what it left at argument 1\+0x5[0-7]$',what): return "a caller's rbp as the unwinder notes it: each compiler keeps something of its own there"
    if f=='profile_pc' and w and im[0].fn(w[0])&im[1].fn(w[1]): return "where the clock's interrupt came, in the same function"
    if f.startswith('set_memory_') and what=='argument 2' and w and any((e-txt[0])>>12==w[0] and (e-txt[1])>>12==w[1] for e in ends): return "the number of pages from the end of each image's own text"
    if f=='lookup_address_in_pgd_attr':
        a=re.findall(r'0xffffffff8[0-9a-f]{7}',t); 
        if what=='argument 2' and w and w[0]-w[1]==txt[0]-txt[1]: walk.add(call)
        if call in walk: return "a step through the pages from the end of each image's own text"
    if f in('search_extable','search_exception_tables'):
        v=w
        if v and im[0].fn(v[0]+1)&im[1].fn(v[1]+1) and what!='the result': exc[call,f]=v; return 'the place of a fault in the same function'
        if v and what=='the result' and all(TB[k][0]<=v[k]<TB[k][1] and struct.unpack('<i',im[k].rd(v[k],4))[0]+v[k]==exc.get((call,f),(0,0))[k] for k in (0,1)): return "the entry of just that place in each image's own table"
        m=re.match(r'(0x[0-9a-f]+) in the first.*?\), (0x[0-9a-f]+) in the second',t)
        if what=='argument 2' and m and all(int(m[k+1],16)==(TB[k][1]-TB[k][0])//12 for k in (0,1)): return "the number of each image's own table of exceptions"
    if what=='argument 1' and f in('core_kernel_text','perf_event_text_poke','callthunks_translate_call_dest','in_gate_area_no_mm','vmalloc_to_page','arch_static_call_transform') and w and sets[f,w[0]>>30][0]==sets[f,w[1]>>30][1]: return "a module's places of static calls, in the order of the keys' addresses: the same set in both"
    if f=='callthunks_translate_call_dest' and what=='the result':
        g=re.findall(r'(0xffffffff[0-9a-f]{8}) \([^)]*\) given \((0xffffffff[0-9a-f]{8})',t)
        if len(g)==2 and all(a==b for a,b in g): return 'given back as it was given'
    if f=='memcmp' and what=='the result':
        g=re.findall(r'given \((0xffffffffc0[0-9a-f]{6}), 0xffffffff[0-9a-f]{8} \(insn: e8([0-9a-f]{8})',t)
        if len(g)==2 and g[0][0]==g[1][0]:
            x=[int(a,16)+5+struct.unpack('<i',bytes.fromhex(b))[0]&(1<<64)-1 for a,b in g]
            if im[0].name(x[0])&im[1].name(x[1]): return "a call in a module held against one of the same function: unequal in both, by each image's own distance"
    if f=='freader_fetch' and what=='the result':
        g=re.findall(r'(0xffffffff[0-9a-f]{8}) \([^)]*\) given \(0xffff[0-9a-f]+ \(its stack\), (0x[0-9a-f]+), (0x[0-9a-f]+)',t)
        if len(g)==2 and g[0][1:]==g[1][1:] and all(int(g[k][0],16)==im[k].of['__start_notes']+int(g[k][1],16) for k in (0,1)): return "the same place of each image's own notes"
    if f=='init_vmlinux_build_id' and w and all(struct.pack('<Q',w[k])==bid[k][:8] for k in (0,1)): return "each image's own build id"
    if f=='do_one_initcall' and w:
        x=[struct.pack('<Q',v).lstrip(b'=').decode('latin1') for v in w]
        if all(len(x[k])>=6 and x[k] in bid[k].hex() for k in (0,1)): return "each image's own build id, as text"
    if f in('serial8250_console_wait_putchar','io_serial_out'):
        m=re.match(r'(0x3[0-9]) in the first.*?\), (0x3[0-9]) in the second',t)
        if m: return 'a digit of the printed time or of a size of the image (the two consoles were held against each other)'
walk=set(); exc={}
def patched(f,call,what,t):
    m=re.search(r'^(0xffffea[0-9a-f]+) in the first.*?\), (0xffffea[0-9a-f]+) in the second',t)
    if m:
        a,b=desc(0,int(m[1],16)),desc(1,int(m[2],16))
        if a and b and a[1]==b[1] and a[0]&b[0]: return "the descriptor of the same page of the image"
    m=re.match(r'what it left at (0xffffea[0-9a-f]+)$',what)
    if m and ('no store in the' in t):
        k=0 if 'no store in the second' in t else 1; d=desc(k,int(m[1],16))
        if d and d[0]&pages: return "in the descriptor of a page of the image that the two have at another place (the page is held by the rows that name it in both)"
    if f=='sized_strscpy' and what=='argument 3':
        m=re.match(r'(0x[0-9a-f]+) in the first.*?\), (0x[0-9a-f]+) in the second',t); a,b=int(m[1],16),int(m[2],16)
        if 0<b<=a and (f,call,'the result') not in told and (f,call,'argument 2') not in told: return "a smaller room given for a text that fits it: the same text, result and bytes"
    if f=='search_extable' and what=='argument 2':
        m=re.match(r'(0x[0-9a-f]+) in the first.*?\), (0x[0-9a-f]+) in the second',t)
        if m and all(int(m[k+1],16)==(TB[k][1]-TB[k][0])//12 for k in (0,1)) and (f,call,'the result') not in told: return "the number of each image's own table of exceptions, what is found the same"
    if f=='cmp_ex_search':
        g=re.findall(r'(0xffffffff[0-9a-f]{8}) \(an entry',t)
        if len(g)==2 and all(TB[k][0]<=int(g[k],16)<TB[k][1] and (int(g[k],16)-TB[k][0])%12==0 for k in (0,1)): return "a step of the search in each image's own table of exceptions"
    m=re.search(r'^(0x[0-9a-f]+).*? in the first.*?\), (0x[0-9a-f]+).*? in the second',t)
    if what=='argument 1' and m:
        v=[int(x,16) for x in m.groups()]
        for d in (0,1):
            e=[LB[k].get(v[k]-d) for k in (0,1)]
            if e[0] and e[1] and e[0][0]&e[1][0]: poke[call]=(e[0][1],e[1][1],d); return 'poke at a place of the same label'
        e=[SC[k].get(v[k]) or SC[k].get(v[k]-1) for k in (0,1)]
        if e[0] and e[1] and e[0]&e[1]: return 'poke at a place of the same static call'
    w=poke.get(call) or poke.get(str(int(call)-1)) # the third poke of a jump follows the second
    m=re.search(r'^(0x[0-9a-f]+) in the first.*?\), (0x[0-9a-f]+) in the second',t)
    if f=='text_poke_memcpy' and what=='argument 3' and w and m and tuple(int(x,16) for x in m.groups())==(w[0]-1,w[1]-1) and w[2]==1: return "the rest of a jump, by each image's own width"
    m=re.search(r'^the byte (0x[0-9a-f]+) in the first.*?, the byte (0x[0-9a-f]+) in the second',t)
    if f=='text_poke_memcpy' and w and m and all(int(x,16)=={2:0x66,5:0x0f}[y] for x,y in zip(m.groups(),w)): return "a no-op's first byte, by each image's own width"
    if f in('smp_text_poke_batch_finish','arch_jump_label_transform_apply') and what.startswith('what it left at text_poke_array'):
        m=re.search(r'^(0x[0-9a-f]+), before .*? in the first.*?\), (0x[0-9a-f]+), before .*? in the second',t); x=m and tuple(int(x,16) for x in m.groups())
        if x and x[0]!=x[1] and x[0] in(0xeb,0x66) and x[1] in(0xe9,0x0f) and (x[0]==0xeb)==(x[1]==0xe9): return "the first byte noted of a jump or no-op, two bytes wide in C's image and five in ours"
        if x and x[0]!=x[1] and x[1] in(0xeb,0x66) and x[0] in(0xe9,0x0f) and (x[1]==0xeb)==(x[0]==0xe9): return "the first byte noted of a jump or no-op, five bytes wide in C's image and two in ours"
    m=re.search(r'of the word 0x([0-9a-f]+) in the first.*of the word 0x([0-9a-f]+) in the second',t); g=re.match(r'what it left at 0x[0-9a-f]+([0-9a-f]{3})$',what)
    if f=='text_poke_memcpy' and m and g: # a call in the first page of what is made at run time (0xffffffffc0000000), written through the window
        v=[bytes.fromhex(x.rjust(16,'0'))[::-1] for x in m.groups()]; o=int(g.group(1),16); e=o&7
        if 1<=e<=4 and all(b[e-1]==0xe8 for b in v):
            x=[(0xffffffffc0000000+o+4+struct.unpack('<i',b[e:e+4])[0])&(1<<64)-1 for b in v]
            if {n for n in im[0].name(x[0]) if n[1]==0}&im[1].name(x[1]): return 'a call of the same function, to its beginning, in a program made at run time'
    if f=='full_name_hash' and what=='the result':
        g=re.findall(r'given \((0xffffffff[0-9a-f]+) \([^)]*\), (0x[0-9a-f]+), (0x[0-9a-f]+)\)',t)
        if len(g)==2 and g[0][1:]==g[1][1:] and im[0].name(int(g[0][0],16))&im[1].name(int(g[1][0],16)): return 'a hash whose salt is the address of the same variable'
    m=re.match(r'what it left at (\w+)\+(0x[0-9a-f]+)$',what)
    if m and f in('__static_call_update','apic_setup_apic_calls'):
        n,o=m.group(1),int(m.group(2),16); near=[{y for p,k in IN[i][n] for y in k if o<=p<o+8 or p<=o<p+5} for i in (0,1)]
        for i in (0,1):
            if near[i] and near[i]&{y for p,k in IN[1-i][n] for y in k}: return 'a place of the same static call in the same function'
def jump(w,j):
    if w&255==0xeb: return j[2,(w>>8&255)|(0xffffff00 if w>>15&1 else 0)]
    if w&255==0xe9: return j[5,w>>8&0xffffffff]
    return set()
held=collections.Counter(); rest=collections.OrderedDict(); n=0
for l in open(sys.argv[3],errors='replace'):
    m=re.match(r'(\S+), call (\d+), (.*?): (.*)',l)
    if not m: continue
    n+=1; f,call,what,t=m.groups()
    q=re.search(r'of the word (0x[0-9a-f]+) in the first.*of the word (0x[0-9a-f]+) in the second',t) or re.search(r'^(0x[0-9a-f]+).*? in the first.*?\), (0x[0-9a-f]+).*? in the second',t)
    kind=patched(f,call,what,t)
    if q and not kind:
        a,b=(int(x,16) for x in q.groups())
        if re.search(r'left at insn',what):
            if jump(a,im[0].jumps())&jump(b,im[1].jumps()): kind='jump of the same label'
        elif a>>40==0 and b>>40==0:
            x,y=im[0].name((a&~0xfff)+0xffffffff80000000+0),im[1].name((b&~0xfff)+0xffffffff80000000+0)
            if a&0xfff==b&0xfff and x&y: kind='page of the same symbol'
        p=[i.of['__per_cpu_start'] for i in im]; e=[i.of['__per_cpu_end'] for i in im]  # the first processor's own begin at 0x3ea00000 of the memory in both, as apf_reason's place says
        if not kind and all(0x3ea00000<=v<0x3ea00000+z-y for v,y,z in zip((a,b),p,e)) and im[0].name(a-0x3ea00000+p[0])&im[1].name(b-0x3ea00000+p[1]): kind="the same variable of the processor's, the same low bits"
        if not kind and a>>31==b>>31==0x1ffffffff:
            if im[0].fn(a)&im[1].fn(b) and im[0].calls(a)&im[1].calls(b): kind='return to the same call'
            elif im[0].name(a)&im[1].name(b): kind='the same symbol'
    kind=kind or small(f,call,what,t)
    if kind: held[kind]+=1
    else: rest.setdefault((f,re.sub(r'0x[0-9a-f]+','#',what)),[0,l.strip()])[0]+=1
print(n,'rows;',dict(held)); print(sum(v[0] for v in rest.values()),'held by no check, in',len(rest))
for (f,w),(c,l) in rest.items(): print(c,l[:300])
sys.exit(1 if rest else 0)
