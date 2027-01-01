// The runtime of the translated units (K3, KDS §6.1): the panic handler every unit's object links with. A Rust panic is what C's undefined behaviour became (an index past
// an array, a null function pointer called, a division by zero): the place by printk, then what the kernel's BUG() does, as the kernel's own Rust has it (rust/kernel/lib.rs).
// So the kernel reports it, the task dies and the machine goes on, but in an interrupt or with panic_on_oops, as after C's own fault there.
// bin/lib/k3.py's rt gives the kernel's configuration: generic_bug (CONFIG_GENERIC_BUG) and bug_verbose (CONFIG_DEBUG_BUGVERBOSE). `harness` is no kernel's: the
// harnesses' processes stop at panic() by its place.
#![no_std]
#![no_builtins]
#![allow(unexpected_cfgs)]
unsafe extern "C" {
    #[cfg(harness)]
    fn panic(fmt: *const u8, ...) -> !;
    #[cfg(not(harness))]
    fn _printk(fmt: *const u8, ...) -> i32;
}
#[panic_handler]
fn k3_panic(info: &core::panic::PanicInfo) -> ! {
    let (file, line) = match info.location() {
        Some(l) => (l.file(), l.line()),
        None => ("?", 0),
    };
    #[cfg(harness)]
    unsafe { panic(b"c2r: a Rust panic at %.*s:%u\0".as_ptr(), file.len() as i32, file.as_ptr(), line) }
    #[cfg(not(harness))]
    unsafe {
        _printk(b"\x010c2r: a Rust panic at %.*s:%u\n\0".as_ptr(), file.len() as i32, file.as_ptr(), line);     // KERN_EMERG
        bug()
    }
}

#[cfg(all(not(harness), bug_verbose))]
static FILE: [u8; 11] = *b"rust/rt.rs\0";

// The kernel's stop: a trapping instruction and, where the kernel has a table of them (`__bug_table`), a row about it: numbers of 32 bits, each the way from its own place to
// the instruction, to a format (x86-64 alone; the empty text) and, where names are kept, to the file's name; then the line and the flags (none), 16 bits each
#[cfg(all(not(harness), target_arch = "x86_64"))]
#[inline(always)]
unsafe fn bug() -> ! {
    #[cfg(all(generic_bug, bug_verbose))]       // (the empty text is the NUL at FILE's end)
    unsafe {
        core::arch::asm!("6: ud2\n.pushsection __bug_table, \"aw\", @progbits\n.long 6b - .\n.long {name} + 10 - .\n.long {name} - .\n.short {at}, 0\n.popsection", at = const line!(), name = sym FILE, options(noreturn))
    }
    #[cfg(all(generic_bug, not(bug_verbose)))]  // (no file, no line; two bytes of filling behind the flags)
    unsafe {
        core::arch::asm!("6: ud2\n.pushsection .rodata.str1.1, \"aMS\", @progbits, 1\n7: .asciz \"\"\n.popsection", ".pushsection __bug_table, \"aw\", @progbits\n.long 6b - .\n.long 7b - .\n.short 0, 0\n.popsection", options(noreturn))
    }
    #[cfg(not(generic_bug))]
    unsafe { core::arch::asm!("ud2", options(noreturn)) }
}

#[cfg(all(not(harness), target_arch = "aarch64"))]
#[inline(always)]
unsafe fn bug() -> ! {
    #[cfg(all(generic_bug, bug_verbose))]
    unsafe {
        core::arch::asm!("6: brk #0x800\n.pushsection __bug_table, \"aw\", @progbits\n.balign 4",
            ".long 6b - .\n.long {name} - .\n.short {at}, 0\n.popsection",
            at = const line!(), name = sym FILE, options(noreturn))
    }
    #[cfg(all(generic_bug, not(bug_verbose)))]
    unsafe { core::arch::asm!("6: brk #0x800\n.pushsection __bug_table, \"aw\", @progbits\n.balign 4\n.long 6b - .\n.short 0, 0\n.popsection", options(noreturn)) }
    #[cfg(not(generic_bug))]
    unsafe { core::arch::asm!("brk #0x800", options(noreturn)) }
}
