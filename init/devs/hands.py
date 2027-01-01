# hands.py OUT SECONDS QEMU ARG..: a hand on the machine from outside. The guest writes "hands: WORDS" on its serial line and waits for a byte; WORDS go to QEMU's monitor, its answer into OUT.hands, and the guest gets its byte. Ours.
import os,socket,subprocess,sys,threading
out,limit=sys.argv[1],float(sys.argv[2]); sock=out+'.%d.sock'%os.getpid()
p=subprocess.Popen(sys.argv[3:]+['-serial','stdio','-monitor','unix:%s,server=on,wait=off'%sock],stdin=subprocess.PIPE,stdout=subprocess.PIPE,bufsize=0)
late=[False]
def stop(): late[0]=True; p.kill()
t=threading.Timer(limit,stop); t.start(); m=None; notes=open(out+'.hands','w')
def prompt():
    b=b''
    while not b.endswith(b'(qemu) '):
        c=m.recv(4096)
        if not c: break
        b+=c
    return b.decode(errors='replace')
def ask(w):
    global m
    if m is None: m=socket.socket(socket.AF_UNIX); m.connect(sock); prompt()
    m.sendall(w.encode()+b'\n'); return prompt()
with open(out+'.txt','wb') as f:
    for l in iter(p.stdout.readline,b''):
        f.write(l); f.flush(); x=l.decode(errors='replace').strip()
        if x.startswith('hands: '):
            try: a=ask(x[7:]) if x[7:]!='nothing' else ''
            except OSError as e: a='the monitor is gone: %s'%e
            notes.write('> %s\n%s\n'%(x[7:],a)); notes.flush()
            try: p.stdin.write(b'\n')
            except OSError: pass
r=p.wait(); t.cancel()
sys.exit(124 if late[0] else r)
