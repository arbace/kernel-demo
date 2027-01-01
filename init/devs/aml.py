# aml.py DIR: firmware of our own for the guest, as the ACPI specification writes it: DIR/boot (an SSDT there from the start: processors' tables, an ISA-like device), DIR/pcct mrrm nhlt lpit (whole tables), and on the output the later SSDT and one that comes and goes as C arrays for the module. Ours.
import sys,struct,uuid
B=bytes
def seg(s): return s.ljust(4,'_').encode()
def nm(s):
    p=b''
    while s and s[0] in '\\^': p+=s[0].encode(); s=s[1:]
    t=s.split('.') if s else []
    return p+(b'\0' if not t else seg(t[0]) if len(t)==1 else b'\x2e'+b''.join(map(seg,t)) if len(t)==2 else b'\x2f'+B([len(t)])+b''.join(map(seg,t)))
def plen(n):                              # a package's length counts itself
    for k in (1,2,3,4):
        m=n+k
        if k==1 and m<64: return B([m])
        if k>1 and m<1<<(4+8*(k-1)): return B([(k-1)<<6|m&15])+B([(m>>(4+8*i))&255 for i in range(k-1)])
def pk(op,b): return op+plen(len(b))+b
def v(x):
    if isinstance(x,(bytes,bytearray)): return bytes(x)
    if isinstance(x,str): return b'\x0d'+x.encode()+b'\0'
    if isinstance(x,(list,tuple)): return pk(b'\x12',B([len(x)])+b''.join(map(v,x)))
    if x in (0,1): return B([x])
    if x==~0: return b'\xff'
    return b'\x0a'+B([x]) if x<256 else b'\x0b'+struct.pack('<H',x) if x<65536 else b'\x0c'+struct.pack('<I',x) if x<1<<32 else b'\x0e'+struct.pack('<Q',x)
def buf(b,n=None): return pk(b'\x11',v(n or len(b))+b)
def name(n,x): return b'\x08'+nm(n)+v(x)
def scope(n,*t): return pk(b'\x10',nm(n)+b''.join(t))
def dev(n,*t): return pk(b'\x5b\x82',nm(n)+b''.join(t))
def meth(n,a,*t,ser=0): return pk(b'\x14',nm(n)+B([a|ser<<3])+b''.join(t))
def powr(n,lv,od,*t): return pk(b'\x5b\x84',nm(n)+B([lv])+struct.pack('<H',od)+b''.join(t))
def zone(n,*t): return pk(b'\x5b\x85',nm(n)+b''.join(t))
def region(n,sp,o,l): return b'\x5b\x80'+nm(n)+B([sp])+v(o)+v(l)
def fl(e): return b''.join((seg(n) if n else b'\0')+flen(w) for n,w in e)
def flen(w):                              # a field's width: the same form, its own bytes not counted
    if w<64: return B([w])
    return B([0x40|w&15,w>>4&255]) if w<4096 else B([0x80|w&15,w>>4&255,w>>12&255])
