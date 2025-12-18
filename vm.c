//written by jack lewis on dec. 17, 2025.
#include <stdio.h>
#define MEM_SIZE_BYTES 65536
#define SIGNAL_ADDR 0
#define PRINT_REQUEST_ADDR MEM_SIZE_BYTES/2
#define SCAN_REQUEST_ADDR MEM_SIZE_BYTES/2+1
#define IO_BUFFER_ADDR MEM_SIZE_BYTES/2+2
#define IO_BUFFER_SIZE 8192
#define NUM_GPR 16
#define HIGH4(x) ((x)>>4 & 0xF)
#define LOW4(x)  ((x) & 0xF)
#define DEBUG_RRR(x)   if(debug)printf(x" r%X r%X r%X      core dump ",dest,src1,src2);
#define DEBUG_RRI16(x) if(debug)printf(x" r%X r%X i%04X   core dump ",  dest,src1,imm16);
#define ALUOP(op, b) do{s=(long long)rf[src1] op ( b ); rf[dest]=(int)s;cf=s>>32;}while(0);
typedef unsigned char  byte_t;
typedef unsigned char  nybble_t; 
typedef unsigned short halfword_t;
typedef unsigned int   word_t;
enum opcodes {
  OP_ADD,  OP_ADDI, OP_SUB,  OP_SUBI, 
  OP_ADC,  OP_SBC,  OP_AND,  OP_OR,
  OP_XOR,  OP_NOR,  OP_ANDI, OP_ORI,
  OP_XORI, OP_NORI, OP_SHL,  OP_SHR,
  OP_SHLI, OP_SHRI, OP_JMPI, OP_JREQ, 
  OP_JRLT, OP_MOV,  OP_STB,  OP_LDB
};
word_t rf[NUM_GPR]={0}, cf=0, debug=0, pc=4;
byte_t mem[MEM_SIZE_BYTES]={0};
void cycle() {
  byte_t   op   =  mem[pc];
  nybble_t dest = HIGH4(mem[pc+1]),src1=LOW4(mem[pc+1]),src2=HIGH4(mem[pc+2]);
  int imm16 = ((int) mem[pc+2]      <<8)|(int)mem[pc+3];       
  if(debug)printf("\naddr 0x%04X : ",pc);
  pc+=4; long long s;
  switch (op) {
    case OP_ADD:  ALUOP(+, rf[src2])                                       DEBUG_RRR("add "); break;
    case OP_ADDI: ALUOP(+, imm16)                                        DEBUG_RRI16("addi"); break;
    case OP_SUB:  ALUOP(-, rf[src2])                                       DEBUG_RRR("sub "); break;
    case OP_SUBI: ALUOP(-, imm16)                                        DEBUG_RRI16("subi"); break;
    case OP_ADC:  ALUOP(+, rf[src2]+cf)                                    DEBUG_RRR("adc "); break;
    case OP_SBC:  ALUOP(-, rf[src2]+cf)                                    DEBUG_RRR("sbc "); break;
    case OP_AND:  ALUOP(&, rf[src2])                                       DEBUG_RRR("and "); break;
    case OP_OR:   ALUOP(|, rf[src2])                                       DEBUG_RRR("or  "); break;
    case OP_XOR:  ALUOP(^, rf[src2])                                       DEBUG_RRR("xor "); break;
    case OP_NOR:  rf[dest]=~(rf[src1]|rf[src2]);                           DEBUG_RRR("nor "); break;
    case OP_ANDI: ALUOP(&, imm16)                                        DEBUG_RRI16("andi"); break;
    case OP_ORI:  ALUOP(|, imm16)                                        DEBUG_RRI16("ori "); break;
    case OP_XORI: ALUOP(^, imm16)                                        DEBUG_RRI16("xori"); break;
    case OP_NORI: rf[dest]=~(rf[src1]|imm16);                            DEBUG_RRI16("nori"); break;
    case OP_SHL:  rf[dest]=rf[src1]<<rf[src2];                             DEBUG_RRR("shl "); break;
    case OP_SHR:  rf[dest]=rf[src1]>>rf[src2];                             DEBUG_RRR("shr "); break;  
    case OP_SHLI: rf[dest]=rf[src1]<<imm16;                              DEBUG_RRI16("shli"); break;
    case OP_SHRI: rf[dest]=((unsigned)rf[src1])>>imm16;                  DEBUG_RRI16("shri"); break;
    case OP_JMPI: pc=rf[src1]+imm16;                                     DEBUG_RRI16("jmpi"); break;
    case OP_JREQ: if(rf[dest]==rf[src1])pc+=imm16;                       DEBUG_RRI16("jreq"); break;
    case OP_JRLT: if(rf[dest]< rf[src1])pc+=imm16;                       DEBUG_RRI16("jrlt"); break;
    case OP_MOV:  rf[dest]=rf[src1];                                       DEBUG_RRR("mov "); break;
    case OP_STB:  mem[rf[src1]+rf[src2]]=*((char*)(rf+dest));              DEBUG_RRR("stb "); break;
    case OP_LDB:  rf[dest]=mem[rf[src1]+rf[src2]];                         DEBUG_RRR("ldb "); break;
    default: mem[SIGNAL_ADDR] = 1; break;
  } 
  if(debug)for(int i=0; i<NUM_GPR; i++) {
    printf("r%X=0x%8X ",i,rf[i]);
  }
}
void dump(int stop) {
  for(int i=0; i<stop; i+=4) {
    int v=((int)mem[i+0]<<24)|((int)mem[i+1]<<16)|((int)mem[i+2]<<8)|((int)mem[i+3]<<0);
    printf("%04X: %08X\n",i,v);
  }
}
int main() {
  printf("debug mode? y/n: ");if(fgetc(stdin)=='y')debug=1;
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
  dump(0x80);
  while(!mem[SIGNAL_ADDR]){
    if(mem[PRINT_REQUEST_ADDR]) {
      printf(debug?"\n\n%s":"%s",mem+IO_BUFFER_ADDR);
      mem[PRINT_REQUEST_ADDR]=0;
    }
    if(mem[SCAN_REQUEST_ADDR]) {
      fgets(mem+IO_BUFFER_ADDR,IO_BUFFER_SIZE,stdin);
      mem[SCAN_REQUEST_ADDR]=0;
    } 
    cycle();
    if(debug) {char dummy=fgetc(stdin);}
  } 
  printf("cpu terminated\npc: 0x%X\n",pc);
}
