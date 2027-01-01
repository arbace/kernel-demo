"""arm64_round.py: the round of boots of an arm64 kernel beside the C kernel's (bin/arm64-round, plan/ARM64.md, "The round").
A part is a table of machines; each machine is started with the C kernel twice and with ours once. The C kernel's transcripts are kept in the store by everything that went into them (kernel, archive, words, machine, QEMU,
firmware) and not made again. What is compared: every line, without what follows from the build or the clock (R below), as many times as it comes. A line of ours that the C kernel shows as often in one of its boots is no difference."""
import collections, concurrent.futures, glob, hashlib, json, os, re, shutil, struct, subprocess, sys, threading, time
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); HERE = REPO + '/ref/arm64/'
STORE = os.environ['KERNEL_DEMO_STORE'] + '/arm64/round/'; QEMU = 'qemu-system-aarch64'
def digest(p):
    h = hashlib.sha256()
    with open(p, 'rb') as f:
        while b := f.read(1 << 20): h.update(b)
    return h.hexdigest()
def table(p): return [l.split('\t') for l in open(p).read().splitlines() if l and l[0] != '#']

# --- the machines
WORDS = 'console=ttyAMA0 %srdinit=/init panic=-1 nokaslr printk.time=0 lsm=landlock,lockdown,yama,loadpin,safesetid,integrity,apparmor'
A, UART = WORDS % 'earlycon ', WORDS % 'earlycon=pl011,0x9000000 '
TAIL = '-nographic -no-reboot -nodefaults -serial stdio -monitor none'.split()
IC, RTC = '-icount shift=1,sleep=off'.split(), '-rtc base=2026-12-23T12:00:00,clock=vm'.split()
def m(machine, cpu, n, *more): return ['-M', machine, '-cpu', cpu, '-smp', str(n), *more]
G2, G3 = 'virt,gic-version=2', 'virt,gic-version=3'
def boot(args, words=A, initrd=(), **k): return dict(args=[*args, *([] if any(a == '-m' for a in args) else ['-m', '1G'])], words=words, initrd=list(initrd), **k)
def three(prog, words=A, **k):        # one processor by instructions counted, two, one with GICv3
    return {'ic': boot(m(G2, 'cortex-a53', 1, *IC, *RTC), words, [prog], **k), 'smp2': boot(m(G2, 'cortex-a53', 2), words, [prog], **k), 'n1': boot(m(G3, 'neoverse-n1', 1), words, [prog], **k)}
def two(machine, more, words, initrd, **k): return {'ic': boot(m(machine, 'cortex-a57', 1, *IC, *more), words, initrd, **k), 'smp2': boot(m(machine, 'neoverse-n1', 2, *more), words, initrd, **k)}
def split(s): return s.split()
PCI = split('''-device pcie-root-port,id=rp1,chassis=1,slot=1 -device virtio-rng-pci,bus=rp1 -drive if=none,id=d0,file=disk.img,format=raw,snapshot=on -device virtio-blk-pci,drive=d0 -netdev user,id=n0,restrict=on
 -device virtio-net-pci,netdev=n0,romfile= -device virtio-balloon-pci -device virtio-serial-pci -device qemu-xhci -device usb-kbd''')
MANY = split('''-m 1G,slots=4,maxmem=2G -object memory-backend-ram,id=m1,size=128M -device pc-dimm,memdev=m1,id=dimm1 -object memory-backend-file,id=er,size=64K,share=on,mem-path=erst -device acpi-erst,memdev=er
 -device pcie-root-port,id=rp1,chassis=1,slot=1 -device virtio-rng-pci,bus=rp1 -drive if=none,id=d0,file=disk.img,format=raw,snapshot=on -device virtio-blk-pci,drive=d0 -netdev user,id=n0,restrict=on -device virtio-net-pci,netdev=n0
 -device virtio-balloon-pci -device virtio-serial-pci,id=vs0 -chardev file,id=vc0,path=hvc0 -device virtconsole,bus=vs0.0,chardev=vc0
 -chardev socket,id=mq,path=sock,server=on,wait=off -mon chardev=mq,mode=control -chardev socket,id=mg,path=sock -device virtserialport,bus=vs0.0,nr=2,chardev=mg,name=monitor
 -device virtio-serial-pci,id=vs1,disable-modern=on,disable-legacy=off -chardev file,id=vc1,path=hvc1 -device virtconsole,bus=vs1.0,chardev=vc1
 -chardev file,id=ps0,path=pci-serial -device pci-serial,chardev=ps0 -device ramfb -device qemu-xhci,id=xh -device usb-kbd,bus=xh.0 -device usb-ehci -device piix3-usb-uhci -device pci-ohci''')
FLASH = split('-drive if=pflash,unit=1,file=@tables/flash.img,format=raw,snapshot=on')
OFF = split('disable-legacy=on,disable-modern=off,iommu_platform=on')[0]
BEHIND = split(f'''-device virtio-rng-pci,{OFF} -drive if=none,id=d0,file=zero.img,format=raw,snapshot=on -device virtio-blk-pci,drive=d0,{OFF} -netdev user,id=n0,restrict=on -device virtio-net-pci,netdev=n0,{OFF}
 -device e1000e -device qemu-xhci -device ahci''')
CARDS = split('''-drive file=d0,if=none,id=d0,format=raw -device virtio-blk-pci,drive=d0,serial=first,addr=4 -drive file=d1,if=none,id=d1,format=raw -device virtio-blk-pci,drive=d1,serial=second,addr=5
 -netdev hubport,id=n0,hubid=0 -netdev hubport,id=n1,hubid=0 -device virtio-net-pci,netdev=n0,mac=02:00:00:00:00:10,addr=6,romfile= -device virtio-net-pci,netdev=n1,mac=02:00:00:00:00:11,addr=7,romfile=''')
