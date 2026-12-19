# CVM++ baseline bytecode ISA v1

This is the reference O0 instruction set for [CVM++ v1](language.md). Hexadecimal opcode numbers name bytes in a contiguous `std::vector<uint8_t>`. Token enumeration values play no role in encoding.

## Chunk and machine state

A chunk contains code, a zero-based pool of tagged constants, a zero-based table of owned global names, its local slot count, and an instruction-to-source table referring to one immutable source. These are logical in-memory sections. The host object layout and any future serialized file framing are separate from instruction encoding.

Each value has one active tag, Int or Bool, carrying an `int64_t` or a Boolean. The constant pool and variable stores use the same value semantics as the operand stack. A run starts at byte offset zero with an empty stack and uninitialized local slots. Locals are private to this execution. The compiler allocates slots for block bindings and initializes each with a store before use. Baseline globals are session bindings keyed by name. An instruction's name index selects the spelling in its chunk. The session owns persistent names and values independently of chunk lifetime.

In the table the stack top is on the right. An effect lists only the suffix consumed and produced. Earlier entries are preserved. Letters i,j denote integers, b a Boolean, and v,w values. Binary instructions pop their right operand first and compute left operator right. Each complete statement restores its incoming stack depth. Control-flow joins must agree on stack depth and have compatible operand types.

## Encoding

Each instruction starts with one opcode byte. Width includes that byte. A u8 index selects entries 0 through 255 inclusive. Constant, local and name indices have separate domains. A branch operand is a signed two's-complement 16-bit displacement, least significant byte first. Its range is −32768 through 32767. Compute the target from the byte **after the complete branch instruction**. Targets must be within the code and at opcode boundaries. Encoding-limit failures are compile errors. All unlisted opcode values are reserved.

| Hex | Opcode | Width | Operand | Pop → push | Action |
|---|---|---:|---|---|---|
| 01 | OP_CONST | 2 | u8 constant | ∅ → v | Copy constant |
| 02 | OP_POP | 1 | — | v → ∅ | Discard |
| 03 | OP_ADD | 1 | — | i j → int | Checked sum |
| 04 | OP_SUB | 1 | — | i j → int | Checked difference |
| 05 | OP_MUL | 1 | — | i j → int | Checked product |
| 06 | OP_DIV | 1 | — | i j → int | Truncated quotient |
| 07 | OP_NEG | 1 | — | i → int | Checked negation |
| 08 | OP_LESS | 1 | — | i j → bool | i < j |
| 09 | OP_EQUAL | 1 | — | v w → bool | Same-type equality |
| 0A | OP_LOAD_LOCAL | 2 | u8 slot | ∅ → v | Copy initialized local |
| 0B | OP_STORE_LOCAL | 2 | u8 slot | v → ∅ | Initialize or update slot |
| 0C | OP_LOAD_GLOBAL | 2 | u8 name | ∅ → v | Copy existing global |
| 0D | OP_DEFINE_GLOBAL | 2 | u8 name | v → ∅ | Create new global |
| 0E | OP_STORE_GLOBAL | 2 | u8 name | v → ∅ | Update existing global |
| 0F | OP_INPUT | 1 | — | ∅ → int | Read one integer line |
| 10 | OP_PRINT | 1 | — | v → ∅ | Format value and newline |
| 11 | OP_JUMP | 3 | i16 delta | ∅ → ∅ | Always branch |
| 12 | OP_JUMP_IF_FALSE | 3 | i16 delta | b → ∅ | False branches, true falls through; both consume b |
| 13 | OP_HALT | 1 | — | ∅ → ∅ | Require empty stack; finish with absent result |
| 14 | OP_RETURN | 1 | — | v → ∅ | Require exactly one value; deliver it to caller |
| 15 | OP_MOD | 1 | — | i j → int | Checked remainder |
| 16 | OP_NOT | 1 | — | b → bool | Boolean negation |
| 17 | OP_NOT_EQUAL | 1 | — | v w → bool | Same-type inequality |
| 18 | OP_LESS_EQUAL | 1 | — | i j → bool | i ≤ j |
| 19 | OP_GREATER | 1 | — | i j → bool | i > j |
| 1A | OP_GREATER_EQUAL | 1 | — | i j → bool | i ≥ j |

The two termination instructions stop the current top-level run. Neither prints. Falling off the end is invalid. Reachable paths must terminate explicitly or continue executing valid instructions, including deliberate loops. A false branch can skip a body and a negative delta can return to the first instruction computing a condition. For example, at byte 4, `12 03 00` goes to 10 on false or 7 on true. At byte 10, `11 F3 FF` goes to 0 (13 − 13).

