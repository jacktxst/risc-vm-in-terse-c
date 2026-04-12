        addi r1 r0 0x200        ; r1 = addr of greeting

print_greeting:
        ldb  r2 r1 0
        beq  r2 r0 ask          
        stb  r2 r0 0x8000       ; putchar
        addi r1 r1 1
        beq  r0 r0 print_greeting

ask:
        addi r1 r0 0x210        ; r1 = addr of prompt

print_prompt:
        ldb  r2 r1 0
        beq  r2 r0 read
        stb  r2 r0 0x8000
        addi r1 r1 1
        beq  r0 r0 print_prompt

read:
        ldb  r3 r0 0x8001       ; r3 = getchar()

        addi r1 r0 0x220        ; r1 = addr of response prefix

print_response:
        ldb  r2 r1 0
        beq  r2 r0 echo
        stb  r2 r0 0x8000
        addi r1 r1 1
        beq  r0 r0 print_response

echo:
        stb  r3 r0 0x8000       
        addi r4 r0 10
        stb  r4 r0 0x8000       

        addi r5 r0 1
        stb  r5 r0 0x8002      

.org 0x200
.data 72 101 108 108 111 44 32 119 111 114 108 100 33 10 0
; "Hello, world!\n\0"

.org 0x210
.data 69 110 116 101 114 32 97 32 99 104 97 114 58 32 0
; "Enter a char: \0"

.org 0x220
.data 89 111 117 32 116 121 112 101 100 58 32 0
; "You typed: \0"

