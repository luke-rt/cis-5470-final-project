# Benchmarks

Each file has small functions in **buggy / safe pairs**. The safe version differs only by a bounds check, a smaller constant, or a tighter loop bound.

A line marked `// EXPECT: INT_OVERFLOW` or `// EXPECT: OOB` is a real bug: some input triggers it. Every other line is safe. "Some input" means any `getchar()` result or any value of an externally callable function argument. Static helpers use the arguments at their reachable call sites. A helper's annotated bug is counted once even if multiple callers trigger it.

| file | what it tests |
|---|---|
| `intoverflow/01_constants.c` | `INT_MAX + 1` and `46341 * 46341`, vs. just-in-range constants |
| `intoverflow/02_input.c` | `getchar()` (range `[-1, 255]`) times a constant too big vs. small enough |
| `intoverflow/03_args.c` | adding unchecked arguments vs. arguments checked to `[-1000, 1000]` |
| `intoverflow/04_loops.c` | bounded loop counter (safe) vs. counter times a large constant, and an unbounded input sum |
| `oob/01_const_index.c` | `a[9]` (safe), `a[10]` and `a[-1]` on `int a[10]` |
| `oob/02_loops.c` | `for (i = 0; i < 10; ...)` vs. the off-by-one `i <= 10` |
| `oob/03_input_index.c` | `table[getchar()]` (can be -1) vs. checking `c < 0` first |
| `oob/04_arg_index.c` | argument index with no check, a full check, and a check of the upper bound only |
| `intoverflow/05_loops_pointers_division.c` | values after loops, a bounded sum, writing through a pointer, and signed division overflow |
| `oob/05_loops_pointers_heap.c` | an index after a loop, an array accessed through a pointer, and a heap array |
| `intoverflow/06_pointers.c` | two small buggy/safe pairs: reading through a pointer and writing through a pointer that may alias either of two locals |
| `intoverflow/07_interprocedural.c` | argument and return ranges, nested calls, multiple returns, and scalar loads/stores through pointer arguments |
| `oob/06_pointers.c` | one buggy/safe pair: copying a pointer into the middle of a local array, then indexing it |
| `oob/07_const_heap.c` | constant-size `malloc`/`calloc` arrays: reads, writes, negative indices, and offset pointers |
| `oob/08_pointer_loops.c` | `for (p = a; p < end; p++)` loops on stack/heap arrays, unsigned indices, byte and stride-2 walks |
| `oob/09_multi_target.c` | pointer that may point to arrays of different sizes (`?:`, if/else, `**pp`) |
| `oob/10_structs.c` | array fields in structs, 2D arrays, arrays of structs, pointer into a struct |
| `oob/11_interprocedural.c` | returned indices, callee accesses through offset arguments, returned pointers, double-pointer writes, and returned heap allocations |

All benchmarks use the same ground-truth annotations, including cases the analyzer does not yet handle correctly. The generated results report current mismatches; those are work to address as the analysis develops.

The new pointer benchmarks are intentionally small examples, not comprehensive coverage.
