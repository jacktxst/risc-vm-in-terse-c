#include <stdio.h>
#include <stdlib.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned u32;
typedef unsigned long u64;
typedef int i32;

typedef struct {
	u8 * mnemonic;
	u8 type;
} instruction_definition;

#define COMMENT_CHAR ';'

u8 * register_names[] = {
	"r0",
	"r1",
	"r2",
	"r3",
	"r4",
	"r5",
	"r6",
	"r7",
	"r8",
	"r9",
	"r10",
	"r11",
	"r12",
	"r13",
	"r14",
	"r15"
};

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

u32 length_of_cstr(u8 * cstr) {
	u32 len = 0;
	while (*(cstr++)) len++;
	return len;
}

u8 str_contains_char(u8 * str, u8 character) {
	while (*str) {
		if (*str == character) return 1;
		str++;
	}
	return 0;
}

typedef struct {
	u32 start;
	u32 end;
} text_slice;

struct asm_input {
	u8 * text;
};

struct asm_output {
	u32 * bin;
	u32 size_in_words;
	u8  * error;
};

struct symbol {
	u32 addr;
	text_slice label;
};

struct fixup {
	u32 addr;
	text_slice label;
};

typedef struct r_type_arg_list {
	u8 reg_d;
	u8 reg_s1;
	u8 reg_s2;
} r_type_arg_list;

typedef struct i_type_arg_list {
	u8 reg_d;
	u8 reg_s;
	u16 imm;
	u8 uses_label;
	text_slice label;
} i_type_arg_list;

typedef struct {

	struct symbol * symbols;
	u32    symbols_size;
	u32    symbols_capacity;

	struct fixup * fixups;
	u32    fixups_size;
	u32    fixups_capacity;

	u8 *   text;
	u32    read_head;
	u32    write_head;

	u32 *  o_buffer;
	u32    o_size;
	u32    o_capacity;

	u8  *  error;

} assembler_data;

struct define_entry {
	u8 * name;
	u8 * value;
};

typedef struct { 

	struct define_entry * defines;
	u32 defines_size;
	u32 defines_capacity;

} preproc_data;

void fail(assembler_data * a, u8 * message) {
	if (a->text != NULL) {
		u32 line = 1;
		for (u32 i = 0; i < a->read_head; i++) {
			if (a->text[i] == '\n') line++;
		}
		printf("assembler error (line %u): %s\n", line, message);
	} else {
		printf("assembler error: %s\n", message);
	}
	exit(-1);	
	a->error = message;

}

u8 current_char_is_whitespace(assembler_data * a) {
	if (str_contains_char(" \t",a->text[a->read_head])) return 1;
	return 0;
}

// moves the read head forward until whitespace, a newline, or a comment is encounter.
// i.e., places the read head one character after the last character of a word
void skip_word(assembler_data * a) {
	while ( ! (current_char_is_whitespace(a) | str_contains_char(";\n", a->text[a->read_head])) ) {
		a->read_head++;
	}
}

u8 slice_matches_slice(assembler_data * as, text_slice a, text_slice b) {
	u32 a_length = a.end - a.start;
	u32 b_length = b.end - b.start;
	if (a_length != b_length) return 0;
	for(u32 i = 0; i < a_length; i++) {
		if ( as->text[ a.start + i ] != as->text[ b.start + i ] ) return 0;
	}
	return 1;
}

void skip_whitespace(assembler_data * a) {
	while ( current_char_is_whitespace(a) ) { a->read_head++; }
}

void skip_to_next_line(assembler_data * a) {
	while ( a->text[a->read_head] != '\n' ) { a->read_head++; }
}

text_slice get_word_text_slice(assembler_data * a) {
	u32 start = a->read_head;
	skip_word(a);
	u32 end = a->read_head;
	a->read_head = start;
	return (text_slice){start, end};
}

u32 expect_number(assembler_data * a) {

	text_slice word = get_word_text_slice(a);
	u32 num = 0;

	if ( a->text[word.start] == '0' && a->text[word.start+1] == 'x' ) { // hexadecimal number

		word.start += 2;
		for (;word.start<word.end;word.start++) {
			u8 c = a->text[word.start];
			if ('0' <= c && c <= '9') {
				num = (num << 4) | (c - '0');
			} else if ('a' <= c && c <= 'f') {
				num = (num << 4) | (c - 'a' + 10);
			} else if ('A' <= c && c <= 'F') {
				num = (num << 4) | (c - 'A' + 10);
			} else {
				fail(a, "invalid hexadecimal number");
			}
		}

	} else if ( a->text[word.start] == '-' ) { // negative decimal number

		word.start++;
		for (;word.start<word.end;word.start++) {
			u8 c = a->text[word.start];
			if ('0' <= c && c <= '9') {
				num = num * 10 + (c - '0');
			} else {
				fail(a, "invalid decimal number");
			}
		}
		num = (u32)(-(i32)num);

	} else { // positive decimal number

		for (;word.start<word.end;word.start++) {
			u8 c = a->text[word.start];
			if ('0' <= c && c <= '9') {
				num = num * 10 + (c - '0');
			} else {
				fail(a, "invalid decimal number");
			}
		}

	}

	skip_word(a);
	return num;

}