## Optimized and wide instruction encodings

Bytes 1B through 1E push integer zero, integer one, true and false respectively (one byte each). 1F pushes the following signed 8-bit immediate (two bytes total). 20 and 21 replace the top integer by its checked increment or decrement; each occupies one byte and maps to the original arithmetic operator. Prefix F0 followed by an indexed baseline opcode and a little-endian unsigned 16-bit index occupies four bytes. The prefix applies to constant, local and global table references.

## Source map, validation and traps

One entry per instruction in ascending order is the logical tuple `(opcode_byte_offset, source_begin, source_end)` of nonnegative byte offsets. Its source interval is half-open and bounded by source size. Operand bytes have no entries. Each operator instruction maps to its operator token, I/O to its keyword, and variable access to its identifier. Map synthetic control instructions to the controlling keyword or condition, a synthetic halt to the empty EOF span, and a return to its final expression. Map a discarded expression's pop to that expression. Preserve the original source through diagnostic rendering.

Retain the opcode offset before fetching operands. On a language fault, use that offset's entry and the language error message to produce a Diagnostic. Check arithmetic preconditions before performing host signed operations, including both zero-divisor and minimum/−1 checks for division and remainder. Apply input spelling and range checks at OP_INPUT. A fault aborts the run without a result or subsequent instructions. Discard temporary operands and locals. Preserve previously completed I/O and global updates. A failing instruction commits no value or store. A consumed malformed input line remains consumed.

Reject invalid chunks or stop safely on unknown opcodes, truncated operands, invalid targets or indices, underflow, wrong tags, uninitialized local reads, invalid global accesses, invalid terminal stack shapes, or missing source entries. Malformed bytecode is an engine error, separate from a well-typed program's runtime trap.

## Functions and portable images

Opcode 22 hex is CALL with a signed 16-bit relative displacement (3 bytes). Its target must be an ENTER instruction. ENTER (23 hex) carries the unsigned argument count in one byte, with the wide encoding available. At a call, evaluate the arguments left-to-right, save the caller's return PC, operand storage and local slots, then start the callee with the arguments in order. Local stores at entry bind arguments in reverse pop order. LEAVE (24 hex, one byte) requires exactly one integer, restores the caller, and delivers that result. Top-level HALT and RETURN are invalid inside a function. Ordinary branches stay in their region.

A version-1 CVMC image stores the following fields in order. All lengths, counts and offsets are unsigned 32-bit little-endian. A blob is its length followed by exactly that many bytes.

1. Four ASCII magic bytes CVMC and unsigned 16-bit version 1.
2. Original source blob, local count, constant count, then constants. Integer tag 0 precedes eight little-endian two's-complement bytes. Boolean tag 1 precedes one byte equal to 0 or 1.
3. Name count, UTF-8/ASCII name blobs, and the instruction-stream blob.
4. Source-map count and triples of opcode offset, inclusive source start, exclusive source end.
5. Little-endian 32-bit FNV-1a checksum of the preceding bytes for accidental corruption detection.

Loading checks framing, checksum, complete consumption, section bounds, source spans, instruction encodings, indices, function entries, control-flow joins and operand types before execution. The current loader limits payloads to 64 MiB. An untagged operand stack requires a successful whole-chunk type proof identifying the type of each live operand at every reachable instruction. Ambiguous types select tagged execution. Cached tops are spilled or saved with their frame when needed.

`cvm --compile path.cvm` writes `path.cvmc`. Passing the image to `cvm` executes the verified code. `--register-vm` lowers verified stack positions into instructions with explicit input/output registers and register-instruction branch targets. `--dataflow` computes local liveness to a fixed point across basic blocks and replaces dead stores with pops, preserving RHS evaluation and faults. `--raw-slots` and `--cache-top` select experimental representations. Both default off.

## Hand-decoded acceptance case

For `if (input < 3) { print 7; }`, use Int constants [3, 7].

```text
offset   bytes       instruction
 0       0F          OP_INPUT
 1       01 00       OP_CONST 0
 3       08          OP_LESS
 4       12 03 00    OP_JUMP_IF_FALSE +3
 7       01 01       OP_CONST 1
 9       10          OP_PRINT
10       13          OP_HALT
```

Input 2 takes the fall-through path and prints `7\n`. Input 3 jumps to byte 10 and prints nothing. Both executions reach OP_HALT with an empty stack and an absent result. For a trailing literal alone, `01 00 14` returns constant 0's value for the CLI to display.

At CALL and LEAVE, integer argument and result contracts also apply to dynamically supplied global values.
