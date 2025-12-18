//written by jack lewis on dec. 18, 2025.
//upgrades bytecode from v0.9 to v1.0
#include <stdio.h>
#define MEM_SIZE_BYTES 65536
#define HIGH4(x) ((x)>>4 & 0xF)
#define LOW4(x)  ((x) & 0xF)
typedef unsigned char  byte_t;
typedef unsigned char  nybble_t;
typedef unsigned int   word_t;
byte_t mem[MEM_SIZE_BYTES]={0};
word_t pc=0;
enum new_opcodes {
    OP_ADD,  OP_ADDI, OP_SUB,  OP_SUBI, 
    OP_ADC,  OP_SBC,  OP_AND,  OP_OR,
    OP_XOR,  OP_NOR,  OP_ANDI, OP_ORI,
    OP_XORI, OP_NORI, OP_SHL,  OP_SHR,
    OP_SHLI, OP_SHRI, OP_JMPI, OP_JREQ, 
    OP_JRLT, OP_MOV,  OP_STB,  OP_LDB
  };
byte_t patched_opcodes[9] = {
    OP_ADD , OP_ADDI, OP_SHLI, OP_SHRI,
  OP_JMPI, OP_JRLT, OP_MOV , OP_STB ,
  OP_LDB
};
int main() {
    FILE*fp=fopen("mem.txt","r");
    int c, ignore=0, i=0;
    while((c=fgetc(fp))!=EOF){
        if(ignore){if(c=='\n'){ignore=0;}continue;}
        if(c=='#'){ignore = 1;continue;}
        if(c<33)continue;
        char nyb=c>'9'?c-'A'+10:c-'0';
        mem[i++>>1]=(i%2)?(mem[i>>1]+nyb):(nyb<<4);
    }
    fclose(fp);
    i=(i)>>3; // number of instructions to patch
    for(int j=0;j<i;j++){
        byte_t   op   =  mem[pc];
        nybble_t src1=LOW4(mem[pc+1]),src2=HIGH4(mem[pc+2]);
        int imm12 = ((int)(mem[pc+2]&0x0F)<<8)|(int)mem[pc+3];
        if (op==5) { // convert the imm12 to an imm16
          mem[pc+1] = (src1<<4)|(src2);
          mem[pc+2] = (imm12)>>8;
          mem[pc+3] = imm12;
        }
        if (op<0x09) mem[pc] = patched_opcodes[op];
        printf("%02X %02X %02X %02X\n", mem[pc], mem[pc+1], mem[pc+2], mem[pc+3]);
        pc+=4;
    }
}