TREE = split('-device virtio-serial-pci,id=vs0 -chardev file,id=vc0,path=hvc0 -device virtconsole,bus=vs0.0,chardev=vc0 -dtb own.dtb -drive if=pflash,unit=1,file=own.flash,format=raw,snapshot=on')
def devices(machine='', smmu=False, front=None, words='', more=()):
    w = '%s acpi=on trace_event=%s:* video=Virtual-1:640x480 md=0,/dev/vda1' % (UART, 'iommu' if smmu else 'dev') + (' ' + words if words else '')
    return two(G3 + (',iommu=smmuv3' if smmu else ',ras=on') + machine, [*MANY, *(FLASH if front else []), '-bios', '@uefi', *more], w, [*(['tables/%s.cpio' % front] if front else []), 'programs/devices.cpio'])
W = 'without=iommu,power,speeds,serials,consoles'
def parts():
    p, P = {}, lambda n: 'programs/%s.cpio' % n
    nohz = A + ' nohz_full=1 rcu_nocbs=1 threadirqs'; six = ('small', 'second', 'third', 'fourth', 'fifth', 'sixth')
    p['programs'] = {**{'%s-%s' % (n, k): b for n in six for k, b in three(P(n), typed=n == 'sixth').items()}, **{'nohz-%s-%s' % (n, k): b for n in six[3:] for k, b in three(P(n), nohz, typed=True).items()}}
    p['acpi'] = two(G3, ['-bios', '@uefi'], UART + ' acpi=on', [P('fifth')]); p['acpi-devices'] = two(G3, ['-bios', '@uefi', *PCI], UART + ' acpi=on', [P('fifth')])
    d = dict(tables=devices(front='tables'), smmu=devices(smmu=True), mbigen=devices(front='mbigen', words=W + ',rom,again,slots,memory,monitor'), thunder=devices(',x-oem-id=CAVIUM,x-oem-table-id=THUNDERX', front='thunder', words=W + ',memory,monitor'),
             xgene=devices(',x-oem-id=APM   ,x-oem-table-id=XGENE   ', front='xgene', words=W + ',memory,monitor'), viommu=devices(words=W, more=['-device', 'virtio-iommu-pci']), dt=two(G3 + ',virtualization=on', TREE, A.replace(' lsm=', ' mem=896M lsm='), [P('devices')], tree=True))
    p['devices'] = {'%s-%s' % (n, k): b for n, x in d.items() for k, b in x.items()}
    p['network'] = two(G3, [], A, [P('network')]); el2 = 'virt,virtualization=on,gic-version=3'
    p['guest'] = {'%s-%d' % (c, n): boot([*m(el2, cpu, n, *IC), '-accel', 'tcg'], A, [P('guest')]) for n in (1, 2) for c, cpu in (('nvhe', 'cortex-a57'), ('vhe', 'neoverse-n1'))}
    trap = ''.join(' kvm-arm.vgic_v3_%s_trap=1' % x for x in ('group0', 'group1', 'common')); x = lambda n, w: boot([*m(el2, 'cortex-a57', n, *IC), '-accel', 'tcg,tb-size=256', '-nic', 'none'], A + w, [P('protected')])
    prot = ' kvm-arm.mode=protected'; p['protected'] = {'plain-1': x(1, ''), 'protected-1': x(1, prot), 'protected-2': x(2, prot), 'plain-trapped': x(1, trap), 'protected-trapped': x(1, prot + trap)}
    for n in ('modules', 'modules-rust'): p[n] = two(G3, CARDS, A, [P(n)], disks=True, **(dict(beside=[P('modules')]) if n == 'modules-rust' else {}))        # beside: what the C kernel starts with instead
    p['smmu'] = {k: boot(m(G3 + ',iommu=smmuv3', 'cortex-a57', 1, *IC, *BEHIND), UART + ' tp_printk trace_event=iommu:*' + w, [P('fifth')]) for k, w in (('translated', ''), ('passed-through', ' iommu.passthrough=1'), ('strict', ' iommu.strict=1'))}
    seed = split('-object rng-random,id=g,filename=/dev/urandom -device virtio-rng-pci,rng=g'); k = UART.replace(' nokaslr', ''); e = lambda w, *a, dt='': boot(m(G3 + dt, 'cortex-a57', 1, *IC, *a), w, [P('fifth')], moves=w == k or w == k + ' acpi=on')
    p['early'] = {'kaslr': e(k), 'uefi-kaslr': e(k + ' acpi=on', '-bios', '@uefi', *seed), 'uefi-tree': e(UART, '-bios', '@uefi', dt=',acpi=off'), 'uefi-tree-kaslr': e(k, '-bios', '@uefi', *seed, dt=',acpi=off')}
    s = lambda w, i, *a: boot(m(G3, 'cortex-a57', 1, *IC, '-bios', '@uefi', *a), UART + ' acpi=on efi=debug' + w, i, stub=True)
    p['stub'] = {'plain': s('', [P('fifth')]), 'no-file': {**s(' initrd=\\no\\such-file.img', []), 'ends': 'panic'}, 'screen': s(' video=efifb:list', [P('fifth')], '-device', 'ramfb')}
    p['four'] = {'%s-%s' % (n, c): boot(m(g, cpu, 4), A, [P(n)]) for n in ('small', 'second', 'fifth') for c, g, cpu in (('gic2', G2, 'cortex-a53'), ('gic3', G3, 'neoverse-n1'))}
    w = 'console=ttyAMA0 earlycon panic=-1 nokaslr printk.time=0 sysrq_always_enabled'
    p['panic'] = {'%s-%s' % (n, c): boot(m(g, cpu, 1, *IC), w + a, i, ends='panic', traces=n == 'warn') for c, g, cpu in (('gic2', G2, 'cortex-a53'), ('gic3', G3, 'neoverse-n1'))
                  for n, a, i in (('no-root', ' root=/dev/none', []), ('no-program', ' rdinit=/proc', [P('small')]), ('warn', ' root=/dev/none panic_print=0x7f panic_on_warn=1', []))}
    p['panic']['keys'] = boot(m(G2, 'cortex-a53', 1, *IC), w + ' rdinit=/init', [P('fifth')], keys='pmc', ends='sysrq: Trigger a crash', shapes=True)
    q = 'console=ttyAMA0 rdinit=/init panic=-1 nokaslr printk.time=0 '; one, many = m(G3, 'cortex-a53', 1, '-m', '512M'), m(G3, 'neoverse-n1', 4, '-m', '512M')
    p['random'] = {'one': boot(one, q + 'quiet', [P('random')]), 'four': boot(many, q + 'quiet', [P('random')])}
    p['sleepers'] = {'one': boot(one, q + 'quiet', [P('sleepers')], sleepers=True)}
    p['faults'] = {'one': boot(one, q.replace('panic=-1 ', '') + 'ignore_loglevel arbace.guest', [P('faults')]), 'four': boot(many, q.replace('panic=-1 ', '') + 'ignore_loglevel arbace.guest', [P('faults')])}
    p['smash'] = {k: boot(a, q + 'arbace.guest', [P('smash')], ends='behind the array; written over its end') for k, a in (('one', m(G3, 'max', 1, *IC)), ('two', m(G3, 'max', 2)))}        # (max: a processor that signs return addresses)
    p['own-machine'] = {'%s-%d' % (n, c): dict(own=c, args=[], words=A, initrd=[P(n)]) for n in six[:5] for c in (1, 2)}
    p['short'] = {**{'%s-%s' % (n, k): b for n in ('second', 'third', 'fifth') for k, b in (('ic', three(P(n))['ic']), ('four', boot(m(G3, 'neoverse-n1', 4), A, [P(n)])))}, **{'devices-dt-' + k: b for k, b in d['dt'].items()}, **{'network-' + k: b for k, b in p['network'].items()}, 'panic': p['panic']['no-root-gic3'], 'panic-warn': p['panic']['warn-gic2'], 'own-machine': p['own-machine']['second-1'], 'guest-plain': p['protected']['plain-1'], 'guest-protected': p['protected']['protected-2'],
                  'random': p['random']['one'], 'sleepers': p['sleepers']['one'], 'faults': p['faults']['one']}
    return p
