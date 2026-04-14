================================================================================


# WHAT IS THIS?


================================================================================


this is a handwritten virtual machine, assembler, and disassembler for
an imaginary CPU instruction set architecture which is outlined in this
README.md file.


for now, the instruction set architecture is called KXRISC.


the assembler converts assembly code written for the KXRISC processor
into a binary file that the virtual machine can read and execute. 
Currently, the only way for the emulated CPU to interface with the host machine and
the user is through a simple interface that allows reading and writing characters
from and to the terminal in which the virtual machine is opened.


================================================================================


# ARCHITECTURE OVERVIEW


================================================================================


 - current version 1.1
 - 32 bit architecture
 - little-endian
 - instructions are 32 bits long
 - instructions are read from 4-byte word aligned addresses
 - 15 general purpose registers r1-rf
 - special register r0 always reads as 0


================================================================================


# INSTRUCTION BIT LAYOUT


================================================================================
```
0   4   8   12  16  20  24  28  32
+===+===+===+===+===+===+===+=== 
[  OP  ][Rd][Ra][Rb][Unused    ]

0   4   8   12  16  20  24  28  32
+===+===+===+===+===+===+===+=== 
[  OP  ][RD][RA][IMM16         ] 
```
================================================================================


# FULL INSTRUCTION LISTING


================================================================================
```
0x00 : add  : Rd := Ra + Rb       0x0E : SHL  : Rd := Ra << Rb
0x01 : addi : Rd := Ra + Imm16    0x0F : SHR  : Rd := Ra >> Rb
0x02 : adc  : Rd := Ra + Rb + Cf  0x10 : SHLI : Rd := Ra << Imm16
0x03 : sub  : Rd := Ra - Rb       0x11 : SHRI : Rd := Ra >> Imm16
0x04 : subi : Rd := Ra - Imm16
0x05 : sbc  : Rd := Ra - Rb + Cf  0x12 : JMP : PC := Ra + Imm16
                                  0x13 : BEQ : If Rd =  Ra then PC := PC + Imm16
0x06 : AND  : Rd := Ra & Rb	      0x14 : BNE : If Rd != Ra then PC := PC + Imm16 
0x07 : OR   : Rd := Ra | Rb	      0x15 : BLT : If Rd <  Ra then PC := PC + Imm16
0x08 : XOR  : Rd := Ra ^ Rb	      0x16 : BGE : If Rd >= Ra then PC := PC + Imm16
0x09 : NOR  : Rd := Ra !| Rb	     
0x0A : ANDI : Rd := Ra + Imm16    0x17 : STB : mem[ Ra + Imm16 ] := Rd (byte)   
0x0B : ORI  : Rd := Ra + Imm16    0x18 : LDB : Rd := mem[ Ra + Imm16 ] (byte)
0x0C : XORI : Rd := Ra + Imm16	  0x19 : STW : mem[ Ra + Imm16 ] := Rd  
0x0D : NORI : Rd := Ra + Imm16    0x1A : LDW : Rd := mem[ Ra + Imm16 ]
```
================================================================================


# CODEBASE


================================================================================


 - kxasm.c - source code for the assembler


 - kxdasm.c - source code for the disassembler


 - kxvm.c - source code for the virtual machine


================================================================================


# I/O


================================================================================


programs running on the kxvm cpu can interface with the host system via three
memory mapped addresses:


 - putchar address: 0x8000
 - getchar address: 0x8001
 - halt    address: 0x8002


================================================================================


# ASSEMBLY LANGUAGE FORMAT


================================================================================
```
#define my_register r4

label: add my_register r3 r2 ; comment
       subi r3 r3 84         ; another comment
anotherlabel: 		     ; might be a comment here too you never know

.org 099
.data 04 ff cc bb cc
```

