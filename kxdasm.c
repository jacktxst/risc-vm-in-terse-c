#define HIGH4(x) ((x)>>4 & 0xF)
#define LOW4(x)  ((x) & 0xF)
#include <stdio.h>

typedef unsigned char u8;

typedef struct {
	u8 * mnemonic;
	u8 type;
} instruction_definition;

instruction_definition isa_table[] = {

	(instruction_definition){.mnemonic = "add" , .type = 'r'},
	(instruction_definition){.mnemonic = "addi", .type = 'i'},
	(instruction_definition){.mnemonic = "adc" , .type = 'r'},
	(instruction_definition){.mnemonic = "sub" , .type = 'r'},
	(instruction_definition){.mnemonic = "subi", .type = 'i'},
	(instruction_definition){.mnemonic = "subc", .type = 'r'},
	(instruction_definition){.mnemonic = "and" , .type = 'r'},
	(instruction_definition){.mnemonic = "or"  , .type = 'r'},
	(instruction_definition){.mnemonic = "xor" , .type = 'r'},
	(instruction_definition){.mnemonic = "nor" , .type = 'r'},
	(instruction_definition){.mnemonic = "andi", .type = 'i'},
	(instruction_definition){.mnemonic = "ori" , .type = 'i'},
	(instruction_definition){.mnemonic = "xori", .type = 'i'},
	(instruction_definition){.mnemonic = "nori", .type = 'i'},
	(instruction_definition){.mnemonic = "shl",  .type = 'r'},
	(instruction_definition){.mnemonic = "shr",  .type = 'r'},
	(instruction_definition){.mnemonic = "shli", .type = 'i'},
	(instruction_definition){.mnemonic = "shri", .type = 'i'},
	(instruction_definition){.mnemonic = "jmp",  .type = 'i'},
	(instruction_definition){.mnemonic = "beq",  .type = 'i'},
	(instruction_definition){.mnemonic = "bne",  .type = 'i'},
	(instruction_definition){.mnemonic = "blt",  .type = 'i'},
	(instruction_definition){.mnemonic = "bge",  .type = 'i'},
	(instruction_definition){.mnemonic = "stb",  .type = 'i'},
	(instruction_definition){.mnemonic = "ldb",  .type = 'i'},
	(instruction_definition){.mnemonic = "stw",  .type = 'i'},
	(instruction_definition){.mnemonic = "ldw",  .type = 'i'}

};

int main( int argc, char * argv[] ) {
	if (argc != 2) return -1;
	FILE * fptr = fopen(argv[1],"rb");
	if (!fptr) return -1;
	unsigned char instruction[4];
	while(fread( instruction, 1, 4, fptr )) {

		printf( " : 0x%08X : " , ftell(fptr)-4);
		printf( " : 0x%02x%02x%02x%02x : ", instruction[0], instruction[1], instruction[2], instruction[3] ); 
		char dest=HIGH4(instruction[1]),
		     src1=LOW4(instruction[1]),
		     src2=HIGH4(instruction[2]);

  		int imm16   = ((int)instruction[2]<<8)|(int)instruction[3];
        int imm16_s = (imm16&0x8000)?(imm16|0xFFFF0000):imm16;

    	switch (isa_table[ instruction[0] ].type) {
    		case 'r':
    			printf(" : %4s r%02d r%02d r%02d   : ", isa_table[ instruction[0] ].mnemonic, dest, src1, src2 );
    			break;
    		case 'i':
				printf(" : %4s r%02d r%02d x%02x%02x : ", isa_table[ instruction[0] ].mnemonic, dest, src1, instruction[2], instruction[3]);
				break;
		default:
			printf(" :  nop ___ ___ _____ : ");
			break;
        }        

		printf( " : %.4s : \n", instruction );
	}
	fclose(fptr);
}