def record():                         # the ten machines of ref/arm64/boots.tsv, whose transcripts are records: one after the other, nothing else beside them
    r, n1 = {}, 'neoverse-n1'
    for p in ('second', 'third'): r.update({p + '-gic2': m(G2, 'cortex-a53', 1, *IC, *RTC), p + '-gic2-smp2': m(G2, 'cortex-a53', 2), p + '-gic3': m(G3, n1, 1)})
    r.update({'fourth-gic2': m(G2, 'cortex-a53', 1, *IC, *RTC), 'fourth-gic2-smp2': m(G2, 'cortex-a53', 2, *RTC), 'fourth-gic3-smp2': m(G3, n1, 2, *RTC), 'fourth-max': m('virt,gic-version=3,mte=on', 'max', 1, *IC, *RTC)})
    return {n: boot(a, A + (' ' if n[:6] == 'fourth' else ''), ['programs/%s.cpio' % n.split('-')[0]]) for n, a in r.items()}

# --- a boot
SAYS = {b'three letters': b'abc', b'a line': b'hello\n', b'a line mended': b'helxx\x7f\x7fo!\n', b'a line given up': b'never\x15new\n', b'an interrupt': b'\x03', b'six hundred': b'0123456789' * 60, b'one': b'x', b'after the move': b'moved', b'again': b'again'}
def types(q, out, limit):             # a line "feed: WORDS" of the program's is answered on the serial line a fifth of a second later
    line = b''; t = threading.Timer(limit, q.kill); t.start()
    def say(b):
        time.sleep(.2)
        try: q.stdin.write(b); q.stdin.flush()
        except OSError: pass
    while c := q.stdout.read(4096):
        out.write(c); line += c
        while b'\n' in line:
            l, line = line.split(b'\n', 1); l = l.strip(b'\r')
            if l[:6] == b'feed: ' and l[6:] in SAYS: threading.Thread(target=say, args=(SAYS[l[6:]],), daemon=True).start()
    r = q.wait(); t.cancel(); return r
def strikes(q, out, keys, limit):     # once the program has begun, a break and a key on the serial line, one after the other (-serial mon:stdio: C-a b)
    os.set_blocking(q.stdout.fileno(), False); t, last, k, b = time.time(), 0, 0, b''
    while q.poll() is None and time.time() - t < limit:
        c = q.stdout.read() or b''; b += c; out.write(c)
        if b'init: begins' in b and k < len(keys) and time.time() - last > 1.5: q.stdin.write(b'\x01b' + keys[k].encode()); q.stdin.flush(); k += 1; last = time.time()
        time.sleep(.02)
    if q.poll() is None: q.kill()
    out.write(q.stdout.read() or b''); return q.wait()
def uefi(): return next(d + '/edk2-aarch64-code.fd' for d in subprocess.run([QEMU, '-L', 'help'], capture_output=True, text=True, check=True).stdout.split() if os.path.exists(d + '/edk2-aarch64-code.fd'))
def place(a): return a.replace('@uefi', uefi()).replace('@tables', STORE + 'tables')
AT_ONCE = threading.BoundedSemaphore(int(os.environ.get('BOOTS', '6')))
def run(*a):
    with AT_ONCE: return start(*a)
