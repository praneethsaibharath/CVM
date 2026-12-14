# CVM++ measurements

## Final Release experiments

Windows, Intel Core Ultra 5 125H, GCC 15.2, CMake Release, strict warnings and no sanitizers. Run `stage_bench 2 slots` three times. Each cell is the median of 15 executions in microseconds. All modes run the same O2 branch-heavy 10,000-iteration workload and check its result (25,000,000). Timing includes entry verification, VM setup and execution. Payload sizes describe one operand slot and exclude the source map, verification tables, call frames and optional cache.

| Operand representation | Top-of-stack cache | Bytes per slot | Trial 1 | Trial 2 | Trial 3 |
|---|---|---:|---:|---:|---:|
| Tagged | off | 16 | 11581.5 | 12634.9 | 12233.9 |
| Tagged | on | 16 | 10378.3 | 12864.3 | 12465.9 |
| Untagged | off | 8 | 14268.3 | 13989.4 | 13451.8 |
| Untagged | on | 8 | 12127.7 | 12169.7 | 13608.2 |

Caching improved tagged execution in one of the three trials. The checked, tagged stack remains the default and caching requires `--cache-top`. The narrower slots halved operand payload size on this build, with verification and type lookup contributing to the measured runtime.

The final parser includes function calls and argument lists. Repeating `stage_bench 0 allocations` on the same 10,000-expression source measured 10,000 heap allocations (1,600,000 requested bytes, 9163.3 µs) and 17 arena upstream blocks (2,016,704 requested bytes, 7009.0 µs). These are expression-storage counts; they exclude statement vectors and lexer input. The preceding Phase 11 gate used the earlier AST layout and is recorded below.

## Phase 11 allocation audit

The `stage_bench 0 allocations` run parses the same 10,000 pre-tokenized statements with each allocator. Counts measure expression-node storage, including the monotonic resource's upstream blocks. Timings include tree destruction and exclude tokenization. Each time is the median of 15 parses.

```text
heap nodes 10000 allocations 10000 bytes 1280000
parser 8220.9 us
arena nodes 10000 allocations 16 bytes 1344064
parser 6165 us
```

## Optional-path experiment

Median parser time on the generated source and VM time on the countdown, 15 runs. Arena changes expression allocation; fast stack verifies, sizes storage from the maximum depth and indexes it with a local stack pointer.

```text
baseline
parser 8825.7 us
count result 0 instructions 80008 bytes 22
vm 3281.7 us
arena
parser 6159.6 us
count result 0 instructions 80008 bytes 22
vm 3256.5 us
fast
parser 8084.8 us
count result 0 instructions 80008 bytes 22
vm 3357.9 us
bytes 21 instructions 12 constants 5 locals 0 max_stack 2
true
instructions 10
Const 4
Print 1
Jump 1
JumpIfFalse 1
Halt 1
Mod 1
NotEqual 1
Const Const 1
Const Print 1
Const Mod 1
Const NotEqual 1
Print Jump 1
Jump Halt 1
JumpIfFalse Const 1
Mod Const 1
NotEqual JumpIfFalse 1
```

## Runtime variants

The countdown profile contained 10,000 One/Sub pairs; nested loops contained 2,550 One/Add pairs. These motivated decrement and increment fusions. Countdown medians below vary one setting from the fused switch/name baseline.

```text
unfused
count result 0 instructions 90008 bytes 23
vm 3102.9 us
fused
count result 0 instructions 80008 bytes 22
vm 2987.3 us
indexed
count result 0 instructions 80008 bytes 22
vm 2990.4 us
threaded
count result 0 instructions 80008 bytes 22
vm 2936.7 us
3
2
1
```

## Optimization-level experiment

Release medians in microseconds, 15 samples per row. The three numbers after each workload suite are the separate CLI countdown smoke test.

```text
O0
lexer 1672.1 us
parser 6377.6 us
compiler 9566.4 us
count result 0 instructions 90008 bytes 25
vm 3031.3 us
end-to-end 3217.6 us
nested result 1500625 instructions 38260 bytes 61
vm 1349.5 us
end-to-end 1424.4 us
prime result 35 instructions 20757 bytes 85
vm 820.2 us
end-to-end 1188.8 us
collatz result 118 instructions 2413 bytes 60
vm 133.7 us
end-to-end 179.1 us
gcd result 21 instructions 49 bytes 37
vm 4.3 us
end-to-end 38.4 us
digits result 45 instructions 145 bytes 39
vm 7 us
end-to-end 38.8 us
constants result 75 instructions 16 bytes 24
vm 2.5 us
end-to-end 25.1 us
3
2
1
O1
lexer 1705.7 us
parser 7489.2 us
compiler 8066.4 us
count result 0 instructions 90008 bytes 23
vm 4024.2 us
end-to-end 4714.9 us
nested result 1500625 instructions 38260 bytes 56
vm 1642.1 us
end-to-end 1467.4 us
prime result 35 instructions 20757 bytes 78
vm 731.8 us
end-to-end 795.7 us
collatz result 118 instructions 2413 bytes 55
vm 88.1 us
end-to-end 130.7 us
gcd result 21 instructions 49 bytes 36
vm 4.2 us
end-to-end 37.8 us
digits result 45 instructions 145 bytes 37
vm 7 us
end-to-end 37.7 us
constants result 75 instructions 2 bytes 3
vm 1.4 us
end-to-end 11.9 us
3
2
1
O2
lexer 1579.7 us
parser 9355.5 us
compiler 9238.2 us
count result 0 instructions 90008 bytes 23
vm 3940.5 us
end-to-end 3791.6 us
nested result 1500625 instructions 38260 bytes 56
vm 1024.6 us
end-to-end 1491.3 us
prime result 35 instructions 20757 bytes 78
vm 542.2 us
end-to-end 797.8 us
collatz result 118 instructions 2413 bytes 55
vm 88.3 us
end-to-end 136 us
gcd result 21 instructions 49 bytes 36
vm 4.2 us
end-to-end 40.6 us
digits result 45 instructions 145 bytes 37
vm 7 us
end-to-end 40.4 us
constants result 75 instructions 2 bytes 3
vm 1.4 us
end-to-end 11.9 us
3
2
1
```

Intel Core Ultra 5 125H, Windows, GCC 15.2, Ninja Release (-O3). Median of 15 in-process repetitions in microseconds. Times include stream setup in VM-only measurements. Profile counts are collected in a separate execution. The first three rows use 10,000 generated statements. The Python timings exclude interpreter startup. Reproduce with CVM_BUILD_BENCHMARKS=ON, the stage_bench executable, and python bench/python_baseline.py.

## Reference measurements

```text
lexer 1169.7 us
parser 4006.8 us
compiler 3801.5 us
count result 0 instructions 90008 bytes 25
vm 1234.7 us
end-to-end 1211.8 us
nested result 1500625 instructions 38260 bytes 61
vm 796.2 us
end-to-end 556.7 us
prime result 35 instructions 20757 bytes 85
vm 281 us
end-to-end 308.1 us
collatz result 118 instructions 2413 bytes 60
vm 34.5 us
end-to-end 50.5 us
gcd result 21 instructions 49 bytes 37
vm 1.6 us
end-to-end 13 us
digits result 45 instructions 145 bytes 39
vm 2.7 us
end-to-end 14 us
constants result 75 instructions 16 bytes 24
vm 0.9 us
end-to-end 8.4 us
3.12.11
count 0 614.4 us
nested 1500625 276.6 us
prime 35 65.4 us
collatz 118 12.7 us
gcd 21 0.5 us
digits 45 1.2 us
constants 75 0.3 us
```