u8 is_label(assembler_data * a) {
	text_slice word = get_word_text_slice(a);
	return a->text[word.end - 1] == ':';
}

u8 is_identifier(assembler_data * a) {
	u8 c = a->text[a->read_head];
	return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_';
}

u8 current_word_matches_cstr(assembler_data * a, u8 * str) {
	text_slice word = get_word_text_slice(a);
	while ( *str ) {
		if ( a->text[word.start++] != *str ) { return 0; }
		str++;
	}
	return word.start == word.end;
}

void write_instruction(assembler_data * a, u32 instruction) {

	instruction = ((instruction & 0xFF000000) >> 24)
                | ((instruction & 0x00FF0000) >>  8)
                | ((instruction & 0x0000FF00) <<  8)
                | ((instruction & 0x000000FF) << 24);

	if (a->write_head >= a->o_capacity) {
		a->o_capacity *= 2;
		a->o_buffer = realloc(a->o_buffer, a->o_capacity * sizeof(u32) );
	}
	if (a->write_head >= a->o_size) {
		a->o_size = a->write_head + 1;
	}

	a->o_buffer[a->write_head] = instruction;
	a->write_head++;
}

u8 expect_register_name(assembler_data * a) {
	for (u32 reg_index = 0; reg_index < sizeof(register_names) / sizeof(register_names[0]); reg_index++) {

		if ( current_word_matches_cstr(a, register_names[reg_index]) ) {
			skip_word(a);
			return reg_index;
		}

	}
	fail(a, "expected register name\n");
}

struct r_type_arg_list expect_r_type_arg_list(assembler_data * a) {
	u8 reg_d = expect_register_name(a);
	skip_whitespace(a);
	u8 reg_s1 = expect_register_name(a);
	skip_whitespace(a);
	u8 reg_s2 = expect_register_name(a);
	return (r_type_arg_list){
		reg_d,
		reg_s1,
		reg_s2
	};
}

struct i_type_arg_list expect_i_type_arg_list(assembler_data * a) {
	u8 reg_d = expect_register_name(a);
	skip_whitespace(a);
	u8 reg_s = expect_register_name(a);
	skip_whitespace(a);

	text_slice current_word = get_word_text_slice(a);
	if ( is_identifier(a) ) {
		skip_word(a);
		return (i_type_arg_list){reg_d, reg_s, 0, 1, current_word};
	} else {
		u16 imm = expect_number(a);
		return (i_type_arg_list){reg_d, reg_s, imm};
	}
	fail(a, "this should never be reached: expected i type args list");
}

void expect_instruction(assembler_data * a) {

	for (u32 op_index = 0; op_index < sizeof(isa_table) / sizeof(isa_table[0]); op_index++) {

		instruction_definition instruction = isa_table[op_index];

		if( current_word_matches_cstr( a, instruction.mnemonic ) ) {

			skip_word(a);
			skip_whitespace(a);

			if ( instruction.type == 'r') {

				struct r_type_arg_list args = expect_r_type_arg_list(a);

				write_instruction(  a,

					( op_index    << 24)
					 |
					( args.reg_d  << 20)
					 |
					( args.reg_s1 << 16)
					 |
					( args.reg_s2 << 12)

				);

				return;

			} else if ( instruction.type == 'i' ) {

				struct i_type_arg_list args = expect_i_type_arg_list(a);

				if(args.uses_label) {

					if ( a->fixups_size == a->fixups_capacity ) {
						a->fixups_capacity *= 2;
						a->fixups = realloc(a->fixups, a->fixups_capacity * sizeof(struct fixup));
					}

					a->fixups[a->fixups_size] = (struct fixup){.addr=a->write_head,.label=args.label};
					a->fixups_size++;

				}

				write_instruction(  a,
					( op_index    << 24)
					 |
					( args.reg_d  << 20)
					 |
					( args.reg_s << 16)
					 |
					( args.imm )
				);

				return;

			} else {
				fail(a, "bad isa table, nonexistent instruction type");
			}
		}
	}
	fail(a, "expected instruction");
}

void expect_directive(assembler_data * a) {
	if (current_word_matches_cstr(a, "org")) {
		skip_word(a);
		skip_whitespace(a);
		a->write_head = expect_number(a) >> 2;
	} else if (current_word_matches_cstr(a, "data")) {
		skip_word(a);
		u8 * buf = (u8 *)(a->o_buffer);
		u32 byte_pos = a->write_head * 4;
		u8 c = a->text[a->read_head];
		while (c != '\n' && c != ';' && c != '\0') {
			skip_whitespace(a);
			u8 c = a->text[a->read_head];
			if ( c == '\n' || c == ';' || c == '\0') break;
			if (byte_pos >= a->o_capacity * sizeof(u32)) {
				a->o_capacity = (byte_pos+32) / sizeof(u32);
				a->o_buffer = realloc(a->o_buffer, a->o_capacity * sizeof(u32));
				buf = (u8 *)(a->o_buffer);
			}
			buf[byte_pos++] = (u8)expect_number(a);
		}
		a->write_head = (byte_pos + 3) >> 2;

		if (a->write_head >= a->o_size) {
		    a->o_size = a->write_head + 1;
		}

	} else {
		fail(a, "unknown directive");
	}
}

