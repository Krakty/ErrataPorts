// SPDX-License-Identifier: MIT
// Checks what rustc_data_structures::stack::ensure_sufficient_stack relies
// on: stacker::remaining_stack() is known on a thread with a big stack, and
// maybe_grow(RED_ZONE, STACK_PER_RECURSION, f) runs f on that stack instead
// of switching to a 1 MiB segment.
const RED_ZONE: usize = 100 * 1024; // rustc_data_structures::stack
const STACK_PER_RECURSION: usize = 1024 * 1024;
const THREAD_STACK: usize = 8 * 1024 * 1024; // rustc's default

fn check(label: &str) -> bool {
    let before = stacker::remaining_stack();
    let inside = stacker::maybe_grow(RED_ZONE, STACK_PER_RECURSION, stacker::remaining_stack);
    let ok = before.is_some() && inside.map_or(false, |r| r > 2 * STACK_PER_RECURSION);
    println!("{label}: remaining_stack={before:?} inside maybe_grow={inside:?} -> {}",
        if ok { "ok" } else { "FAIL (moved to a 1 MiB segment)" });
    ok
}

fn main() {
    let worker = std::thread::Builder::new()
        .stack_size(THREAD_STACK)
        .spawn(|| check("8 MiB thread"))
        .unwrap()
        .join()
        .unwrap();
    let main = check("main thread");
    std::process::exit(if worker && main { 0 } else { 1 });
}
