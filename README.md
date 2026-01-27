# RISC Virtual Machine In Under 100 Lines of C
Author: Jack Lewis

*An exercise in instruction set design and
compact C programming.*

This program behaves as a virtual machine
for an early version of my custom RISC ISA.
The example program currently in "mem.txt",
handwritten by me in bytecode, is a fibonacci
sequence generator which prints the first 11
fibonacci numbers in hex to the terminal.

# Program Overview

- The program opens the hex-encoded "mem.txt"
  file and parses it as a RAM image for use by
  the virtual processor.
- RAM is stored in a 64KiB unsigned char array.
- Then, instructions are read starting from 0x0004
  until the program halts, requests I/O,
  or violates C memory access.
- The VM can print characters and request
  blocking input from the user with a
  memory-mapped I/O buffer and scan/print
  request bytes.
- It can halt execution by writing
  an error code to the byte at address 0.

# VM Architecture Overview

- 32 bit word
- big endian
- 32 bit fixed instruction length
- 24 instruction RISC ISA
    - can easily be extended up to 256 instruction types
- 16 general purpose registers
> ### What's New? 0.9 -> 1.0
> - added 15 new instructions (more arithmetic/logic and branching)
> - alu carry flag
> - removed 12 bit immediate field
> - RJLT is now JRLT and uses a 16 bit immediate instead 
>   of the now deprecated 12 bit immediate
> - all other instructions have maintained 
>   their original format but now have 
>   different opcodes
> - created a simple patcher to automatically convert bytecode
>   from 0.9 to 1.0
# Instruction Set (v1.0)

All fields are nybble aligned,
so the instructions translate very well
to hexadecimal.

## Instruction Formats
```
RRR TYPE

OP RR R- --
   ^^ ^
   || |_ src2 register
   ||___ src1 register
   |____ dest register
```
```
RRI16 TYPE

OP RR II II
   ^^ ^
   || |_ 16 bit immediate
   ||___ src1 register
   |____ dest register
```

## Full Instruction Reference
### Arithmetic Instructions

```
00 - ADD - add registers
00 RR R- --
   ^^ ^
   || |_ src2
   ||_ src1
   |_ dest
```
```
01 - ADDI - add immediate
01 RR II II
   ^^ ^
   || |_ imm16
   ||_ src1
   |_ dest
```
```
02 - SUB - subtract registers
02 RR R- --
   ^^ ^
   || |_ src2
   ||_ src1
   |_ dest
```
```
03 - SUBI - subtract immediate
03 RR II II
   ^^ ^
   || |_ imm16
   ||_ src1
   |_ dest
```
```
04 - ADC - add registers with carry
04 RR R- --
   ^^ ^
   || |_ src2
   ||_ src1
   |_ dest
```
```
05 - SBC - subtract registers with carry
05 RR R- --
   ^^ ^
   || |_ src2
   ||_ src1
   |_ dest
```
### Logic Instructions
```
06 - AND - register-register bitwise AND
06 RR R- --
   ^^ ^
   || |_ src2
   ||_ src1
   |_ dest
```
```
07 - OR - register-register bitwise OR
07 RR R- --
   ^^ ^
   || |_ src2
   ||_ src1
   |_ dest
```
```
08 - XOR - register-register bitwise XOR
08 RR R- --
   ^^ ^
   || |_ src2
   ||_ src1
   |_ dest
```
```
09 - NOR - register-register bitwise NOR
09 RR R- --
   ^^ ^
   || |_ src2
   ||_ src1
   |_ dest
```
```
0A - ANDI - register-immediate bitwise AND
0A RR II II
   ^^ ^
   || |_ imm16
   ||_ src1
   |_ dest
```
```
0B - ORI - register-immediate bitwise OR
0B RR II II
   ^^ ^
   || |_ imm16
   ||_ src1
   |_ dest
```
```
0C - XORI - register-immediate bitwise XOR
0C RR II II
   ^^ ^
   || |_ imm16
   ||_ src1
   |_ dest
```
```
0D - NORI - register-immediate bitwise NOR
0D RR II II
   ^^ ^
   || |_ imm16
   ||_ src1
   |_ dest
```
```
0E - SHL - register-register left shift
0E RR R- --
   ^^ ^
   || |_ src2 (register containing shift amount)
   ||_ src1
   |_ dest
```
```
0F - SHR - register-register logical right shift
0F RR R- --
   ^^ ^
   || |_ src2 (register containing shift amount)
   ||_ src1
   |_ dest
```
```
10 - SHLI - shift left by immediate
10 RR II II
   ^^ ^
   || |_ imm16 (shift amount)
   ||_ src
   |_ dest
```
```
11 - SHRI - shift right by immediate
11 RR II II
   ^^ ^
   || |_ imm16 (shift amount)
   ||_ src
   |_ dest
```
### Branching Instructions
```
12 - JMPI - absolute jump immediate
12 -R II II
    ^ ^
    | |_ imm16 offset
    |_ base register
```
```
13 - JREQ - jump relative if equal (immediate)
13 RR II II
   ^^ ^
   || |_ imm16 relative jump amount if a = b - treated as a signed 16 bit number
   ||_ register b
   |_ register a
```
```
14 - JRLT - jump relative if less than
14 RR II II
   ^^ ^
   || |_ imm16 relative jump amount if a < b - treated as a signed 16 bit number
   ||_ register b
   |_ register a
```
### Memory Instructions
```
15 - MOV - move register to register
15 RR -- --
   ^^
   ||_ src
   |_ dest
```
```
16 - STB - store byte
16 RR R- -- 
   ^^ ^
   || |_ offset register
   ||_ base register
   |_ register to store at mem addr base + offset
```
```
17 - LDB - load byte
17 RR R- --
   ^^ ^
   || |_ offset register
   ||_ base register
   |_ register to load from mem addr base + offset
```