def field(r,f,*e): return pk(b'\x5b\x81',nm(r)+B([f])+fl(e))
def index(i,d,f,*e): return pk(b'\x5b\x86',nm(i)+nm(d)+B([f])+fl(e))
def bank(r,b,x,f,*e): return pk(b'\x5b\x87',nm(r)+nm(b)+v(x)+B([f])+fl(e))
def ret(x): return b'\xa4'+v(x)
def st(a,b): return b'\x70'+v(a)+b
def iff(c,*t): return pk(b'\xa0',v(c)+b''.join(t))
def els(*t): return pk(b'\xa1',b''.join(t))
def whl(c,*t): return pk(b'\xa2',v(c)+b''.join(t))
def op(o,*a): return o+b''.join(map(v,a))
N0=b'\0'; L=[B([0x60+i]) for i in range(8)]; A=[B([0x68+i]) for i in range(7)]
add=lambda a,b,t=N0: op(b'\x72',a,b,t); eq=lambda a,b: op(b'\x93',a,b); lt=lambda a,b: op(b'\x95',a,b); idx=lambda s,i,t=N0: op(b'\x88',s,i,t); deref=lambda x: op(b'\x83',x); note=lambda o,x: op(b'\x86',o,x)
def eisa(s): a,b,c=(ord(x)-64 for x in s[:3]); n=int(s[3:],16); x=a<<10|b<<5|c; return b'\x0c'+B([x>>8,x&255,n>>8,n&255])
def uu(s): return buf(uuid.UUID(s).bytes_le)
def gas(sp,w,o,acc,a): return buf(B([0x82,12,0,sp,w,o,acc])+struct.pack('<Q',a)+b'\x79\0')
END=b'\x79\0'
irq=lambda m,f=None: B([0x23 if f is not None else 0x22])+struct.pack('<H',m)+(B([f]) if f is not None else b''); dma=lambda m,f: B([0x2a,m,f]); io=lambda a,b,al,l: B([0x47,1])+struct.pack('<HHBB',a,b,al,l); fio=lambda a,l: B([0x4b])+struct.pack('<HB',a,l)
def big(t,b): return B([0x80|t])+struct.pack('<H',len(b))+b
mem24=lambda a,b,al,l: big(1,B([1])+struct.pack('<HHHH',a>>8,b>>8,al,l>>8)); mem32=lambda a,b,al,l: big(5,B([1])+struct.pack('<IIII',a,b,al,l)); fmem=lambda a,l,w=1: big(6,B([w])+struct.pack('<II',a,l)); vend=lambda b: big(4,b)
def aspace(t,kind,gf,tf,g,a,b,tr,l,src=b''): c={7:'<IIIII',8:'<HHHHH',10:'<QQQQQ'}[t]; return big(t,B([kind,gf,tf])+struct.pack(c,g,a,b,tr,l)+src)
xirq=lambda f,*i,src=b'': big(9,B([f,len(i)])+struct.pack('<%dI'%len(i),*i)+src)
def table(sig,b,rev=2,oid=b'DEVSOURS'): h=sig+struct.pack('<IBB6s8sI4sI',36+len(b),rev,0,b'DEVS  ',oid,1,b'OURS',1)+b; return h[:9]+B([-sum(h)&255])+h[10:]
R=0x20000000                              # the memory the word memmap= keeps from the kernel
def boot():
    m=lambda o,w=32: gas(0,w,0,{8:1,16:2,32:3,64:4}[w],R+o); p=lambda o,w=32: gas(10,w,0,0,o)
    cpc=[23,3,m(0),m(4),m(8),m(12),m(16),p(0),p(4),p(8),m(20),m(24),1000,m(32,64),m(40,64),m(48),m(52),gas(0,1,3,1,R+56),m(60),m(64),100,800,2000]
    cst=lambda *t: [len(t)]+[[buf(B([0x82,12,0,s,w,o,x])+struct.pack('<Q',a)+END),ty,la,po] for s,w,o,x,a,ty,la,po in t]
    c1=(0x7f,1,2,0,0,1,1,1000); c2=(1,8,0,1,0x80,2,50,500); c3=(1,8,0,1,0x84,3,200,100)
    cpu=lambda n,i: scope('\\_SB.CPUS.C%03X'%n,name('_PCT',[gas(1,8,0,1,0x80),gas(1,8,0,1,0x80)]),name('_PSS',[[f,p_,10,10,k,k] for k,(f,p_) in enumerate(((2000,30000),(1500,20000),(800,9000)))]),name('PPCV',0),meth('_PPC',0,ret(nm('PPCV'))),name('_PSD',[[5,0,0,0xfc,2]]),
        name('_PTC',[gas(0,8,0,1,R+0x80),gas(0,8,0,1,R+0x80)]),name('_TSS',[[100,1000,0,0,0],[50,500,0,5,5],[25,250,0,3,3]]),name('TPCV',0),meth('_TPC',0,ret(nm('TPCV'))),name('_TSD',[[5,0,0,0xfd,2]]),name('CSTV',0),meth('_CST',0,iff(eq(nm('CSTV'),1),ret(cst(c1,c2,c3))),iff(eq(nm('CSTV'),2),ret(cst(c2))),ret(cst(c1))),name('_CPC',cpc),
        meth('MORE',2,st(A[0],nm('CSTV')),note(nm('\\_SB.CPUS.C%03X'%n),0x81),ret(0)),meth('LESS',1,st(A[0],nm('PPCV')),st(A[0],nm('TPCV')),note(nm('\\_SB.CPUS.C%03X'%n),0x80),note(nm('\\_SB.CPUS.C%03X'%n),0x82),ret(0)))
    prs=B([0x31,0])+irq(0x20)+io(0x3e0,0x3f0,8,8)+dma(2,0)+B([0x31,5])+irq(0x80,0x18)+io(0x200,0x300,16,8)+mem32(0x21000000,0x22000000,4096,4096)+B([0x30])+irq(0x400)+mem24(0xd0000,0xe0000,4096,4096)+dma(8,0x21)+B([0x38])+END
    crs=irq(0x20)+io(0x3e0,0x3e0,8,8)+fio(0x2a0,4)+dma(4,0)+mem24(0xd0000,0xd0000,0,4096)+mem32(0x21000000,0x21000000,0,4096)+fmem(0x21004000,8192,0)+aspace(7,0,0xd,1,0,0x21010000,0x2101ffff,0,0x10000)+aspace(8,1,0xd,3,0,0x380,0x38f,0,0x10)+aspace(10,0,0xd,1,0,0x2100000000,0x21000fffff,0,0x100000)+aspace(8,2,0xd,0,0,0x40,0x4f,0,0x10)+xirq(0x0d,0x15)+vend(b'ours')+B([0x75])+b'small'+END
    osc=meth('\\_SB._OSC',4,op(b'\x8a',A[3],4,b'CAPS'),ret(A[3]),ser=1)
    ec=dev('EC0',name('_HID',eisa('PNP0C09')),name('_GPE',0x1a),name('_CRS',buf(io(0x378,0x378,1,1)+io(0x278,0x278,1,1)+END)),name('REGS',0),meth('_REG',2,st(A[1],nm('REGS'))),region('ECR',3,0,0xff),field('ECR',1,('ECA',8),('ECB',8),('ECW',16)),name('SAW',0),meth('_Q42',0,add(nm('SAW'),1,nm('SAW')),note(nm('\\_SB.LID0'),0x80)),meth('_Q07',0,add(nm('SAW'),16,nm('SAW'))),meth('GETA',0,ret(nm('ECA'))),meth('PUTB',1,st(A[0],nm('ECB')),ret(0)))
    return table(b'SSDT',osc+cpu(0,0)+b''.join(iff(op(b'\x5b\x12',nm('\\_SB.CPUS.C%03X'%n),L[0]),cpu(n,n)) for n in (1,2,3))+scope('\\_SB',ec,dev('ISA1',name('_HID',eisa('YMH0021')),name('_CID',eisa('DVS0100')),name('_UID',1),name('ONOF',15),meth('_STA',0,ret(nm('ONOF'))),name('CRSB',buf(crs)),meth('_CRS',0,ret(nm('CRSB'))),name('_PRS',buf(prs)),meth('_SRS',1,st(A[0],nm('CRSB')),st(15,nm('ONOF'))),meth('_DIS',0,st(13,nm('ONOF'))),name('_PRW',[0x1d,4])),
        dev('ISA2',name('_HID',eisa('PNPB006')),name('_CRS',buf(irq(0x80,0x18)+io(0x2b0,0x2b0,1,16)+END)))))
