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
- 32 bit fixed instruction length 
- 9 instruction RISC ISA
  - can easily be extended up to 256 instruction types
- 16 general purpose registers

# Instruction Set (v0.9)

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
```
RRI12 TYPE

OP RR RI II
   || ||_ 12 bit immediate
   || |__ src2 register
   ||____ src1 register
   |_____ dest register
```

## Full Instruction Reference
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
**Note:** To be complete, the ISA definitely needs subtract and 
a few bitwise logical operators, 
but I made this in one day and just 
focused on what was needed for the fibonacci program.
```
02 - SHLI - shift left by immediate
02 RR II II
   ^^ ^
   || |_ imm16 (shift amount)
   ||_ src
   |_ dest
```
```
03 - SHRI - shift right by immediate
03 RR II II
   ^^ ^
   || |_ imm16 (shift amount)
   ||_ src
   |_ dest
```
```
04 - JMPI - absolute jump immediate
04 -R II II
    ^ ^
    | |_ imm16 offset
    |_ base register
```
```
05 - RJLT - relative immediate value jump if register less than register
05 -R RI II
    ^ ^^
    | ||_ imm12 bit relative jump amount if a < b
    | |_ register b
    |_ register a
```
**Note:** More jump/branch instructions will be available in the future.
```
06 - MOV - move register to register
06 RR -- --
   ^^
   ||_ src
   |_ dest
```
```
07 - STB - store byte
07 RR R- -- 
   ^^ ^
   || |_ offset register
   ||_ base register
   |_ register to store at mem addr base + offset
```
```
08 - LDB - load byte
08 RR R- --
   ^^ ^
   || |_ offset register
   ||_ base register
   |_ register to load from mem addr base + offset
```

