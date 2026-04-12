#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned u32;
typedef unsigned long u64;
typedef int i32;

typedef struct {
	u32 start;
	u32 end;
} text_slice;

struct asm_input {
	u8 * text;
	u32 length;
};

struct asm_output {
	u32 * binary_out;
	u32 binary_length_in_quads;
	u32 status;	
};

struct symbol {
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

struct fixup {
	u32 addr;
	text_slice label;
};

struct { 
	struct fixup * data;
	u32 size;
	u32 capacity;
} fixups;

struct { 
	struct symbol * data;
	u32 size;
	u32 capacity;
} symbols;

typedef struct {
	u8 * mnemonic;
	u8 type;
} instruction_definition;

struct define_entry {
	u8 * name;
	u8 * value;
};

struct {
	u32 * data;
	u32 size;
	u32 capacity;
} output_buffer;

u32 read_head, write_head;
u8 * text;

struct {
	struct define_entry * data;
	u32 size;
	u32 capacity;
} defines;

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

void fail(u8 * message) {
	if (text != NULL) {
		u32 line = 1;
		for (u32 i = 0; i < read_head; i++) {
			if (text[i] == '\n') line++;
		}
		printf("assembler error (line %u): %s\n", line, message);
	} else {
		printf("assembler error: %s\n", message);
	}
	exit(1);
}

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

u8 current_char_is_whitespace() {
	if (str_contains_char(" \t",text[read_head])) return 1;
	return 0;
}

void skip_word() {
	while ( !  (current_char_is_whitespace() | str_contains_char(";\n", text[read_head]))  ) {
		read_head++;
	}
}

u8 slice_matches_slice(text_slice a, text_slice b) {
	u32 a_length = a.end - a.start;
	u32 b_length = b.end - b.start;
	if (a_length != b_length) return 0;
	for(u32 i = 0; i < a_length; i++) {
		if ( text[ a.start + i ] != text[ b.start + i ] ) return 0;
	}
	return 1;
}

void skip_whitespace() {
	while ( current_char_is_whitespace() ) read_head++;
}

void skip_to_next_line() {
	while ( text[read_head++] != '\n' ) {}
	return;
}

text_slice get_word_text_slice() {
	u32 start = read_head;
	skip_word();
	u32 end = read_head;
	read_head = start;
	return (text_slice){start, end};
}

u32 expect_number() {

	text_slice word = get_word_text_slice();
	u32 num = 0;

	if ( text[word.start] == '0' && text[word.start+1] == 'x' ) { // hexadecimal number

		word.start += 2;
		for (;word.start<word.end;word.start++) {
			u8 c = text[word.start];
			if ('0' <= c && c <= '9') {
				num = (num << 4) | (c - '0');
			} else if ('a' <= c && c <= 'f') {
				num = (num << 4) | (c - 'a' + 10);
			} else if ('A' <= c && c <= 'F') {
				num = (num << 4) | (c - 'A' + 10);
			} else {
				fail("invalid hexadecimal number");
			}
		}

	} else if ( text[word.start] == '-' ) { // negative decimal number

		word.start++;
		for (;word.start<word.end;word.start++) {
			u8 c = text[word.start];
			if ('0' <= c && c <= '9') {
				num = num * 10 + (c - '0');
			} else {
				fail("invalid decimal number");
			}
		}
		num = (u32)(-(i32)num);

	} else { // positive decimal number

		for (;word.start<word.end;word.start++) {
			u8 c = text[word.start];
			if ('0' <= c && c <= '9') {
				num = num * 10 + (c - '0');
			} else {
				fail("invalid decimal number");
			}
		}

	}

	skip_word();
	return num;

}

u8 is_label() {
	text_slice word = get_word_text_slice();
	return text[word.end - 1] == ':';
}

u8 is_identifier() {
	u8 c = text[read_head];
	return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_';
}

u8 current_word_matches_cstr(u8 * str) {
	text_slice word = get_word_text_slice();
	while ( *str ) {
		if ( text[word.start++] != *str ) { return 0; }
		str++;
	}
	return word.start == word.end;
}

void write_instruction(u32 instruction) {

	instruction = ((instruction & 0xFF000000) >> 24)
                | ((instruction & 0x00FF0000) >>  8)
                | ((instruction & 0x0000FF00) <<  8)
                | ((instruction & 0x000000FF) << 24);

	if (write_head >= output_buffer.capacity) {
		output_buffer.capacity *= 2;
		output_buffer.data = realloc(output_buffer.data, output_buffer.capacity * sizeof(u32) );
	}
	if (write_head >= output_buffer.size) {
		output_buffer.size = write_head + 1;
	}


	output_buffer.data[write_head] = instruction;


	write_head++;
	printf("wrote instruction\n");
}

// BUG : expect_register_name puts the read head two units 
// ahead of the last character meaning, it may go past a newline

// argument list
// rX rX rX

// rX rX 000
// rX rX label

u8 expect_register_name() {
	for (u32 reg_index = 0; reg_index < sizeof(register_names) / sizeof(register_names[0]); reg_index++) {

		if ( current_word_matches_cstr(register_names[reg_index]) ) {
			skip_word();
			return reg_index;
		}

	}
	fail("expected register name\n");
}

struct r_type_arg_list expect_r_type_arg_list() {
	u8 reg_d = expect_register_name();
	skip_whitespace();
	u8 reg_s1 = expect_register_name();
	skip_whitespace();
	u8 reg_s2 = expect_register_name();
	return (r_type_arg_list){
		reg_d,
		reg_s1,
		reg_s2
	};
}

struct i_type_arg_list expect_i_type_arg_list() {
	u8 reg_d = expect_register_name();
	skip_whitespace();
	u8 reg_s = expect_register_name();
	skip_whitespace();

