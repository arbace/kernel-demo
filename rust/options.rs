// What the options of bin/rust-sysroot give the units, read back from this probe's object by `bin/rust-sysroot --check`: a function of
// each kind the units are made of. No unit of the kernel; our own.
#![no_std]
#![feature(optimize_attribute)]
#![allow(static_mut_refs)]
unsafe extern "C" { fn sink(p: *mut u8); static mut OPS: Option<extern "C" fn(*mut u8)>; }

// null_*: C asks after an access whether the pointer is null (-fno-delete-null-pointer-checks): the question stays, wherever the access is
// (each answers another number, or equal functions would be merged where that option is the one taken out)
#[unsafe(no_mangle)] pub unsafe extern "C" fn null_plain(p: *mut i32) -> i32 { let v = unsafe { *p }; if p as usize == 0 { return -1; } v }
#[unsafe(no_mangle)] pub unsafe extern "C" fn null_core_read(p: *mut i32) -> i32 { let v = unsafe { p.read() }; if p as usize == 0 { return -2; } v }
#[unsafe(no_mangle)] pub unsafe extern "C" fn null_core_copy(p: *mut i32, q: *mut i32) -> i32 {
    unsafe { core::ptr::copy(q, p, 1) }; if p as usize == 0 { return -1; } 0
}
#[unsafe(no_mangle)] pub unsafe extern "C" fn null_core_volatile(p: *mut i32) -> i32 { let v = unsafe { core::ptr::read_volatile(p) }; if p as usize == 0 { return -1; } v }
#[unsafe(no_mangle)] pub unsafe extern "C" fn null_core_atomic(p: *mut i32) -> i32 {
    let v = unsafe { core::sync::atomic::AtomicI32::from_ptr(p).fetch_add(1, core::sync::atomic::Ordering::SeqCst) };
    if p as usize == 0 { return -1; } v
}
#[unsafe(no_mangle)] pub unsafe extern "C" fn null_closure(p: *mut i32) -> i32 { let f = |q: *mut i32| { let v = unsafe { *q }; if q as usize == 0 { return -3; } v }; f(p) }
#[inline(never)] fn null_wrapper(p: *mut i32) -> i32 { let v = unsafe { *p }; if p as usize == 0 { return -4; } v }
#[unsafe(no_mangle)] pub unsafe extern "C" fn null_wrapped(p: *mut i32) -> i32 { null_wrapper(p).wrapping_mul(3) }

// same_*: two functions of one body are two functions, and a pointer names one of them
#[unsafe(no_mangle)] pub extern "C" fn same_a(_: *mut u8) {}
#[unsafe(no_mangle)] pub extern "C" fn same_b(_: *mut u8) {}
extern "C" fn own_a(_: *mut u8) {}
extern "C" fn own_b(_: *mut u8) {}
#[unsafe(no_mangle)] pub unsafe extern "C" fn same_own(x: i32) { unsafe { OPS = if x != 0 { Some(own_a) } else { Some(own_b) } } }

// stack_*: the kernel's C keeps the stack aligned to 8 (-mpreferred-stack-boundary=3): an object of 16 aligns the frame itself
#[repr(C, align(16))] pub struct Sixteen { x: [u64; 2] }
#[unsafe(no_mangle)] pub unsafe extern "C" fn stack_sixteen() { let mut s = Sixteen { x: [1, 2] }; unsafe { sink(&raw mut s as *mut u8) } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn stack_u128() { let mut s: u128 = 1; unsafe { sink(&raw mut s as *mut u8) } }

// call_*: a call through a pointer (retpolines, where the configuration has them)
#[unsafe(no_mangle)] pub unsafe extern "C" fn call_pointer(f: extern "C" fn(i32) -> i32, x: i32) -> i32 { f(x).wrapping_add(1) }

// small_*: optimized for size a function takes no alignment of its own (at -O2 every one has 16 already): only the configuration's option gives it one
#[unsafe(no_mangle)] #[optimize(size)] pub extern "C" fn small_a(x: i32) -> i32 { x.wrapping_add(5) }
#[unsafe(no_mangle)] #[optimize(size)] pub extern "C" fn small_b(x: i32) -> i32 { x.wrapping_mul(7) }
#[unsafe(no_mangle)] #[optimize(size)] pub extern "C" fn small_c(x: i32) -> i32 { x.wrapping_sub(9) ^ 3 }

// Two entries of a table that is walked by its entries' size, each a static in the table's section (.init.setup's and __param's form).
#[repr(C)]
pub struct Row(*const u8, u64, i32);
unsafe impl Sync for Row {}
#[unsafe(link_section = "options_rows")]
#[used]
static ROW_A: Row = Row(core::ptr::null(), 1, 2);
#[unsafe(link_section = "options_rows")]
#[used]
static ROW_B: Row = Row(core::ptr::null(), 3, 4);