def start(image, b, out, limit=580):    # OUT.txt what the serial line said, OUT.err QEMU's words; the machine's own files in a directory of its own, removed after. The program's status
    d = out + '.d'; shutil.rmtree(d, ignore_errors=True); os.makedirs(d); initrd = None
    if len(b['initrd']) == 1: initrd = STORE + b['initrd'][0]
    elif b['initrd']:
        initrd = d + '/initrd'
        with open(initrd, 'wb') as f: [f.write(open(STORE + i, 'rb').read()) for i in b['initrd']]
    if 'own' in b: c = [os.environ['A64M_EXE'], 'run', '--idregs', os.environ['A64M_IDREGS'], '--smp', str(b['own']), '--mem', '1024', '--initrd', initrd, '--cmdline', b['words'], image]
    else:
        args = [place(a) for a in b['args']]; part = bytes.fromhex('00010100' '83feffff') + struct.pack('<II', 2048, 8192); disk = bytearray(8 << 20); disk[446:462] = part; disk[510:512] = b'\x55\xaa'
        if any('file=disk.img' in a for a in args): open(d + '/disk.img', 'wb').write(disk)
        if any('file=zero.img' in a for a in args): open(d + '/zero.img', 'wb').truncate(8 << 20)
        if b.get('disks'): [open(d + '/' + n, 'wb').truncate(32 << 20) for n in ('d0', 'd1')]
        if b.get('tree'):             # QEMU's own device tree, then ours made from it
            k = args.index('-dtb'); base = args[:]; base[1] += ',dumpdtb=base.dtb'; del base[k:]; subprocess.run([QEMU, *base, *TAIL], cwd=d, stdin=subprocess.DEVNULL, capture_output=True); subprocess.run([sys.executable, '-I', STORE + 'tables/tree.py', 'base.dtb', 'own.dtb', 'own.flash'], cwd=d, check=True)
        c = [QEMU, *args, *(['-nographic', '-no-reboot', '-nodefaults', '-serial', 'mon:stdio'] if b.get('keys') else TAIL), '-kernel', image, *(['-initrd', initrd] if initrd else []), '-append', b['words']]
    with open(out + '.txt', 'wb') as o, open(out + '.err', 'wb') as e:
        if b.get('typed') or b.get('keys'):
            q = subprocess.Popen(c, cwd=d, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=e, bufsize=0); st = types(q, o, 300) if b.get('typed') else strikes(q, o, b['keys'], 60)
        else:
            try: st = subprocess.run(c, cwd=d, stdin=subprocess.DEVNULL, stdout=o, stderr=e, timeout=limit).returncode
            except subprocess.TimeoutExpired: st = 'timeout'
    shutil.rmtree(d); return st

# --- what is compared
R = [(re.compile(a), b) for a, b in ((r'\bpid=\d+', 'pid=N'), (r'PID: \d+', 'PID: N'), (r'[a-z]+\[\d+\]: (?=unhandled)', 'process: '), (r'^\[ *\d+\.\d+\] ', ''), (r'^process \d+ (\(\w+\) no longer affine to cpu)\d', r'process N \1N'), (r'^note: (\w+)\[\d+\]', r'note: \1[N]'), (r'audit\([\d.:]+\)', 'audit(T)'), (r'\b(SMBIOS 3\.0|MEMATTR|ACPI 2\.0|INITRD|RNG|MEMRESERVE)=0x[0-9a-f]+', r'\1=A'),
     (r's\d+ r\d+ d\d+ u\d+', 'sizes'), (r'^Memory: .*', 'Memory: sizes'), (r'^\d+ pages in range', 'N pages in range'), (r'Freeing unused kernel memory: \d+K', 'Freeing unused kernel memory'), (r'Total pages: \d+', 'Total pages: N'), (r'setting system clock to .*', 'setting system clock'),
     (r'issued \d+ msec ago', 'issued N msec ago'), (r'(\w+)\+0x[0-9a-f]+/0x[0-9a-f]+', r'\1'), (r'CPU#?:? ?\d+:? ', 'CPU '), (r'^(sp|pc|lr|pstate) : .*', r'\1'), (r'^pstate: .*', 'pstate'), (r'^x\d+ ?: .*', 'registers'), (r'^Code: .*', 'Code'), (r'^ *(IPI\d|\d+): +\d.*', r'interrupts \1'),
     (r'^ +[0-9a-f]{8}-[0-9a-f]{8} : (Kernel (code|data)|reserved)', r'  \1'), (r'\(elapsed [\d.]+ seconds\)', '(elapsed)'), (r'Allocated \d+ (pages|kbytes).*', r'Allocated \1'), (r'killed \(polled \d+ ms\)', 'killed'), (r'\b(pgd|p4d|pud|pmd|pte|pgdp)=[0-9a-f]{16}', r'\1=A'), (r'^\[[0-9a-f]{16}\]', '[A]'),
     (r'virtual address [0-9a-f]{12,16}', 'virtual address A'))]