def rest():
    g=lambda sp,w,a,acc=3: struct.pack('<BBBBQ',sp,w,0,acc,a)
    pcct=struct.pack('<IQ',0,0)+struct.pack('<BB6xQQ',0,62,R+0x1000,0x100)+g(0,32,R+0x2000)+struct.pack('<QQIIH',0,1,100,0,0)+struct.pack('<BBIBBQQ',2,90,0x16,0,0,R+0x1100,0x100)+g(0,32,R+0x2004)+struct.pack('<QQIIH',0,1,100,0,0)+g(0,32,R+0x2008)+struct.pack('<QQ',0,1)
    rng=lambda a,l,f,x,y: struct.pack('<HHIQQHBBI',0,32,0,a,l,f,x,y,0)
    fmt=lambda ch,rate,bps,vb: struct.pack('<HHIIHHHHI',0xfffe,ch,rate,rate*ch*bps//8,ch*bps//8,bps,22,vb,(1<<ch)-1)+uuid.UUID('00000001-0000-0010-8000-00aa00389b71').bytes_le+struct.pack('<I',4)+b'cfg!'
    def ep(link,dt,di,bus,cfg,*f): b=struct.pack('<BBHHHIBBB',link,0,0x8086,0xae20,1,1,dt,di,bus)+struct.pack('<I',len(cfg))+cfg+B([len(f)])+b''.join(f)+B([0]); return struct.pack('<I',len(b)+4)+b
    nhlt=[ep(2,0,1,0,B([0,1,0xa]),fmt(2,48000,32,24),fmt(2,48000,16,16)),ep(2,0,1,1,B([0,1,0xf,3])+bytes(3*24),fmt(3,16000,16,16)),ep(3,0,0,2,B([0,0]),fmt(2,44100,16,16),fmt(8,96000,32,32))]
    ln=lambda i,f,a: struct.pack('<IIHHI',0,56,i,0,f)+g(0x7f,64,0x60,4)+struct.pack('<II',1000,100)+a+struct.pack('<Q',1000)
    ecdt=struct.pack('<BBBBQ',1,8,0,1,0x278)+struct.pack('<BBBBQ',1,8,0,1,0x378)+struct.pack('<IB',0,0x1a)+b'\\_SB.EC0\0'; return {'ecdt':table(b'ECDT',ecdt,1),'pcct':table(b'PCCT',pcct,1),'mrrm':table(b'MRRM',B([4,0])+bytes(26)+rng(0,0x10000000,3,1,2)+rng(0x10000000,0x10000000,1,3,0)+rng(0x40000000,0x1000,0,0,0),1),'nhlt':table(b'NHLT',B([len(nhlt)])+b''.join(nhlt)+struct.pack('<I',0),0),'lpit':table(b'LPIT',ln(0,0,g(0,64,R+0x100,4))+ln(1,0,g(0x7f,64,0x10,4))+ln(2,1,g(0,64,R+0x108,4)),0)}
PROP='daffd814-6eba-4d8c-8a91-bc9bbf4aa301'; SUB='dbb8e3e6-5886-4ba6-8795-1319f52a966b'; DATA='edb12dd0-363d-4085-a3d2-49522ca160c4'
def later():
    pr=lambda n,x: [n,x]; w=[]
    pwr=lambda n,l,o: powr(n,l,o,name('ONN_',0),name('CNT_',0),meth('_STA',0,ret(nm('ONN_'))),meth('_ON_',0,st(1,nm('ONN_')),b'\x75'+nm('CNT_')),meth('_OFF',0,st(0,nm('ONN_'))))
    crs=fmem(0x22000000,4096)+fmem(0x22002000,4096,0)+aspace(7,0,0xd,1,0,0x22100000,0x2210ffff,0,0x10000)+aspace(10,0,0xd,7,0,0x22200000,0x222fffff,0,0x100000)+aspace(7,1,0xd,3,0,0x3a0,0x3af,0,0x10)+io(0x3b0,0x3b0,1,4)+xirq(0x1f,0x14,0x15)+xirq(1,0x17)+vend(b'\x01'+uuid.UUID('12345678-1234-1234-1234-123456789abc').bytes_le+b'given')+END
    dsd=[uu(PROP),[pr('one',1),pr('many',[1,2,3,70000]),pr('word','a word'),pr('words',['x','yy','zzz']),pr('big',0x123456789abcdef),pr('peer',nm('\\_SB.DVB')),pr('peers',[nm('\\_SB.DVB'),1,2,nm('\\_SB.DVA.KID1'),7]),pr('named',[ '\\_SB.DVB',5]),pr('mixed',[1,'a',2]),pr('compatible',['devs,ours','devs,other'])],
        uu(SUB),[pr('node-a','NODA'),pr('node-r',nm('NODR')),pr('ports','PRTS'),pr('gone','GONE')],uu(DATA),[pr('bytes','BYTS')],uu('00112233-4455-6677-8899-aabbccddeeff'),[pr('alien',1)]]
    a=dev('DVA',name('_HID','DEVS0001'),name('_CID',['DEVS0100','PRP0001']),name('_UID','seven'),name('_SUB','SUBS0001'),name('_STR',buf('ours'.encode('utf-16le')+b'\0\0')),name('_DDN','a first'),name('_PXM',0),name('_CCA',1),name('_HRV',3),name('_DEP',[nm('\\_SB.DVB')]),
        name('_PR0',[nm('\\_SB.PWA'),nm('\\_SB.PWB')]),name('_PR1',[nm('\\_SB.PWB')]),name('_PR2',[nm('\\_SB.PWB')]),name('_PR3',[nm('\\_SB.PWA')]),name('_PRW',[0x1c,4,nm('\\_SB.PWB')]),name('PSTT',0),meth('_PS0',0,st(0,nm('PSTT'))),meth('_PS1',0,st(1,nm('PSTT'))),meth('_PS3',0,st(3,nm('PSTT'))),meth('_PSC',0,ret(nm('PSTT'))),name('DSWN',0),meth('_DSW',3,add(nm('DSWN'),1,nm('DSWN'))),name('_S3D',3),name('_S0W',4),name('_S4D',3),name('_PRE',[nm('\\_SB.PWA')]),
        name('_CRS',buf(crs)),name('_PRS',buf(crs)),meth('_SRS',1,st(A[0],b'\x5b\x31')),name('_DMA',buf(aspace(10,0,0xc,1,0,0,0xffffffff,0x100000000,0x100000000)+END)),name('_EJD','\\_SB.DVB'),name('_LCK',0),meth('_DSM',4,iff(eq(A[2],0),ret(buf(B([7])))),iff(eq(A[2],1),ret([A[1],A[2]])),ret('of us')),
        name('_DSD',dsd),name('BYTS',buf(b'some bytes')),name('NODA',[uu(PROP),[pr('inner',5),pr('back',nm('\\_SB.DVA'))],uu(SUB),[pr('deeper','NODD')]]),name('NODD',[uu(PROP),[pr('last','leaf')]]),name('NODR',[uu(PROP),[pr('by-ref',1)]]),
        name('PRTS',[uu(PROP),[pr('x',1)],uu(SUB),[pr('port@0','PRT0'),pr('port@1','PRT1')]]),name('PRT0',[uu(PROP),[pr('reg',0),pr('port',0)],uu(SUB),[pr('endpoint@0','EP00')]]),name('PRT1',[uu(PROP),[pr('reg',1),pr('port',1)],uu(SUB),[pr('endpoint@0','EP10')]]),name('EP00',[uu(PROP),[pr('reg',0),pr('endpoint',0),pr('remote-endpoint',[nm('\\_SB.DVB'),'port@0','endpoint@0'])]]),name('EP10',[uu(PROP),[pr('reg',0),pr('remote-endpoint',[nm('\\_SB.DVB'),'port@0','endpoint@0'])]]),
        dev('KID1',name('_ADR',1),name('_DSD',[uu(PROP),[pr('kid',1),pr('label','first')]]),name('_PR0',[nm('\\_SB.PWB')]),name('_PR3',[nm('\\_SB.PWB')])),dev('KID2',name('_ADR',2),name('_PLD',[buf(bytes([0x82,0,0,0,0,0,0,0,0x51,2,0,0,3,0,0,0,0,0,0,0]))])),
        meth('LPAT',0,ret(0)),name('LPTT',[0,100,50,200,100,400]))
    b=dev('DVB',name('_HID','DEVS0002'),name('_UID',8),name('ONOF',15),meth('_STA',0,ret(nm('ONOF'))),name('_DSD',[uu(PROP),[pr('two',2)],uu(SUB),[pr('port@0','PRT0')]]),name('PRT0',[uu(PROP),[pr('reg',0)],uu(SUB),[pr('endpoint@0','EP00')]]),name('EP00',[uu(PROP),[pr('reg',0),pr('remote-endpoint',[nm('\\_SB.DVA'),'port@0','endpoint@0'])]]),meth('_EJ0',1,st(0,nm('ONOF'))),name('_RMV',1),name('LATE',0),meth('_OST',3,st(A[1],nm('LATE'))),
        meth('SAID',1,note(nm('\\_SB.DVB'),A[0]),ret(0)),meth('BACK',0,st(15,nm('ONOF')),ret(0)),name('_CRS',buf(aspace(10,0,0xd,1,0,0x22400000,0x224fffff,0,0x100000)+END)))
    c=dev('DVC',name('_HID','DEVS0003'),name('_DEP',[nm('\\_SB.EC0'),nm('\\_SB.DVB')]),name('LPAT',[0,100,50,200,100,400]),name('_DSD',[uu(PROP),[pr('good',1),pr('bad',[[1]])]]))
    ps=dev('ADP',name('_HID','ACPI0003'),name('ACON',1),meth('_PSR',0,ret(nm('ACON'))),name('_PCL',[nm('\\_SB')]))+dev('BAT',name('_HID',eisa('PNP0C0A')),name('_UID',1),name('_STA',0x1f),name('_BIF',[1,5000,4800,1,11100,300,100,10,10,'model','serial','LION','ours']),name('_BST',[1,900,3000,11500]),meth('_BTP',1,st(A[0],b'\x5b\x31')),name('_PCL',[nm('\\_SB')]))
    lid=dev('LID0',name('_HID',eisa('PNP0C0D')),name('OPEN',1),meth('_LID',0,ret(nm('OPEN'))),name('_PRW',[0x1b,3]))+dev('PWRB',name('_HID',eisa('PNP0C0C')))+dev('SLPB',name('_HID',eisa('PNP0C0E')))
    fan=dev('FAN0',name('_HID',eisa('PNP0C0B')),name('_PR0',[nm('\\_SB.PWF')]))+dev('FAN1',name('_HID',eisa('PNP0C0B')),name('_UID',4),name('_FIF',[0,1,0,1]),name('_FPS',[0,[0,~0,1000,30,1],[50,~0,2000,60,2],[100,~0,3000,90,3]]),name('SPED',50),meth('_FSL',1,st(A[0],nm('SPED'))),meth('_FST',0,name('FSTB',[0,0,2000]),st(nm('SPED'),idx(nm('FSTB'),1)),ret(nm('FSTB'))))
    tz=zone('\\_TZ.TZ0',name('TEMP',3000),meth('_TMP',0,ret(nm('TEMP'))),name('_CRT',3800),name('_HOT',3700),name('_PSV',3500),name('_AC0',3400),name('_AC1',3300),name('_AL0',[nm('\\_SB.FAN0')]),name('_AL1',[nm('\\_SB.FAN1')]),name('_PSL',[nm('\\_SB.CPUS.C000')]),name('_TC1',1),name('_TC2',2),name('_TSP',50),name('_TZP',0),name('_TZD',[nm('\\_SB.CPUS.C000')]),name('_STR',buf('hot'.encode('utf-16le')+b'\0\0')),meth('SETT',1,st(A[0],nm('TEMP')),note(nm('\\_TZ.TZ0'),0x80),ret(0)))
    box=dev('BOX',name('_HID','ACPI0004'),name('_UID',3),name('ONOF',15),meth('_STA',0,ret(nm('ONOF'))),meth('_EJ0',1,st(0,nm('ONOF'))),name('LATE',0),meth('_OST',3,add(nm('LATE'),A[1],nm('LATE'))),meth('SAID',1,note(nm('\\_SB.BOX'),A[0]),ret(0)),meth('BACK',0,st(15,nm('ONOF')),ret(0)),dev('INB',name('_HID','DEVS0006'),name('_UID',1)))
    # what the interpreter does: each method gives an answer
    mth=[meth('T000',0,st(0x1234,L[0]),st(0xff,L[1]),add(L[0],L[1],L[2]),op(b'\x74',L[2],5,L[2]),op(b'\x77',L[2],3,L[3]),op(b'\x78',L[3],100,L[4],L[5]),op(b'\x79',L[5],4,L[5]),op(b'\x7a',L[5],2,L[5]),op(b'\x7b',L[5],0xfff,L[5]),op(b'\x7d',L[5],0x8000,L[5]),op(b'\x7f',L[5],0x11,L[5]),op(b'\x7c',L[5],3,L[6]),op(b'\x7e',L[5],3,L[7]),ret(add(L[5],L[4]))),
     meth('T001',0,op(b'\x73','abc','def',L[0])+op(b'\x73',buf(b'\1\2'),buf(b'\3'),L[1])+op(b'\x73',5,7,L[2])+op(b'\x73','n',0x1f,L[3])+op(b'\x73',L[0],L[3],L[4])+ret(L[4])),
     meth('T002',0,op(b'\x98',0xbeef,L[0]),op(b'\x97',buf(b'\1\2\xff'),L[1]),op(b'\x99','0x1234',L[2]),op(b'\x5b\x29',1234,L[3]),op(b'\x5b\x28',0x4321,L[4]),op(b'\x96',0x11223344,L[5]),op(b'\x9c',buf(b'text\0more'),~0,L[6]),op(b'\x73',L[0],L[1],L[7]),op(b'\x73',L[7],L[6],L[7]),op(b'\x73',L[7],L[3],L[7]),op(b'\x73',L[7],L[4],L[7]),op(b'\x73',L[7],L[2],L[7]),ret(L[7])),
     meth('T003',0,op(b'\x9e','a long string',2,4,L[0]),op(b'\x9e',buf(bytes(range(10))),3,5,L[1]),ret(L[1])),meth('T004',0,ret(op(b'\x89',[1,5,9,13,9],b'\x01',9,b'\x00',0,3))),meth('T005',0,op(b'\x82',0x5000,L[0]),op(b'\x81',0x5000,L[1]),ret(add(op(b'\x79',L[0],8,N0),L[1]))),
     meth('T006',0,st(0,L[0]),st(0,L[1]),whl(lt(L[0],20),b'\x75'+L[0],iff(op(b'\x85',L[0],2,N0),b'\x9f'),iff(op(b'\x94',L[0],15),b'\xa5'),add(L[1],L[0],L[1])),ret(L[1])),meth('T007',0,name('PKG',[1,'two',buf(b'3'),[4,5]]),st(9,idx(nm('PKG'),0)),st(deref(idx(nm('PKG'),3)),L[0]),add(deref(idx(L[0],1)),op(b'\x87',nm('PKG')),L[1]),st(L[1],idx(nm('PKG'),1)),ret(nm('PKG'))),
     meth('T008',0,st(b'\x71'+L[1],L[0]),st(5,L[1]),ret(op(b'\x8e',L[0]))),meth('T009',0,b'\x5b\x01'+nm('MTX')+b'\x03',op(b'\x5b\x23',nm('MTX'))+struct.pack('<H',100),b'\x5b\x27'+nm('MTX'),b'\x5b\x02'+nm('EVT'),b'\x5b\x24'+nm('EVT'),op(b'\x5b\x25',nm('EVT'),10,L[0]),b'\x5b\x26'+nm('EVT'),ret(7),ser=1),
     meth('T00A',0,name('BUF',buf(bytes(range(16)))),b'\x5b\x13'+nm('BUF')+v(12)+v(20)+nm('BFLD'),op(b'\x8d',nm('BUF'),3)+nm('BIT0'),op(b'\x8c',nm('BUF'),4)+nm('BYT0'),op(b'\x8b',nm('BUF'),6)+nm('WRD0'),op(b'\x8a',nm('BUF'),8)+nm('DWD0'),op(b'\x8f',nm('BUF'),8)+nm('QWD0'),st(0xabcde,nm('BFLD')),st(1,nm('BIT0')),st(0x77,nm('BYT0')),add(nm('WRD0'),nm('DWD0'),nm('DWD0')),ret(nm('BUF')),ser=1),
     region('MEMR',0,R+0x3000,0x100),field('MEMR',0x11,('F001',1),('F002',7),('F003',12),(None,4),('F004',40),('FBNK',8),('FIDX',8),('FDAT',8)),field('MEMR',0x41,(None,1024),('G001',4),('G002',9)),index('FIDX','FDAT',1,('IDX0',8),('IDX1',4),('IDX2',12)),bank('MEMR','FBNK',2,1,(None,512),('BNK0',16)),
     meth('T00B',0,st(1,nm('F001')),st(0x55,nm('F002')),st(0x123,nm('F003')),st(0x1122334455,nm('F004')),st(3,nm('G001')),st(0x1ff,nm('G002')),st(0x42,nm('IDX0')),st(0x123,nm('IDX2')),st(0x99,nm('BNK0')),ret(add(nm('F004'),nm('F003')))),meth('T00C',1,iff(eq(op(b'\x8e',A[0]),1),ret(add(A[0],1))),iff(eq(op(b'\x8e',A[0]),2),ret(op(b'\x73',A[0],'!',N0))),ret(op(b'\x87',A[0]))),meth('T00D',1,iff(eq(A[0],0),ret(1)),ret(op(b'\x77',A[0],meth_call('T00D',op(b'\x74',A[0],1,N0)),N0))),
     meth('T00E',0,op(b'\x9d','copied',L[0]),st(L[0],L[1]),iff(op(b'\x5b\x12',nm('\\NONE'),L[2]),ret(0)),b'\x5b\x21'+v(10),b'\x5b\x22'+v(2),st(b'\x5b\x30',L[3]),st('told',b'\x5b\x31'),ret(L[1])),meth('T00F',0,ret(op(b'\x78',1,0,L[0],L[1]))),meth('T010',0,ret(deref(idx([1,2],5)))),meth('T011',0,ret(nm('\\_SB.DVA.NONE'))),meth('T012',0,op(b'\x5b\x32')+b'\x01'+struct.pack('<I',0x55)+v(3),ret(1)),
     meth('T013',0,ret(op(b'\x5b\x1f','SSDT','DEVS','DEVSLOAD','\\_SB','',0))),meth('T014',0,ret(op(b'\x90',op(b'\x91',0,1),op(b'\x92'+b'\x93',1,2)))),meth('T015',0,ret(deref(b'\x71'+nm('\\_SB.DVA._S3D')))),meth('T016',0,op(b'\x73',nm('\\_SB.DVA'),nm('\\_SB.PWA'),L[0]),ret(L[0])),meth('T017',0,ret(op(b'\x99','12345678901234567890123',N0))),
     name('T018',[[1,5000,1,'x']]) ,name('MIX',[1,'s',buf(b'b'),nm('\\_SB.DVA'),[2]])]
    chk=dev('CHK',name('_HID','DEVS0004'),name('_BIF',[1,2,3]),name('_BCL',[90,50,10,20]),name('_ALR',[[70,300],[30,10],[90,500]]),name('_FDE',buf(b'\1\0\0\0\1')),name('_FIX',[eisa('DVS0009')]),name('_TSS',[[25,250,0,3,3],[100,1000,0,0,0],[50,500,0,5,5]]),name('_PSS',[[800,9000,1,1,2,2],[2000,30000,1,1,0,0],[1500,20000,1,1,1,1]]),name('_CST',[3,[buf(b'\x79\0'),3,1,1],[buf(b'\x79\0'),1,1,1],[buf(b'\x79\0'),2,1,1]]),name('_CID','*pnp0c0f'),name('_PRT',[[0xffff,0,0,16]]),name('_DOS',5),name('_HPP',['a',2,3,4]),name('_STR','not a buffer'),name('_MLS',['en',buf(b'x\0\0\0')]),name('_PLD',buf(bytes(20))),name('_PRS',7),name('_UPC',[1,0]))
    return table(b'SSDT',scope('\\_SB',pwr('PWA',0,1),pwr('PWB',3,2),pwr('PWF',0,0),a,b,c,box,ps,lid,fan,chk,*mth)+tz,oid=b'DEVSLATE')
def meth_call(n,*a): return nm(n)+b''.join(map(v,a))
def goes(): return table(b'SSDT',scope('\\_SB',dev('DVG',name('_HID','DEVS0005'),name('_CRS',buf(fmem(0x22800000,4096)+END)),name('HERE',1),b'\x5b\x01'+nm('GMTX')+b'\0',region('GREG',0,R+0x3800,16),field('GREG',1,('GF00',8)))),oid=b'DEVSGOES')
def loaded(): return table(b'SSDT',scope('\\',name('LDED',0x77)),oid=b'DEVSLOAD')
if __name__=='__main__':
    d=sys.argv[1]; t=dict(rest(),boot=boot(),load=loaded()) 
    for k,b in t.items(): open(d+'/'+k+'.aml','wb').write(b)
    print('/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */')
    for k,b in (('later',later()),('goes',goes())): open(d+'/'+k+'.aml','wb').write(b); print('static const u8 aml_%s[] = {%s};'%(k,','.join(map(str,b))))
