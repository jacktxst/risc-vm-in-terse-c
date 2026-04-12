//written by jack lewis on dec. 17, 2025.
#include <stdio.h>
#define MEM_SIZE_BYTES 65536 // 64 KiB
#define PUTCHAR_ADDR   0x8000
#define GETCHAR_ADDR   0x8001
#define HALT_ADDR      0x8002
#define NUM_GPR        16
#define HIGH4(x) ((x)>>4 & 0xF)
#define LOW4(x)  ((x) & 0xF)
#define DEBUG_RRR(x) if(debug)printf(x" r%X r%X r%X      core dump ",dest,src1,src2);
#define DEBUG_RRI(x) if(debug)printf(x" r%X r%X i%04X   core dump ",  dest,src1,imm16);
#define ALUOP(op, b) do{s=(long long)rf[src1] op ( b ); rf[dest]=(int)s;cf=s>>32;}while(0);
typedef unsigned char  byte_t;
typedef unsigned char  nybble_t;
typedef unsigned short halfword_t;
typedef unsigned int   word_t;

byte_t mem[MEM_SIZE_BYTES]={0},halt=0;
word_t rf[NUM_GPR]={0}, cf=0, debug=0, pc=0;


static inline void mem_wb(word_t addr, byte_t val) {
    if (addr == PUTCHAR_ADDR) { putchar(val); return; }
    if (addr == HALT_ADDR) halt = 1;
    mem[addr] = val;
}
static inline byte_t mem_rb(word_t addr) {
    if (addr == GETCHAR_ADDR) { return (byte_t)getchar(); }
    return mem[addr];
}
static inline void mem_ww(word_t addr, word_t val) {
    if (addr == PUTCHAR_ADDR) { putchar(val & 0xFF); return; }
    *(word_t*)(mem+addr) = val;
}
static inline word_t mem_rw(word_t addr) {
    if (addr == GETCHAR_ADDR) return (word_t)getchar();
    return *(word_t*)(mem+addr);
}

enum opcodes {
  OP_ADD,  OP_ADDI, OP_ADC,  OP_SUB,
  OP_SUBI, OP_SBC,  OP_AND,  OP_OR,
  OP_XOR,  OP_NOR,  OP_ANDI, OP_ORI,
  OP_XORI, OP_NORI, OP_SHL,  OP_SHR,
  OP_SHLI, OP_SHRI, OP_JMP,  OP_BEQ,
  OP_BNE,  OP_BLT,  OP_BGE,  OP_STB,
  OP_LDB,  OP_STW,  OP_LDW
};

void cycle() {
  byte_t op=mem[pc];
  nybble_t dest=HIGH4(mem[pc+1]),src1=LOW4(mem[pc+1]),src2=HIGH4(mem[pc+2]);
  int imm16=((int)mem[pc+2]<<8)|(int)mem[pc+3];
  int imm16_s=(imm16&0x8000)?(imm16|0xFFFF0000):imm16;
  if(debug)printf("\naddr 0x%04X : ",pc);
  pc+=4; long long s;
  switch (op) {
    case OP_ADD:  ALUOP(+, rf[src2])                          DEBUG_RRR("add "); break;
    case OP_ADDI: ALUOP(+, imm16)                             DEBUG_RRI("addi"); break;
    case OP_ADC:  ALUOP(+, rf[src2]+cf)                       DEBUG_RRR("adc "); break;
    case OP_SUB:  ALUOP(-, rf[src2])                          DEBUG_RRR("sub "); break;
    case OP_SUBI: ALUOP(-, imm16)                             DEBUG_RRI("subi"); break;
    case OP_SBC:  ALUOP(-, rf[src2]+cf)                       DEBUG_RRR("sbc "); break;
    case OP_AND:  ALUOP(&, rf[src2])                          DEBUG_RRR("and "); break;
    case OP_OR:   ALUOP(|, rf[src2])                          DEBUG_RRR("or  "); break;
    case OP_XOR:  ALUOP(^, rf[src2])                          DEBUG_RRR("xor "); break;
    case OP_NOR:  rf[dest]=~(rf[src1]|rf[src2]);              DEBUG_RRR("nor "); break;
    case OP_ANDI: ALUOP(&, imm16)                             DEBUG_RRI("andi"); break;
    case OP_ORI:  ALUOP(|, imm16)                             DEBUG_RRI("ori "); break;
    case OP_XORI: ALUOP(^, imm16)                             DEBUG_RRI("xori"); break;
    case OP_NORI: rf[dest]=~(rf[src1]|imm16);                 DEBUG_RRI("nori"); break;
    case OP_SHL:  rf[dest]=rf[src1]<<rf[src2];                DEBUG_RRR("shl "); break;
    case OP_SHR:  rf[dest]=rf[src1]>>rf[src2];                DEBUG_RRR("shr "); break;
    case OP_SHLI: rf[dest]=rf[src1]<<imm16;                   DEBUG_RRI("shli"); break;
    case OP_SHRI: rf[dest]=((unsigned)rf[src1])>>imm16;       DEBUG_RRI("shri"); break;

    case OP_JMP:  pc=(rf[src1]+imm16)*4;                      DEBUG_RRI("jmp "); break;
    case OP_BEQ:  if(rf[dest]==rf[src1])pc+=imm16_s*4;        DEBUG_RRI("beq "); break;
    case OP_BNE:  if(rf[dest]!=rf[src1])pc+=imm16_s*4;        DEBUG_RRI("bne "); break;
    case OP_BLT:  if(rf[dest]< rf[src1])pc+=imm16_s*4;        DEBUG_RRI("blt "); break;
    case OP_BGE:  if(rf[dest]>=rf[src1])pc+=imm16_s*4;        DEBUG_RRI("bge "); break;

    case OP_STB:  mem_wb(rf[src1]+imm16, (byte_t)rf[dest]);   DEBUG_RRI("stb "); break;
    case OP_LDB:  rf[dest]=mem_rb(rf[src1]+imm16);            DEBUG_RRI("ldb "); break;
    case OP_STW:  mem_ww(rf[src1]+imm16, rf[dest]);           DEBUG_RRI("stw "); break;
    case OP_LDW:  rf[dest]=mem_rw(rf[src1]+imm16);            DEBUG_RRI("ldw "); break;

    default: halt = 1; break;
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

int main(int argc, char *argv[]) {
  if(argc != 2) { printf("usage: kxvm [path to ram image]\n"); return -1; }
  FILE*fp=fopen(argv[1],"rb");
  if(!fp) { printf("failed to open file.\n"); return -1; }
  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  fseek(fp, 0, SEEK_SET);
  fread(mem, 1, size, fp);
  fclose(fp);
  printf("debug mode? y/n: "); 
  int c = fgetc(stdin);
  if (c == 'y') debug = 1;
  while (c != '\n' && c != EOF) c = fgetc(stdin);
  if(debug)dump(0x80);
  while(!halt) {
    rf[0]=0;
    cycle();
    if(debug) { char dummy=fgetc(stdin); }
  }
  if(debug) dump(0x80), printf("cpu terminated\npc: 0x%X\n",pc);
}