INTO = re.compile(r'(?<!^)(?=x\d+ ?: [0-9a-f]{16}|Hardware name: |CPU: \d+ UID: |(?<![a-z])[a-z]+\[\d+\]: unhandled )')      # where a line of the kernel's begins inside one of the program's: two processors print at once
def cut(l): return [l] if re.match(r'x\d+ ?: ', l) else INTO.split(l, maxsplit=1)
def lines(p, b):                      # a transcript as it is compared; None: it has no end
    t = open(p, errors='replace').read(); out, trace = [], 0
    if b.get('ends', 'init: ends') not in t: return None
    if b.get('stub'): t = re.sub(r'\x1b\[[0-9;=?]*[A-Za-z]', '', t).split('Booting Linux on physical')[0]
    t = re.sub(r'[^\n]*\n\*\* replaying previous printk message \*\*\n', '', t.replace('\r', ''))      # a line that the change of consoles cut, printed whole behind it
    for l in (y for x in t.split('\n') for y in cut(x)):
        for x, y in R: l = x.sub(y, l)
        if trace and (l[:1] == ' ' or not l): continue
        trace = l.startswith('Call trace')
        if l.startswith('chance: trace') or b.get('traces') and (l[:1] == ' ' or l.startswith('task:')): continue
        if b.get('sleepers') and l.startswith('[<0>]') or l.startswith(('smash: frame:', 'smash: detail:')): continue        # each kernel's own functions, and which registers they use
        if l.startswith('chance: '): l = 'chance: ' + l[8:].split(':')[0]        # the devices' program says there what workers had brought by then
        if l.startswith('/sys/bus/nd/devices:'): l = '/sys/bus/nd/devices, by chance'
        if b.get('moves'): l = re.sub(r'\b[0-9a-f]{12,16}\b|0x[0-9a-f]+', 'A', l)
        if 'beside' in b: l = re.sub(r'^( *[\w-]+) \d+ (\d+ .* Live)(?: \(E\))?, taint E?,', r'\1 N \2, taint,', re.sub(r'^(Freeing initrd memory:|init: taint) .*', r'\1', l))        # the C build's modules are signed, ours are not; each has its own size
        if b.get('traces') or b.get('shapes'): l = re.sub(r'  +', ' ', re.sub(r'^(Node \d+ \w+)( free)?:.*', r'\1\2', l))          # the whole report of the machine's state: its words, not its numbers
        if b.get('traces') or b.get('shapes'): l = re.sub(r'\([A-Z]+\)', '', re.sub(r'0x[0-9a-f]+|\d+', 'N', l))
        out.append(l)
    return out
ALARM = re.compile(r'cut here|WARNING:|BUG|Oops|panic - |rust:')
def alarms(L): return sum(1 for l in L if ALARM.search(l))
def differ(ours, cs):                 # the lines of ours that no boot of C's has as often, and which are only one printer's words within the other's line
    n = collections.Counter(ours); c = [collections.Counter(x) for x in cs]; f = sorted(l for l in set(n).union(*c) if l and all(n[l] != x[l] for x in c))
    def less(a, b): return [l for l in (a - b).elements() if l]
    for x in c:
        a, b = less(x, n), less(n, x)
        if f and sorted(''.join(a)) == sorted(''.join(b)) and (all(any(p in q for q in b) for p in a) or all(any(p in q for q in a) for p in b)): return []
    return ['%s %s' % ('+' if n[l] > max(x[l] for x in c) else '-', l) for l in f]
def judge(b, ours, cs):               # (what is wrong, the lines to be read)
    r, C = lines(ours, b), [lines(p, b) for p in cs]
    if None in C: return ["a boot of the C kernel's has no end"], []
    if r is None: return ['no end'], []
    bad = [] if alarms(r) in {alarms(x) for x in C} else ['%d alarms, C %s' % (alarms(r), '/'.join(str(alarms(x)) for x in C))]
    if b.get('sleepers'):             # each kernel's own names; what must hold: every wait has a name and a stack, and no helper of the translation is the place
        t = open(ours, errors='replace').read(); w = re.findall(r': wchan: (.*)', t.replace('\r', '')); n = open(cs[0], errors='replace').read().count(': wchan: ')
        if len(w) != n or any(not x or x in '0?' or '.c2r_' in x or x.startswith('_R') for x in w) or len(re.findall(r': stack:\r?\n\[<0>\]', t)) != n: bad.append('wchan: %s' % ' '.join(w))
        r, C = [l for l in r if ': wchan: ' not in l], [[l for l in x if ': wchan: ' not in l] for x in C]
    return bad, differ(r, C)

# --- the round
def inputs():                         # the store's archives, tables and the C kernel are the pinned ones; the three small programs are made here from init/arm64
    bad = []; cc = dict(os.environ)
    for d, n, what in table(REPO + '/pin/arm64-round.tsv'):
        p = STORE + n
        if not os.path.exists(p) and n.split('/')[1][:-5] in ('random', 'sleepers', 'names', 'faults', 'smash'):
            w = STORE + 'made'; subprocess.run([REPO + '/init/arm64/tiny-make.sh', n.split('/')[1][:-5], w], check=True); shutil.move(w + '/' + n.split('/')[1], p); shutil.rmtree(w)
        if not os.path.exists(p): bad.append('%s is not in %s: %s' % (n, STORE, what))
        elif digest(p) != d: bad.append('%s is not the pinned one: %s' % (n, what))
    v = subprocess.run([QEMU, '--version'], capture_output=True, text=True).stdout.split('\n')[0]
    if bad: sys.exit('arm64-round: ' + '\narm64-round: '.join(bad))
    return v
def c_boot(b, n, base):               # C's N-th boot of a machine, made once
    if 'beside' in b: b = {**b, 'initrd': b['beside']}; del b['beside']
    base = base + [r[0] for r in table(REPO + '/pin/arm64-round.tsv') if r[1] in b['initrd'] or r[1] in ('tables/flash.img', 'tables/tree.py')]
    k = hashlib.sha256(json.dumps([base, {x: y for x, y in b.items() if x not in ('moves', 'stub', 'ends', 'traces', 'shapes', 'sleepers')}, n], sort_keys=True).encode()).hexdigest()[:24]; p = STORE + 'c/' + k
    with LOCKS[k]:
        if not os.path.exists(p + '.txt'):
            run(STORE + 'c-kernel/Image', b, w := p + '.new-%d' % os.getpid()); os.replace(w + '.err', p + '.err'); os.replace(w + '.txt', p + '.txt')
    return p + '.txt'
