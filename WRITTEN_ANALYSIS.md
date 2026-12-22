# Cache and Optimization Analysis

Name: Yehuda Cohen

## 1. Struct layout

> Explain why `Tile` contains padding. Identify each padding region and explain why it exists.

`Tile` contains more padding than necessary because the firlds are in a non-ideal order :)  
Having one `char` first and then a short array (`values`) requires one byte of padding at offset **1**.  
Then placing an `int` after 50 bytes (2 + 24*2) requires another 2 bytes of padding at offset **50** to place the int at a multiple of 4.  
Finally, at the very end, the struct requires another 3 bytes of padding at offset **57** to bring the size to 60; the alignment of the struct is 4 because of the int.

## 2. Policy report

Run:

```bash
make policy-report
```

Paste the twelve result rows below.

```text
replacement,write policy,store-miss policy,hits,misses,evictions,write backs,lower writes,total cost
FIFO,write-through,write-allocate,21348,540,532,0,8064,452088
FIFO,write-through,no-write-allocate,21240,648,532,0,8064,457488
FIFO,write-back,write-allocate,21348,540,532,540,540,75888
FIFO,write-back,no-write-allocate,21240,648,532,540,648,86688
LRU,write-through,write-allocate,21348,540,532,0,8064,452088
LRU,write-through,no-write-allocate,21240,648,532,0,8064,457488
LRU,write-back,write-allocate,21348,540,532,540,540,75888
LRU,write-back,no-write-allocate,21240,648,532,540,648,86688
Random,write-through,write-allocate,21284,604,596,0,8064,455288
Random,write-through,no-write-allocate,21132,756,588,0,8064,462888
Random,write-back,write-allocate,21284,604,596,593,593,81738
Random,write-back,no-write-allocate,21132,756,588,587,747,97038
```

## 3. Replacement policy

> Which replacement policy did you choose in `choose_cache_configuration`? Use your measured hits, misses, and evictions to explain why it was appropriate for this workload. If two policies tied, explain why the access pattern made their decisions equivalent.

The two policy combinations tied for best overall cost were `FIFO,write-back,write-allocate` and `LRU,write-back,write-allocate`. They both had 21348 hits, 540 misses, 532 evictions. They were also both tied for best in all the other individual columns, among some others. FIFO and LRU were tied because each `Tile` was only used one at a time, and then ignored completely once the next was retrieved, so the least recently used line was always also the first in. I arbitrarily chose LRU, because it seems to make more sense to me in general though it makes no difference here.

## 4. Write policy

> Did write-through or write-back perform better? Explain the result using dirty bits, repeated writes, write backs, and lower-level writes.

Write-back performed much better in all configurations. Though in practice write-through sometimes gains from its simplicity, these tests only compare the two based on the amount of writes, which meant that setting and checking the dirty bit was cheap, and it allowed writing the entire cache line at once with write-back instead of repeatedly writing through to memory for each value. This brings the total number of writes in memory to 540: 532 dirty cache evictions, and 8 lines flushed at the end.

## 5. Store-miss policy

> Did write-allocate or no-write-allocate perform better? Explain whether a line written on a miss was reused soon afterward.

Write-allocate gave marginal improvement. As far as I can tell the only place where a line written on a miss was reused soon afterward was when writing checksum and dirty brought in the next line, because `values` and `deltas` were read before `values` was written. This is probably why it gave a fairly modest improvement.

## 6. Program organization

> Compare the supplied naive simulated workload with your optimized simulated workload. Explain how your order of accesses changed temporal and spatial locality.

Temporal: In my program, all the work on a given `Tile` was done at once, instead of coming back to it and re-retrieving from memory.  
Spatial: Row-first order meant that two `Tile`s which overlapped the same cache line came one after the other, though at 60B per `Tile` this is not quite as dramatic as, say, a matrix of `int`s  
These both made a difference because the much larger working set of the naive implementation could not fit in 8 cache lines. This is why it cache-missed 2628 times, while my correctly-ordered loop, with a working set of 1-2 lines, had only 540 misses.

## 7. 2D traversal

> Explain how the real C grid is laid out in memory. Compare the address jump made by moving to the next column with the address jump made by moving to the next row while keeping the same column.

The real C grid is layed out row-major. This means that the address jump from `m[r][c]` to `m[r][c+1]` is the width of a single `Tile` (60B in our case), while the jump from `m[r][c]` to `m[r+1][c]` is the width of an entire row (60B * row length).

## 8. Loop unrolling

> What loop-control work is performed once per four values in your unrolled checksum but once per value in a normal scalar loop?

Incrementing the counter, and checking against the ceiling

## 9. SIMD

> How many `short` lanes are processed by your 128-bit SSE2 operation? Why do the final four lanes need separate scalar handling?

The 128-bit SSE2 operation processes 8 lanes - 8 shorts are 128 bits. Doing the same operation on the final four lanes would also perform that operation on the first four slots in delta, which is supposed to remain untouched.

## 10. Final benchmark

Paste your result from:

```bash
make benchmark
```

```text
Naive median:     0.029974 seconds
Optimized median: 0.003752 seconds
Improvement:      87.5%
PASS: performance target reached
```

> Explain which parts of the speedup come from better memory locality and which parts come from reducing instruction overhead or processing multiple values per instruction.

Compared to `process_grid_naive`, my `process_grid_optimized` offers several improvements:
- Better locality:
    - Each `Tile` is processed only once (temporal)
    - The loop takes advantage of row-major order to cache parts of consecutive `Tile`s together (spatial)
- Reduced overhead:
    - Using doing a SIMD additon on the first 8 values halved the instructions needed for the full 12-lane update
    - Using an unrolled loop for summing the values eliminates $\frac{3}{4}$ of the `l` increments and checks against `TILE_LANES`
I think the majority of the improvement was from locality, because the overhead optimizations were on a pretty trivial scale

## 11. Inlining tradeoff

> Would inlining a tiny helper always improve the program? Explain the possible benefit and the possible instruction-cache/code-size cost discussed in lecture.

Not always. If it's small and not called in so many places, it's worth inlining to save the time spent on jump and function prologue and epilogue stack-frame business. However, as the size of the function or the number of distinct call sites increase, inlining will increase the size of the binary by their product (minus one), which is not worth the speedup for large enough increase in binary size, because it will use a lot of storage, and less of the program will fir in the instruction cache, which means that remaining branches and jumps, or just progressing through in order, will be ore likely to cache-miss.