void expect_comment_or_eol(assembler_data * a) {
	if ( a->text[a->read_head] == COMMENT_CHAR ) {
		skip_to_next_line(a);
		return;
	} 
	else if ( a->text[a->read_head] == '\n' ) {
		a->read_head++;
		return;
	}
	fail(a, "expected comment or end of line.\n");
}

struct asm_input asm_preprocess(struct asm_input input) {
	return input;
}

struct asm_output asm_process(struct asm_input input) {

	input = asm_preprocess(input);

	assembler_data a = {
		.text = input.text,
		.o_capacity = 1,
		.o_buffer = malloc(sizeof(u32)),
		.fixups_capacity = 1,
		.fixups = malloc(sizeof(struct fixup)),
		.symbols_capacity = 1,
		.symbols = malloc(sizeof(struct symbol))
	};

	begin_first_pass:

		readline:

			if (a.text[a.read_head] == '\0') goto begin_second_pass;
			skip_whitespace(&a);
			// expect to find a label, directive, comment/eol, or instruction
			if ( is_label(&a) ) {
				text_slice label = get_word_text_slice(&a);
				label.end--; // remove the colon
				if ( a.symbols_size == a.symbols_capacity ) {
					a.symbols_capacity *= 2;
					a.symbols = realloc(a.symbols, a.symbols_capacity * sizeof(struct symbol));
				}
				a.symbols[a.symbols_size] = (struct symbol){.addr=a.write_head,.label=label};
				a.symbols_size++;
				skip_word(&a);
				skip_whitespace(&a);
				if ( a.text[a.read_head] == COMMENT_CHAR ) {
					skip_to_next_line(&a);
				} 
				else if ( a.text[a.read_head] == '\n' ) {
					a.read_head++;	
				}
				else {
					expect_instruction(&a);
					skip_whitespace(&a);
					expect_comment_or_eol(&a);	
				}
			}
			else if (a.text[a.read_head] == '.') { 
				a.read_head++;
				expect_directive(&a);
				skip_whitespace(&a);
				expect_comment_or_eol(&a);
			}
			else if ( a.text[a.read_head] == COMMENT_CHAR ) {
				skip_to_next_line(&a);
			} 
			else if ( a.text[a.read_head] == '\n' ) {
				a.read_head++;
			}
			else {
				expect_instruction(&a);
				skip_whitespace(&a);
				expect_comment_or_eol(&a);
			}

		goto readline;

	begin_second_pass:

		for (u32 fixup_index = 0; fixup_index < a.fixups_size; fixup_index++) {
			struct fixup fixup = a.fixups[fixup_index];
			for (u32 symbol_index = 0; symbol_index < a.symbols_size; symbol_index++) {
				if ( slice_matches_slice( &a, a.fixups[fixup_index].label, a.symbols[symbol_index].label ) ) {
					a.o_buffer[ fixup.addr ]  = (a.o_buffer[ fixup.addr ] & 0x0000FFFF);  
					a.o_buffer[ fixup.addr ] |= (( a.symbols[symbol_index].addr - (fixup.addr + 1) ) << 8 ) & 0x00FF0000;
					a.o_buffer[ fixup.addr ] |= (( a.symbols[symbol_index].addr - (fixup.addr + 1) ) << 24) & 0xFF000000; 
					goto found_symbol;
				}
			}
			fail(&a, "could not find symbol.\n");
			found_symbol: continue;
		}

	cleanup:

		free(a.fixups);
		free(a.symbols);

	return (struct asm_output) {
		.bin = a.o_buffer,
		.size_in_words = a.o_size
	};

} 

int main(int argc, char *argv[]) {
	if (argc < 2 || argc > 3) {
		printf("usage: kxasm input_filename [output_filename]\n");
		return -1;
	}
	FILE * fptr_in = fopen(argv[1], "r");
	if (fptr_in == NULL) {
		printf("could not open file \"%s\"", argv[1]);
		return -1;
	}
	fseek(fptr_in, 0, SEEK_END);
    u64 flength = ftell(fptr_in);
    fseek(fptr_in, 0, SEEK_SET);
    struct asm_input input = {
		.text = malloc(flength + 1),
	};
	if (!input.text) {
		printf("bad file content.");
    	return -1;
	}

    size_t read_count = fread(input.text, 1, flength, fptr_in);
    input.text[read_count] = '\0'; 

	fclose(fptr_in);

	struct asm_output asm_output = asm_process(input);

	u8 * output_path;

	output_path = (argc == 3) ? argv[2] : "a.kxo";

	FILE * fptr_out = fopen(output_path, "wb");
	if (fptr_out == NULL) {
		printf("could not create output file \"%s\"", output_path);
		return -1;
	}
	u64 write_amt = fwrite(asm_output.bin, 4, asm_output.size_in_words, fptr_out);
	if (write_amt != asm_output.size_in_words) {
		printf("error occured when writing to file");
		//return -1;
	}
	fclose(fptr_out);
	return 0;
}