def c_boots(b, which, base):
    with concurrent.futures.ThreadPoolExecutor() as e: return list(e.map(lambda n: c_boot(b, n, base), which))
LOCKS = collections.defaultdict(threading.Lock)
def one(image, b, out, base, old, least=2, most=6):  # OLD: what is known of a boot made before, which is then only judged again
    st = old['status'] if old else run(image, b, out); at = old['utc'] if old else time.strftime('%Y-%m-%dT%H:%M', time.gmtime()); cs = c_boots(b, range(least), base); bad, left = judge(b, out + '.txt', cs)
    if left or bad and bad != ['no end']: cs += c_boots(b, range(least, most), base); bad, left = judge(b, out + '.txt', cs)
    if 'own' not in b and st not in (0, -9) : bad.append('QEMU ended with %s' % st)
    L = open(out + '.txt', errors='replace').read(); return dict(status=st, lines=len(L.splitlines()), through=L.count(': through'), bad=bad, left=left, c=len(cs), utc=at)
def asked(path):                      # NAMES, and up to 24 names of code spread over the kernel's System.map: a kernel takes 32 words for process 1 at most
    M = [l.split() for l in open(path)]; n = collections.Counter(l[2] for l in M); T = [l[2] for l in M if l[1] in 'tT' and n[l[2]] == 1 and re.fullmatch(r'\w[\w.]{3,40}', l[2]) and not l[2].startswith('__kvm_nvhe_')]
    w = os.environ.get('NAMES', '').split()[:28]; return w + [x for x in T[len(T) // 25::max(1, len(T) // 25)] if x not in w][:min(24, 28 - len(w))]
def named(text, path, names):         # what /proc/kallsyms says of the names is what System.map says: address, kind, name (nokaslr)
    M = collections.defaultdict(set); [M[l.split()[2]].add(l.strip()) for l in open(path)]; t = text.replace('\r', ''); said = {l.split()[2]: l for l in re.findall(r'^name: (.*)', t, re.M)}
    return (['no end'] if 'init: ends' not in t else []) + ['%s: kallsyms %s, System.map %s' % (n, said.get(n), ' '.join(M[n]) or None) for n in names if said.get(n) not in M[n]]
def planted(text):                     # a kernel with a fault planted in fs/pipe's init_pipe_fs, which writes over an array's end while the kernel starts: the guard must stop it there
    t = text.replace('\r', ''); i = t.find('Kernel panic - not syncing: stack-protector: Kernel stack is corrupted in: init_pipe_fs')
    return [w for ok, w in ((i >= 0, 'not stopped by the guard in init_pipe_fs'), ('init: begins' not in t, 'a program ran'), (not ALARM.search(t[:max(i, 0)]), 'another alarm before it')) if not ok]
def rounds(image, out, names):
    P = parts(); v = inputs(); base = [digest(STORE + 'c-kernel/Image'), v, digest(uefi())]; mine = digest(image); res = {}
    if os.path.exists(out + '/round.json'): old = json.load(open(out + '/round.json')); res = old['parts'] if old['image'] == mine else {}
    os.makedirs(STORE + 'c', exist_ok=True); print('arm64-round: %s, Image %s; %s' % (os.path.basename(out), mine[:12], v), flush=True); rc = 0
    def keep(): json.dump(dict(image=mine, qemu=v, parts=res), open(out + '/round.json.new', 'w'), indent=1, sort_keys=True); os.replace(out + '/round.json.new', out + '/round.json')
    for n in names:
        if os.environ.get('LAST') and time.strftime('%H%M', time.gmtime()) >= os.environ['LAST']: print('%s: not begun, it is past %s UTC' % (n, os.environ['LAST'])); rc |= 1; continue
        d = out + '/' + n; os.makedirs(d, exist_ok=True)
        if n == 'record' and os.environ.get('AGAIN'): continue
        if n == 'record':
            r = {k: dict(status=run(image, b, d + '/' + k), utc=time.strftime('%Y-%m-%dT%H:%M', time.gmtime()), lines=open(d + '/' + k + '.txt', 'rb').read().count(b'\n')) for k, b in record().items()}; res[n] = r; keep()
            for k, x in r.items(): print('record: %s: status %s, %d lines' % (k, x['status'], x['lines'])); rc |= x['status'] != 0
            print('record: judged by bin/judge-arm64 once bin/arm64-round --enter has written its rows'); continue
        if n == 'planted':
            r = res[n] = {}
            for k, a in (('one', m(G3, 'cortex-a57', 1, *IC)), ('max', m(G3, 'max', 2))):
                st = run(image, boot(a, A, ['programs/small.cpio']), d + '/' + k); L = open(d + '/%s.txt' % k, errors='replace').read(); bad = planted(L); r[k] = dict(status=st, lines=len(L.splitlines()), through=0, bad=bad, left=[], c=0, utc=time.strftime('%Y-%m-%dT%H:%M', time.gmtime()))
                print('planted, %s: %s' % (k, '; '.join(bad) or 'stopped by the guard in init_pipe_fs, before any program')); rc |= bool(bad)
            keep(); continue
        if n == 'names':
            m_ = os.path.dirname(image) + '/System.map'; q = asked(m_); st = run(image, boot(m(G3, 'cortex-a53', 1), 'console=ttyAMA0 rdinit=/init panic=-1 nokaslr quiet -- ' + ' '.join(q), ['programs/names.cpio']), d + '/one'); L = open(d + '/one.txt', errors='replace').read()
            bad = named(L, m_, q) + (['QEMU ended with %s' % st] if st else []); res[n] = {'one': dict(status=st, lines=len(L.splitlines()), through=0, bad=bad, left=[], c=0, utc=time.strftime('%Y-%m-%dT%H:%M', time.gmtime()))}; keep()
            print('names: %d asked of /proc/kallsyms, %d not as in System.map' % (len(q), len(bad))); [print('  WRONG ' + x) for x in bad]; rc |= bool(bad); continue
        with concurrent.futures.ThreadPoolExecutor(len(P[n])) as e: F = {k: e.submit(one, image, b, d + '/' + k, base, (x if 'status' in (x := res.get(n, {}).get(k) or {}) else None) if os.environ.get('AGAIN') else None) for k, b in P[n].items()}
        r = res[n] = {k: f.result() for k, f in F.items()}; keep()
        print('%s: %d machines, %d as C\'s, %d with lines to read, %d wrong' % (n, len(r), sum(not x['bad'] and not x['left'] for x in r.values()), sum(bool(x['left']) and not x['bad'] for x in r.values()), sum(bool(x['bad']) for x in r.values())), flush=True)
        for k, x in r.items():
            if x['bad']: print('  WRONG %s: %s' % (k, '; '.join(x['bad'])))
            if x['left']: print('  to read, %s: %d lines that none of %d boots of the C kernel has as often' % (k, len(x['left']), x['c'])); [print('    ' + l[:200]) for l in x['left'][:12]]
            rc |= 1 if x['bad'] else 2 if x['left'] else 0
    return rc
def enter(folder, out, units, what):  # the rows of a kernel in ref/arm64: its ten boots, its sizes, its units (UNITS: a line each, the unit and its object), and a row a part of its round
    K = os.path.basename(out); r = json.load(open(out + '/round.json')); i = open(folder + '/Image', 'rb').read(); mine = hashlib.sha256(i).hexdigest()
    if r['image'] != mine: sys.exit('arm64-round: the round is not of this Image')
    ul = [l.split() for u in units for l in open(u)]; os.makedirs(HERE + K, exist_ok=True); b = ''
    for n in record():
        p, w = n.split('-', 1); shutil.copy(out + '/record/%s.txt' % n, HERE + K + '/'); d = open(HERE + K + '/%s.txt' % n, 'rb').read(); host = '-rtc' not in record()[n]['args']
        b += '\t'.join([K, p, w, 'pass', r['parts']['record'][n]['utc'], 'host' if host else '2026-12-23T12:00', str(len(d.splitlines())), hashlib.sha256(d).hexdigest()]) + '\n'
    t = open(HERE + K + '/second-gic2.txt', errors='replace').read(); co, rw, ro, ini, bss = re.search(r'\((\d+)K kernel code, (\d+)K rwdata, (\d+)K rodata, (\d+)K init, (\d+)K bss', t).groups(); s = re.search(r'pages/cpu s(\d+)', t)[1]
    k = '\t'.join([K, str(len(ul)), str(struct.unpack('<Q', i[16:24])[0] // 1024), ro, str(len(i)), mine, what, co, rw, ini, bss, s, 'own']) + '\n'
    u = ''.join('%s\t%s.c\t-\t-\t-\t-\t-\to:%s\n' % (K, u, digest(o)) for u, o in sorted(ul)); S = ''
    for n, x in r['parts'].items():
        if n == 'record': continue
        z = sorted({y['lines'] for y in x.values()}); left = sum(len(y['left']) for y in x.values()); bad = sum(bool(y['bad']) for y in x.values())
        S += '\t'.join([K, 'bin/arm64-round ' + n, '-', ' '.join(x), str(len(x)), '%d to %d' % (z[0], z[-1]) if len(z) > 1 else str(z[0]), str(left), max(y['utc'] for y in x.values()), '%d wrong' % bad if bad else '-']) + '\n'
    for f, x in (('kernels.tsv', k), ('boots.tsv', b), ('units.tsv', u), ('sessions.tsv', S)):
        a = [l for l in open(HERE + f).read().splitlines(True) if not l.startswith(K + '\t')]; open(HERE + f, 'w').write(''.join(a) + x)
    print('arm64-round: %s entered: %d units, 10 boots, %d parts; now bin/judge-arm64 --records and --controls' % (K, len(ul), len(r['parts']) - 1)); return 0
def controls():                       # over the committed transcripts alone: the good ones pass, and with one thing wrong each they do not
    d = REPO + '/.tmp/arm64-round-controls'; shutil.rmtree(d, ignore_errors=True); os.makedirs(d); n = [0, 0]
    def say(ok, what): n[0] += ok; n[1] += 1; print('  %s %s' % ('ok  ' if ok else 'FAIL', what))
    def put(text): open(d + '/x.txt', 'w').write(text); return d + '/x.txt'
    for x in ('second', 'third', 'fourth'):
        c, f = HERE + 'c/%s-gic2.txt' % x, HERE + 'm2/%s-gic2.txt' % x; L = open(f, errors='replace').read().splitlines(True); i = next(i for i, l in enumerate(L) if l.startswith('init: begins'))
        j = next(k for k in range(i + 9, len(L)) if re.match(r'[a-z].*: -?\d+\r?\n$', L[k])); h = next(k for k, l in enumerate(L) if 'Mount-cache hash table' in l); say(judge({}, f, [c]) == ([], []), "passes: m2, the %s program" % x)
        for what, y in (("a number of the program's", L[:j] + [re.sub(r'(\d+)(\r?\n)$', r'\g<1>1\2', L[j])] + L[j + 1:]), ("a line of the program's left out", L[:j] + L[j + 1:]), ("a line of the program's twice", L[:j] + L[j:j + 1] + L[j:]), ("a line of the kernel's left out", L[:h] + L[h + 1:]),
                        ("a word of the kernel's", L[:h] + [L[h].replace('hash', 'hush')] + L[h + 1:]), ('no end', [l for l in L if 'init: ends' not in l]), ("another program's transcript", open(HERE + 'm2/%s-gic2.txt' % ('third' if x == 'second' else 'second'), errors='replace').read().splitlines(True)),
                        ('an alarm more', L[:h] + ['------------[ cut here ]------------\n'] + L[h:])): bad, left = judge({}, put(''.join(y)), [c]); say(bool(bad or left) and (what[:8] != 'an alarm' or bool(bad)), 'refused: %s, the %s program' % (what, x))
    w = 'init: begins\na pipe: wchan: %s\na pipe: stack:\n%sinit: ends\n'; open(d + '/c.txt', 'w').write(w % ('anon_pipe_read', '[<0>] anon_pipe_read+0x1/0x2\n')); k = '[<0>] other+0x1/0x2\n'
    for ok, what, x in ((True, "passes: another place that is no helper's", ('vfs_read', k)), (False, 'refused: a helper as the place', ('vfs_read.c2r_ra', k)), (False, 'refused: a mangled name', ('_RNvCsabc_3c2r', k)), (False, 'refused: no place', ('0', k)), (False, 'refused: no stack', ('vfs_read', ''))):
        say((judge(dict(sleepers=True), put(w % x), [d + '/c.txt']) == ([], [])) == ok, 'sleepers: ' + what)
    c = [['x', 'one two', 'three']]; say(differ(['x', 'one twothree'], c) == [], "passes: two printers' lines run together"); say(differ(['x', 'one twothrea'], c) != [], 'refused: the same with a letter changed'); say(differ(['x', 'onethree', ' two'], c) != [], "to be read: a line cut in two by another's")
    say(differ(['p', 'q'], [['p'], ['p', 'q']]) == [], 'passes: a line that one of two boots of C has'); say(differ(['p', 'q', 'q'], [['p'], ['p', 'q']]) == ['+ q'], 'refused: the same line once more than any')
    k = put('init: ends\nname: ffff800080000010 t a.isra.0\nname: ffff800080000020 T b\n'); K = open(k).read(); open(d + '/map', 'w').write('ffff800080000010 t a.isra.0\nffff800080000020 T b\n'); q = ['a.isra.0', 'b']; say(not named(K, d + '/map', q), 'names: passes: two as in the map')
    for what, x in (('another kind', K.replace(' t ', ' T ')), ('another address', K.replace('020', '030')), ('a name not there', K.replace('name: ffff800080000020 T b', 'no name: b')), ('no end', K.replace('init: ends', ''))): say(bool(named(x, d + '/map', q)), 'names: refused: ' + what)
    k = 'x\nKernel panic - not syncing: stack-protector: Kernel stack is corrupted in: init_pipe_fs+0x1/0x2\n'; say(not planted(k), 'planted: passes: stopped by the guard')
    for what, x in (('another function', k.replace('init_pipe_fs', 'other')), ('another end', 'Kernel panic - not syncing: Attempted to kill init!\n'), ('a program ran', 'init: begins\n' + k), ('another alarm first', 'Internal error: Oops\n' + k)): say(bool(planted(x)), 'planted: refused: ' + what)
    g = 'smash: behind gcd, of x1 to x15 left:%s\nsmash: detail: behind gcd: x1 %s\nsmash: the kernel\'s own frames here: some signed, %s bare\nsmash: a guard stands behind the array; written over its end\nKernel panic - not syncing: stack-protector: Kernel stack is corrupted in: f+0x1/0x2\n'
    b = parts()['smash']['one']; open(d + '/c.txt', 'w').write(g % (' nothing', '0', 'none'))
    for ok, what, x in ((True, 'passes: other registers used, none left', g % (' nothing', 'kept', 'none')), (False, 'refused: a register left', g % (' x8', '0', 'none')), (False, 'refused: a return address bare', g % (' nothing', '0', 'some')), (False, 'refused: no guard', (g % (' nothing', '0', 'none')).replace('a guard stands', 'no guard')),
                        (False, 'refused: another end', (g % (' nothing', '0', 'none')).replace('Kernel panic - not syncing: stack-protector: Kernel stack is corrupted in', 'Internal error: SP/PC alignment exception'))): say((judge(b, put(x), [d + '/c.txt']) == ([], [])) == ok, 'smash: ' + what)
    shutil.rmtree(d); P = parts(); m = sum(len(x) for n, x in P.items() if n != 'short') + len(record()); have = {r[1] for r in table(REPO + '/pin/arm64-round.tsv')}; ask = {i for x in [*P.values(), record()] for b in x.values() for i in b['initrd']}
    say(ask <= have, 'every archive a machine starts with is pinned: %d of them, %d machines' % (len(ask), m)); print('arm64-round --controls: %d of %d as they must be' % tuple(n)); return n[0] != n[1]
def main(a):
    if a[0] == 'controls': return controls()
    folder = os.path.abspath(a[1]); out = os.environ.get('OUT') or os.environ['KERNEL_DEMO_WORK'] + '/arm64/' + os.path.basename(folder); os.makedirs(out, exist_ok=True)
    if a[0] == 'enter': return enter(folder, out, a[3:], a[2])
    P = ['record', *(n for n in parts() if n != 'short'), 'names']; names = a[2:] or P
    if {'own-machine', 'short'} & set(names) and not all(os.path.isfile(os.environ[v]) for v in ('A64M_EXE', 'A64M_IDREGS')): sys.exit('arm64-round: own-machine needs A64M_EXE and A64M_IDREGS')
    if wrong := [n for n in names if n not in P + ['short', 'planted']]: sys.exit('arm64-round: no such part: %s; there are: %s, and short and planted' % (' '.join(wrong), ' '.join(P)))
    return rounds(folder + '/Image', out, names)
if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