	text_slice current_word = get_word_text_slice();
	if ( is_identifier() ) {
		skip_word();
		return (i_type_arg_list){reg_d, reg_s, 0, 1, current_word};
	} else {
		u16 imm = expect_number();
		return (i_type_arg_list){reg_d, reg_s, imm};
	}
	fail("this should never be reached: expected i type args list");
}

void expect_instruction() {

	for (u32 op_index = 0; op_index < sizeof(isa_table) / sizeof(isa_table[0]); op_index++) {

		instruction_definition instruction = isa_table[op_index];

		if( current_word_matches_cstr( instruction.mnemonic ) ) {

			skip_word();
			skip_whitespace();

			if ( instruction.type == 'r') {

				struct r_type_arg_list args = expect_r_type_arg_list();

				write_instruction(  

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

				struct i_type_arg_list args = expect_i_type_arg_list();

				if(args.uses_label) {

					if ( fixups.size == fixups.capacity ) {
						fixups.capacity *= 2;
						fixups.data = realloc(fixups.data, fixups.capacity * sizeof(struct fixup));
					}

					fixups.data[fixups.size] = (struct fixup){.addr=write_head,.label=args.label};
					fixups.size++;

				}

				write_instruction(  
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
				fail("bad isa table, nonexistent instruction type");
			}
		}
	}
	fail("expected instruction");
}

void expect_directive() {
	if (current_word_matches_cstr("org")) {
		skip_word();
		skip_whitespace();
		u32 addr = expect_number();
		write_head = addr >> 2;
	} else if (current_word_matches_cstr("data")) {
		skip_word();
		u8 * buf = (u8 *)output_buffer.data;
		u32 byte_pos = write_head * 4;
		while (text[read_head] != '\n' && text[read_head] != ';' && text[read_head] != '\0') {
			skip_whitespace();
			if (text[read_head] == '\n' || text[read_head] == ';' || text[read_head] == '\0') break;
			if (byte_pos >= output_buffer.capacity * sizeof(u32)) {
				output_buffer.capacity = (byte_pos+32) / sizeof(u32);
				output_buffer.data = realloc(output_buffer.data, output_buffer.capacity * sizeof(u32));
				buf = (u8 *)output_buffer.data;
			}
			buf[byte_pos++] = (u8)expect_number();
		}
		write_head = (byte_pos + 3) >> 2;

		if (write_head >= output_buffer.size) {
		    output_buffer.size = write_head + 1;
		}

	} else {
		fail("unknown directive");
	}
}

void expect_comment_or_eol() {
	if ( text[read_head] == COMMENT_CHAR ) {
		skip_to_next_line();
		return;
	} 
	else if ( text[read_head] == '\n' ) {
		read_head++;
		return;
	}
	fail("expected comment or end of line.\n");
}

struct asm_input asm_preprocess(struct asm_input input) {

	if (defines.data == NULL) {
		defines.capacity = 8;
		defines.size = 0;
		defines.data = malloc(defines.capacity * sizeof(struct define_entry));
	}

	u8 * src = input.text;
	u32 src_len = input.length;
	u32 out_cap = src_len + 1;
	u8 * out = malloc(out_cap);
	u32 out_pos = 0;

	#define OUT_ENSURE(n) do { while (out_pos+(n) >= out_cap) { out_cap *= 2; out = realloc(out, out_cap); } } while(0)
	#define OUT_CHAR(c)   do { OUT_ENSURE(1); out[out_pos++] = (c); } while(0)
	#define OUT_STR(s,n)  do { OUT_ENSURE(n); memcpy(out+out_pos, s, n); out_pos += (n); } while(0)

	u32 pos = 0;
	while (pos < src_len && src[pos] != '\0') {

		if (src[pos] == '#') {
			pos++;
			while (pos < src_len && (src[pos] == ' ' || src[pos] == '\t')) pos++;

			u32 dir_start = pos;
			while (pos < src_len && src[pos] != ' ' && src[pos] != '\t' && src[pos] != '\n') pos++;
			u32 dir_len = pos - dir_start;

			while (pos < src_len && (src[pos] == ' ' || src[pos] == '\t')) pos++;

			if (dir_len == 7 && memcmp(src + dir_start, "include", 7) == 0) {

				if (src[pos] != '"') fail("expected \" after #include");
				pos++;
				u32 fname_start = pos;
				while (pos < src_len && src[pos] != '"' && src[pos] != '\n') pos++;
				u32 fname_len = pos - fname_start;
				if (src[pos] == '"') pos++;

				if (fname_len >= 512) fail("#include path too long");
				u8 fname[512];
				memcpy(fname, src + fname_start, fname_len);
				fname[fname_len] = '\0';

				FILE * f = fopen(fname, "r");
				if (!f) { printf("assembler error: could not open include file: %s\n", fname); exit(1); }
				fseek(f, 0, SEEK_END);
				u32 flen = (u32)ftell(f);
				fseek(f, 0, SEEK_SET);
				u8 * fbuf = malloc(flen + 1);
				fread(fbuf, 1, flen, f);
				fbuf[flen] = '\0';
				fclose(f);

				struct asm_input inc = { fbuf, flen };
				struct asm_input inc_out = asm_preprocess(inc);
				OUT_STR(inc_out.text, inc_out.length);
				free(fbuf);
				free(inc_out.text);

			} else if (dir_len == 6 && memcmp(src + dir_start, "define", 6) == 0) {

				u32 name_start = pos;
				while (pos < src_len && src[pos] != ' ' && src[pos] != '\t' && src[pos] != '\n') pos++;
				u32 name_len = pos - name_start;

				while (pos < src_len && (src[pos] == ' ' || src[pos] == '\t')) pos++;

				u32 val_start = pos;
				while (pos < src_len && src[pos] != '\n') pos++;
				u32 val_end = pos;
				while (val_end > val_start && (src[val_end-1] == ' ' || src[val_end-1] == '\t')) val_end--;
				u32 val_len = val_end - val_start;

				if (defines.size == defines.capacity) {
					defines.capacity *= 2;
					defines.data = realloc(defines.data, defines.capacity * sizeof(struct define_entry));
				}
				defines.data[defines.size].name = malloc(name_len + 1);
				memcpy(defines.data[defines.size].name, src + name_start, name_len);
				defines.data[defines.size].name[name_len] = '\0';
				defines.data[defines.size].value = malloc(val_len + 1);
				memcpy(defines.data[defines.size].value, src + val_start, val_len);
				defines.data[defines.size].value[val_len] = '\0';
				defines.size++;

			} else {
				fail("unknown preprocessor directive");
			}

			// don't emit anything for # lines
			while (pos < src_len && src[pos] != '\n') pos++;

		} else {
			u8 c = src[pos];
			if (('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_') {

				u32 word_start = pos;
				while (pos < src_len && (
					('a' <= src[pos] && src[pos] <= 'z') ||
					('A' <= src[pos] && src[pos] <= 'Z') ||
					('0' <= src[pos] && src[pos] <= '9') ||
					src[pos] == '_')) {
					pos++;
				}
				u32 word_len = pos - word_start;

				u8 substituted = 0;
				for (u32 i = 0; i < defines.size; i++) {
					u32 def_len = length_of_cstr(defines.data[i].name);
					if (def_len == word_len && memcmp(src + word_start, defines.data[i].name, word_len) == 0) {
						u32 val_len = length_of_cstr(defines.data[i].value);
						OUT_STR(defines.data[i].value, val_len);
						substituted = 1;
						break;
					}
				}
				if (!substituted) {
					OUT_STR(src + word_start, word_len);
				}

			} else {
				OUT_CHAR(src[pos++]);
			}
		}
	}

	out[out_pos] = '\0';

	#undef OUT_ENSURE
	#undef OUT_CHAR
	#undef OUT_STR

	return (struct asm_input){ out, out_pos };
}

struct asm_output asm_process(struct asm_input input) {

	output_buffer.size=0;
	output_buffer.capacity=1;
	output_buffer.data = malloc(sizeof(u32));
	fixups.size = 0;
	fixups.capacity = 1;
	fixups.data = malloc(sizeof(struct fixup));
	symbols.size = 0;
	symbols.capacity = 1;
	symbols.data = malloc(sizeof(struct symbol));
	struct asm_input raw_input = input;
	input = asm_preprocess(input);
	text = input.text;
	read_head = 0;
	write_head = 0;

	begin_first_pass:

		readline:

			if (text[read_head] == '\0') goto begin_second_pass;
			skip_whitespace();
			// expect to find a label, directive, comment/eol, or instruction
			if ( is_label() ) {
				text_slice label = get_word_text_slice();
				label.end--; // remove the colon
				if ( symbols.size == symbols.capacity ) {
					symbols.capacity *= 2;
					symbols.data = realloc(symbols.data, symbols.capacity * sizeof(struct symbol));
				}
				symbols.data[symbols.size] = (struct symbol){.addr=write_head,.label=label};
				symbols.size++;
				skip_word();
				skip_whitespace();
				if ( text[read_head] == COMMENT_CHAR ) {
					skip_to_next_line();
				} 
				else if ( text[read_head] == '\n' ) {
					read_head++;	
				}
				else {
					expect_instruction();
					skip_whitespace();
					expect_comment_or_eol();	
				}
			}
			else if (text[read_head] == '.') { 
				read_head++;
				expect_directive();
				skip_whitespace();
				expect_comment_or_eol();
			}
			else if ( text[read_head] == COMMENT_CHAR ) {
				skip_to_next_line();
			} 
			else if ( text[read_head] == '\n' ) {
				read_head++;
			}
			else {
				expect_instruction();
				skip_whitespace();
				expect_comment_or_eol();
			}

		goto readline;

	begin_second_pass:

		for (u32 fixup_index = 0; fixup_index < fixups.size; fixup_index++) {
			struct fixup fixup = fixups.data[fixup_index];
			for (u32 symbol_index = 0; symbol_index < symbols.size; symbol_index++) {
				if ( slice_matches_slice( fixups.data[fixup_index].label, symbols.data[symbol_index].label ) ) {
					output_buffer.data[ fixup.addr ] = (output_buffer.data[ fixup.addr ] & 0x0000FFFF);  
					output_buffer.data[ fixup.addr ] |= (( symbols.data[symbol_index].addr - (fixup.addr + 1) ) << 8 ) & 0x00FF0000;
					output_buffer.data[ fixup.addr ] |= (( symbols.data[symbol_index].addr - (fixup.addr + 1) ) << 24) & 0xFF000000; 
					goto found_symbol;
				}
			}
			fail("could not find symbol.\n");
			found_symbol: continue;
		}

	cleanup:

		free(fixups.data);
		free(symbols.data);
		fixups.data = 0;
		symbols.data = 0;

	return (struct asm_output) {
		.binary_out = output_buffer.data,
		.binary_length_in_quads = output_buffer.size
	};

} 

// cli syntax: kxasm file.txt -o program.out
int main(int argc, char *argv[]) {
	if (argc < 2) {
		printf("you must pass at least a filename as an argument to run this program\n");
		return -1;
	}
	if (argc > 3) {
		printf("you passed too many arguments! only pass input filename and optional output filename");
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

    if (input.text) {
        size_t read_count = fread(input.text, 1, flength, fptr_in);
        input.text[read_count] = '\0'; 
        input.length = read_count;
    } else {
    	printf("bad file content.");
    	return -1;
    }

	fclose(fptr_in);


	// do the assembly

	// the following function is capable of opening files 
	// during the preprocessing stage if the source file 
	// has #include statements

	struct asm_output asm_output = asm_process(input);


	// write the file back out

	u8 * output_path;

	if (argc > 2) {
		output_path = argv[2];
	} else {
		output_path = "a.kxo";
	}


	FILE * fptr_out = fopen(output_path, "wb");
	if (fptr_out == NULL) {
		printf("could not create output file \"%s\"", output_path);
		return -1;
	}
	u64 write_amt = fwrite(asm_output.binary_out, 4, asm_output.binary_length_in_quads, fptr_out);
	if (write_amt != asm_output.binary_length_in_quads) {
		//printf("error occured when writing to file");
		//return -1;
	}
	fclose(fptr_out);
	return 0;
}
