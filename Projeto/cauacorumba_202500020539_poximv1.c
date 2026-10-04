#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define OFFSET 0x80000000UL
#define MEM_SIZE (32 * 1024)

static uint32_t sign_extension(uint32_t value, uint8_t bits);

static uint32_t get_4_0(uint32_t value);

static uint32_t get_31_0(int64_t value);

static uint32_t get_63_32(int64_t value);

static void write_trace(FILE *output, uint32_t pc, const char* operation, const char* operands, const char* result);

//#IA
//#BigPickle["Com base na função write_trace existente e no formato definido no arquivo OUTPUT do professor, ajude a criar e padronizar as funções auxiliares de geração do trace para instruções I-type, R-type, load, store, branch e saltos jal/jalr. Inclua a seleção dos operadores e a formatação dos operandos e resultados de cada tipo. Trate a linha de ebreak separadamente, sem o preenchimento usado nas demais instruções."]
static int i_type_kind(const char* operation);
static const char* i_type_op(const char* operation);
static void write_trace_I(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label, const uint32_t* x,
	const char* operation, uint32_t result);

static int r_type_kind(const char* operation);
static const char* r_type_op(const char* operation);
static void write_trace_R(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label, const uint32_t* x,
	const char* operation, uint32_t result);

static void write_trace_L(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label,
	uint32_t addr, const char* operation, uint32_t result);

static void write_trace_S(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label,
	uint32_t addr, const char* operation, uint32_t value, int width);

static const char* b_type_op(const char* operation);
static void write_trace_B(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label, const uint32_t* x,
	const char* operation, uint32_t taken, uint32_t new_pc);

static void write_trace_JAL(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label,
	uint32_t new_pc, uint32_t rd_val);
static void write_trace_JALR(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label,
	uint32_t base_pc, uint32_t rd_val);

int main(int argc, char* argv[]) {

	if(argc != 3){
		fprintf(stderr, "Error: Invalid number of arguments. Usage: %s <input_file> <output_file>\n", argv[0]);
		return 1;
	}

	//opening input and output files
	FILE *input = fopen(argv[1], "r");
	if(input == NULL){
		fprintf(stderr, "Error: Received a NULL pointer in input dasta.\n");
		return 1;
	}
	FILE* output = fopen(argv[2], "w");
	if(output == NULL){
		fprintf(stderr, "Error: Received a NULL pointer in output data.\n");
		fclose(input);
		return 1;
	}
	
	//memory alocation
	uint8_t* mem = (uint8_t*)(calloc(MEM_SIZE, 1));
	if(mem == NULL){
		fprintf(stderr, "Error: Failed to allocate memory.\n");
		return 1;
	}
	
	//creating 32 registers initialized with zero and labels
	uint32_t x[32] = { 0 };
	const char* x_label[32] = {
	"zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", 
	"s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5", 
	"a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7", 
	"s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};
	
	//creating pc register
	uint32_t pc = OFFSET;
	
	//.hex parser
	char buffer[256];
	uint32_t endereco_atual = 0;
	char* token;
	uint8_t byte;
	while(fgets(buffer, sizeof(buffer), input)){
		buffer[strcspn(buffer, "\n")] = '\0';

		if(buffer[0] == '@'){
			endereco_atual = strtol(buffer+1, NULL, 16);
			continue;
		}
		
		token = strtok(buffer, " ");
		while(token != NULL){
			byte = strtol(token, NULL, 16);
		
			uint32_t indice = endereco_atual - OFFSET;
			if(indice < MEM_SIZE){
				mem[indice] = byte;
			}
			else{
				fprintf(stderr, "Error: Memory access out of bounds.\n");
			}
			
			endereco_atual++;
			token = strtok(NULL, " ");
		}
	}

	int run = 1;
	//run loop
	while (run){
		//reading instruction from memory
		if(pc - OFFSET > MEM_SIZE-4){
			run = 0;
			break;
		}
		uint8_t byte0 = mem[pc - OFFSET];
		uint8_t byte1 = mem[pc - OFFSET+1];
		uint8_t byte2 = mem[pc - OFFSET+2];
		uint8_t byte3 = mem[pc - OFFSET+3];
		const uint32_t instruction = (uint32_t) byte0 | (uint32_t)byte1<<8 | (uint32_t)byte2<<16 | (uint32_t)byte3<<24;

		//instruction opcode
		const uint8_t opcode = instruction & 0x7F;
		//instruction fields
		const uint8_t func7 = (instruction >> 25) & 0x7F;
		const uint8_t func3 = (instruction >> 12) & 0x07;	
		const uint8_t rd = (instruction >> 7) & 0x1F;	
		const uint8_t rs1 = (instruction >> 15) & 0x1F;
		const uint8_t rs2 = (instruction >> 20) & 0x1F;	
		const uint8_t uimm = (instruction & (0x1F << 20)) >> 20;
		const uint16_t imm = instruction >> 20;
		const uint32_t imm20 = ((instruction >> 31) << 19) | (((instruction & (0xFF << 12)) >> 12) << 11) 
		| (((instruction & (0x1 << 20)) >> 20) << 10) | ((instruction & (0x3FF << 21)) >> 21);

		switch(opcode){ 
			//R-type
			case 0x33:{
				uint32_t result = 0;
				switch(func3){
					case 0x00:{
						//add
						if(func7 == 0x00){
							result = x[rs1] + x[rs2];
							write_trace_R(output, pc, instruction, x_label, x, "add", result);
						}
						//mul
						else if(func7 == 0x01){
							result = get_31_0((int64_t)(int32_t)x[rs1] * (int64_t)(int32_t)x[rs2]);
							write_trace_R(output, pc, instruction, x_label, x, "mul", result);

						}
						//sub
						else{
							result = x[rs1] - x[rs2];
							write_trace_R(output, pc, instruction, x_label, x, "sub", result);

						}
						break;
					}
					case 0x01:{
						//sll
						if(func7 == 0x00){
							result = x[rs1] << get_4_0(x[rs2]);
							write_trace_R(output, pc, instruction, x_label, x, "sll", result);
						}
						//mulh
						else{
							result = get_63_32((int64_t)(int32_t)x[rs1] * (int64_t)((int32_t)x[rs2]));
							write_trace_R(output, pc, instruction, x_label, x, "mulh", result);
						}
						break;
					}
					case 0x02:{
						//slt
						if(func7 == 0x00){
							result = (int32_t)x[rs1] < (int32_t)x[rs2] ? 1 : 0;
							write_trace_R(output, pc, instruction, x_label, x, "slt", result);
						}
						//mulhsu
						else{
							result = get_63_32((int64_t)(int32_t)x[rs1] * (uint64_t)x[rs2]);
							write_trace_R(output, pc, instruction, x_label, x, "mulhsu", result);
						}
						break;
					}
					case 0x03:{
						//sltu
						if(func7 == 0x00){
							result = x[rs1] < x[rs2] ? 1 : 0;
							write_trace_R(output, pc, instruction, x_label, x, "sltu", result);
						}
						//mulhu
						else{
							result = get_63_32((uint64_t)x[rs1] * (uint64_t)x[rs2]);
							write_trace_R(output, pc, instruction, x_label, x, "mulhu", result);
						}
						break;
					}
					case 0x04:{
						//xor
						if(func7 == 0x00){
							result = x[rs1] ^ x[rs2];
							write_trace_R(output, pc, instruction, x_label, x, "xor", result);
						}
						//div
						else{
							if(x[rs2] == 0){
								result  = 0xFFFFFFFF;
							}
							else if((int32_t)x[rs1] == INT32_MIN && (int32_t)x[rs2] == -1){
								result = 0x80000000;
							}
							else{
								result = (uint32_t)((int32_t)x[rs1] / (int32_t)x[rs2]);
								
							}
							write_trace_R(output, pc, instruction, x_label, x, "div", result);
						}
						break;
					}
					case 0x05:{
						//srl
						if(func7 == 0x00){
							result = x[rs1] >> get_4_0(x[rs2]);
							write_trace_R(output, pc, instruction, x_label, x, "srl", result);
						}
						//divu
						else if(func7 == 0x01){
							if(x[rs2] == 0){
								result  = 0xFFFFFFFF;
							}
							else{
								result = x[rs1] / x[rs2];
							}
							write_trace_R(output, pc, instruction, x_label, x, "divu", result);
						}
						//sra
						else{
							result = (int32_t)x[rs1] >> (int32_t)get_4_0(x[rs2]);
							write_trace_R(output, pc, instruction, x_label, x, "sra", result);
						}
						break;
					}
					case 0x06:{
						//or
						if(func7 == 0x00){
							result = x[rs1] | x[rs2];
							write_trace_R(output, pc, instruction, x_label, x, "or", result);
						}
						//rem
						else{
							if(x[rs2] == 0){
								result = x[rs1];
							}
							else if((int32_t)x[rs1] == INT32_MIN && (int32_t)x[rs2] == -1){
								result = 0;
							}
							else{
								result = (uint32_t)((int32_t)x[rs1] % (int32_t)x[rs2]);
							}
							write_trace_R(output, pc, instruction, x_label, x, "rem", result);
						}
						break;
					}
					case 0x07:{
						//and
						if(func7 == 0x00){
							result = x[rs1] & x[rs2];
							write_trace_R(output, pc, instruction, x_label, x, "and", result);
						}
						//remu
						else{
							if(x[rs2] == 0){
								result = x[rs1];
							}
							else{
								result = x[rs1] % x[rs2];
							}
							write_trace_R(output, pc, instruction, x_label, x, "remu", result);
						}
						break;
					}
					default:{
						fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode); 
						run = 0;
					}
				}
				if(rd != 0){
					x[rd] = result;
				}
				break;
			}

			//I-type
			//load
			case 0x03:{
				const uint32_t imm_I = sign_extension(imm, 12);
				uint32_t result = 0;
				uint32_t value;
				const uint32_t adress = x[rs1] + imm_I;
				switch(func3){
					//lb
					case 0x00:{
						value = mem[adress - OFFSET];
						result = (uint32_t)(int32_t)(int8_t)value;
						write_trace_L(output, pc, instruction, x_label, adress, "lb", result);
						break;
					}
					//lh
					case 0x01:{
						value = ((uint16_t)mem[adress - OFFSET]) | ((uint16_t)mem[adress+1 - OFFSET]<<8);
						result = (uint32_t)(int32_t)(int16_t)value;
						write_trace_L(output, pc, instruction, x_label, adress, "lh", result);
						break;
					}
					//lw
					case 0x02:{
						value = ((uint32_t)mem[adress - OFFSET]) | ((uint32_t)mem[adress+1 - OFFSET]<<8) 
						| ((uint32_t)mem[adress+2 - OFFSET]<<16) | ((uint32_t)mem[adress+3 - OFFSET]<<24);
						result = (uint32_t)(int32_t)value;
						write_trace_L(output, pc, instruction, x_label, adress, "lw", result);
						break;
					}
					//lbu
					case 0x04:{
						value = mem[adress - OFFSET];
						result = value;
						write_trace_L(output, pc, instruction, x_label, adress, "lbu", result);
						break;
					}
					//lhu
					case 0x05:{
						value = ((uint16_t)mem[adress - OFFSET]) | ((uint16_t)mem[adress+1 - OFFSET]<<8);
						result = value;
						write_trace_L(output, pc, instruction, x_label, adress, "lhu", result);
						break;
					}
					default:{
						fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode); 
						run = 0;
					}	
				}
				if(rd != 0){
					x[rd] = result;
				}
				break;
			}
			//opp-im
			case 0x13:{
				const uint32_t imm_I = sign_extension(imm, 12);
				uint32_t result = 0;
				switch(func3){
					//addi
					case 0x0: {
						result = x[rs1]	 + imm_I;
						write_trace_I(output, pc, instruction, x_label, x, "addi", result);
						break;
					}
					//slli
					case 0x01: {
						result = x[rs1] << uimm;
						write_trace_I(output, pc, instruction, x_label, x, "slli", result);
						break;
					}
					//slti
					case 0x02: {
						result = (int32_t)x[rs1] < (int32_t)imm_I ? 1 : 0;
						write_trace_I(output, pc, instruction, x_label, x, "slti", result);
						break;
					}
					//sltiu
					case 0x03: {
						result = x[rs1] < imm_I ? 1 : 0;
						write_trace_I(output, pc, instruction, x_label, x, "sltiu", result);
						break;
					}
					//xori
					case 0x4: {
						result = x[rs1] ^ imm_I;
						write_trace_I(output, pc, instruction, x_label, x, "xori", result);
						break;
					}
					//srli
					case 0x5: {
						//arithmetic
						if(func7 == 0x20){ 
							result = (uint32_t) ((int32_t)x[rs1] >> uimm);
							write_trace_I(output, pc, instruction, x_label, x, "srai", result);
						}
						//logical
						else{
							result = x[rs1] >> uimm;
							write_trace_I(output, pc, instruction, x_label, x, "srli", result);
						}
						break;
					}
					//ori
					case 0x6: {
						result = x[rs1] | imm_I;
						write_trace_I(output, pc, instruction, x_label, x, "ori", result);
						break;
					}
					//andi
					case 0x7: {
						result = x[rs1] & imm_I;
						write_trace_I(output, pc, instruction, x_label, x, "andi", result);
						break;
					}
					default:{
						fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode); 
						run = 0;
					}
				}
				if(rd != 0){
					x[rd] = result;
				}
				break;
			}
			//jalr
			case 0x67:{
				const uint32_t imm_I = sign_extension(imm, 12);
				uint32_t result = 0;
				uint32_t sum_pc;

				if(func3 == 0x00){
					result = pc + 4;
					sum_pc = x[rs1] + imm_I;
					write_trace_JALR(output, pc, instruction, x_label, x[rs1], result);

					if(rd != 0){
						x[rd] = result;
					}
					pc = (sum_pc & ~1) - 4;
				}
				else{
					fprintf(stderr, "Error: Instrucao desconhecida (jalr func3 != 0). Opcode = 0x%02x\n", opcode);
					run = 0;
				}
				break;
			}

			//S-type
			//store
			case 0x23:{
				const uint32_t imm_S = sign_extension((imm & 0xFE0) | rd, 12); 
				const uint32_t adress = x[rs1] + imm_S;
				const uint32_t value = x[rs2];
				switch(func3){
					//sb
					case 0x00:{
						mem[adress - OFFSET] = value & 0xFF;
						write_trace_S(output, pc, instruction, x_label, adress, "sb", value & 0xFF, 1);
						break;
					}
					//sh
					case 0x01:{
						mem[adress - OFFSET] = value & 0xFF;
						mem[adress+1 - OFFSET] = value>>8 & 0xFF;
						write_trace_S(output, pc, instruction, x_label, adress, "sh", value & 0xFFFF, 2);
						break;
					}
					//sw
					case 0x02:{
						mem[adress - OFFSET] = value & 0xFF;
						mem[adress+1 - OFFSET] = value>>8 & 0xFF;
						mem[adress+2 - OFFSET] = value>>16 & 0xFF;
						mem[adress+3 - OFFSET] = value>>24 & 0xFF;
						write_trace_S(output, pc, instruction, x_label, adress, "sw", value, 4);
						break;
					}
					default:{
						fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode); 
						run = 0;
					}
				}
				break;
			}

			//B-type
			//branch
			case 0x63:{
				const uint32_t imm_B = sign_extension(((imm>>11 & 1)<<12) | ((rd & 1)<<11) | (imm & 0x7E0) | (rd&0x1E), 13);
				uint32_t taken;
				uint32_t new_pc;
				switch(func3){
					//beq
					case 0x00:{
						taken = x[rs1] == x[rs2];
						if(taken){
							new_pc = pc + imm_B;
						}
						else{
							new_pc = pc + 4;
						}
						write_trace_B(output, pc, instruction, x_label, x, "beq", taken, new_pc);
						pc = new_pc - 4;
						break;
					}
					//bne
					case 0x01:{
						taken = x[rs1] != x[rs2];
						if(taken){
							new_pc = pc + imm_B;
						}
						else{
							new_pc = pc + 4;
						}
						write_trace_B(output, pc, instruction, x_label, x, "bne", taken, new_pc);
						pc = new_pc - 4;
						break;
					}
					//blt
					case 0x04:{
						taken = (int32_t)x[rs1] < (int32_t)x[rs2];
						if(taken){
							new_pc = pc + imm_B;
						}
						else{
							new_pc = pc + 4;
						}
						write_trace_B(output, pc, instruction, x_label, x, "blt", taken, new_pc);
						pc = new_pc - 4;
						break;
					}
					//bge
					case 0x05:{
						taken = (int32_t)x[rs1] >= (int32_t)x[rs2];
						if(taken){
							new_pc = pc + imm_B;
						}
						else{
							new_pc = pc + 4;
						}
						write_trace_B(output, pc, instruction, x_label, x, "bge", taken, new_pc);
						pc = new_pc - 4;
						break;
					}
					//bltu
					case 0x06:{
						taken = x[rs1] < x[rs2];
						if(taken){
							new_pc = pc + imm_B;
						}
						else{
							new_pc = pc + 4;
						}
						write_trace_B(output, pc, instruction, x_label, x, "bltu", taken, new_pc);
						pc = new_pc - 4;
						break;
					}
					//bgeu
					case 0x07:{
						taken = x[rs1] >= x[rs2];
						if(taken){
							new_pc = pc + imm_B;
						}
						else{
							new_pc = pc + 4;
						}
						write_trace_B(output, pc, instruction, x_label, x, "bgeu", taken, new_pc);
						pc = new_pc - 4;
						break;
					}
					default:{
						fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode); 
						run = 0;
					}
				}
				break;
			}			

			//U-type
			//auipc
			case 0x17:{
				const uint32_t imm_U = instruction & 0xFFFFF000;
				uint32_t result;
				result = pc + imm_U; //rd = pc + imm
				if(rd != 0){
					x[rd] = result;
				}

				char operands[16];
				char result_str[48];
				snprintf(operands, sizeof(operands), "%s,0x%05x", x_label[rd], imm_U>>12);
				snprintf(result_str, sizeof(result_str), "%s=0x%08x+0x%08x=0x%08x", x_label[rd], pc, imm_U, result);
				write_trace(output, pc, "auipc", operands, result_str);
				break;

			}
			//lui
			case 0x37:{
				const uint32_t imm_U = instruction & 0xFFFFF000;
				uint32_t result = imm_U; //rd = imm
				if(rd != 0){
					x[rd] = result;
				}
				char operands[16];
				char result_str[48];
				snprintf(operands, sizeof(operands), "%s,0x%05x", x_label[rd], imm_U>>12);
				snprintf(result_str, sizeof(result_str), "%s=0x%08x", x_label[rd], result);
				write_trace(output, pc, "lui", operands, result_str);	
				break;
			}

			//J-type
			//jal
			case 0x6F:{
				const uint32_t imm_J = sign_extension(imm20, 20) << 1;
				uint32_t result;
				uint32_t new_pc;
				result = pc + 4;
				new_pc = pc + imm_J;
				write_trace_JAL(output, pc, instruction, x_label, new_pc, result);
				pc = new_pc - 4;

				if(rd != 0){
					x[rd] = result;
				}
				break;
			}

			//SYSTEM
			//ebreak
			case 0x73: {
				if(instruction>>20 == 0x001	){
					fprintf(output, "0x%08x:ebreak\n", pc);
					run = 0;
				}
				break;
			}
			default: 
				fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode); 
				run = 0;
		}

		pc+= 4;
	}
	
	fclose(input);
	fclose(output);
	free(mem);
	return 0;
}

static uint32_t sign_extension(uint32_t value, uint8_t bits){
	uint32_t mask = (1UL <<  bits) - 1;
	value = value & mask; 	
	
	uint32_t mask_msb = 1UL << (bits - 1);

	if(value & mask_msb){
		value = value | ~mask;
	}
	return value;
}

static uint32_t get_4_0(uint32_t value){
	return value & 0x1F;
}

static uint32_t get_31_0(int64_t value){
	return (uint32_t)(value & 0xFFFFFFFF);
}

static uint32_t get_63_32(int64_t value){
	return (uint32_t)(value >> 32);
}

//write generic
static void write_trace(FILE *output, uint32_t pc, const char* operation, const char* operands, const char* result){
	fprintf(output, "0x%08x:%-7s%-20s%s\n", pc, operation, operands, result);
}

//write I-type
static int i_type_kind(const char* operation){
	if(!strcmp(operation, "slti") || !strcmp(operation, "sltiu")) return 1;
	if(!strcmp(operation, "slli") || !strcmp(operation, "srli") || !strcmp(operation, "srai")) return 2;
	return 0;
}
static const char* i_type_op(const char* operation){
	if(!strcmp(operation, "addi")) return "+";
	if(!strcmp(operation, "xori")) return "^";
	if(!strcmp(operation, "ori"))  return "|";
	if(!strcmp(operation, "andi")) return "&";
	if(!strcmp(operation, "slli")) return "<<";
	if(!strcmp(operation, "srli")) return ">>";
	return ">>>";
}
static void write_trace_I(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label, const uint32_t* x,
	const char* operation, uint32_t result){
	const uint8_t  rd      = (instruction >> 7)  & 0x1F;
	const uint8_t  rs1     = (instruction >> 15) & 0x1F;
	const uint16_t imm_raw = instruction >> 20;
	const uint8_t  shamt   = (instruction >> 20) & 0x1F;
	const uint32_t imm_I   = sign_extension(imm_raw, 12);
	const uint32_t x_rs1   = x[rs1];
	const int      kind    = i_type_kind(operation);
	char operands[16];
	char result_str[48];

	if(kind == 2){
		snprintf(operands, sizeof(operands), "%s,%s,%u", x_label[rd], x_label[rs1], shamt);
	}
	else{
		snprintf(operands, sizeof(operands), "%s,%s,0x%03x", x_label[rd], x_label[rs1], imm_raw);
	}

	if(kind == 1){
		snprintf(result_str, sizeof(result_str), "%s=(0x%08x<0x%08x)=%u", x_label[rd], x_rs1, imm_I, result);
	}
	else if(kind == 2){
		snprintf(result_str, sizeof(result_str), "%s=0x%08x%s%u=0x%08x", x_label[rd], x_rs1, i_type_op(operation), shamt, result);
	}
	else{
		snprintf(result_str, sizeof(result_str), "%s=0x%08x%s0x%08x=0x%08x", x_label[rd], x_rs1, i_type_op(operation), imm_I, result);
	}

	write_trace(output, pc, operation, operands, result_str);
}

//write r-type
static int r_type_kind(const char* operation){
		if(!strcmp(operation, "slt") || !strcmp(operation, "sltu")) return 1;
		if(!strcmp(operation, "sll") || !strcmp(operation, "srl") || !strcmp(operation, "sra")) return 2;
		return 0;
}	
static const char* r_type_op(const char* operation){
if(!strcmp(operation, "add")) return "+";
if(!strcmp(operation, "sub")) return "-";
if(!strcmp(operation, "xor")) return "^";
if(!strcmp(operation, "or"))  return "|";
if(!strcmp(operation, "and")) return "&";
if(!strcmp(operation, "sll")) return "<<";
if(!strcmp(operation, "srl")) return ">>";
if(!strcmp(operation, "mul") || !strcmp(operation, "mulh")
|| !strcmp(operation, "mulhsu") || !strcmp(operation, "mulhu")) return "*";
if(!strcmp(operation, "div") || !strcmp(operation, "divu")) return "/";
if(!strcmp(operation, "rem") || !strcmp(operation, "remu")) return "%";
return ">>>";                                                 // sra
}
static void write_trace_R(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label, const uint32_t* x,
	const char* operation, uint32_t result){
	const uint8_t  rd     = (instruction >> 7)  & 0x1F;
	const uint8_t  rs1    = (instruction >> 15) & 0x1F;
	const uint8_t  rs2    = (instruction >> 20) & 0x1F;
	const uint32_t x_rs1  = x[rs1];
	const uint32_t x_rs2  = x[rs2];
	const uint8_t  shamt  = x_rs2 & 0x1F;
	const int      kind   = r_type_kind(operation);
	char operands[16];
	char result_str[48];

	snprintf(operands, sizeof(operands), "%s,%s,%s",
			x_label[rd], x_label[rs1], x_label[rs2]);

	if(kind == 1){
		snprintf(result_str, sizeof(result_str), "%s=(0x%08x<0x%08x)=%u",
				x_label[rd], x_rs1, x_rs2, result);
	}
	else if(kind == 2){
		snprintf(result_str, sizeof(result_str), "%s=0x%08x%s%u=0x%08x",
				x_label[rd], x_rs1, r_type_op(operation), shamt, result);
	}
	else{
		snprintf(result_str, sizeof(result_str), "%s=0x%08x%s0x%08x=0x%08x",
				x_label[rd], x_rs1, r_type_op(operation), x_rs2, result);
	}

	write_trace(output, pc, operation, operands, result_str);
}

//load intructions
static void write_trace_L(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label,
	uint32_t addr, const char* operation, uint32_t result){
	const uint8_t  rd      = (instruction >> 7)  & 0x1F;
	const uint8_t  rs1     = (instruction >> 15) & 0x1F;
	const uint16_t imm_raw = instruction >> 20;
	char operands[16];
	char result_str[48];

	snprintf(operands, sizeof(operands), "%s,0x%03x(%s)",
			x_label[rd], imm_raw, x_label[rs1]);
	snprintf(result_str, sizeof(result_str), "%s=mem[0x%08x]=0x%08x",
			x_label[rd], addr, result);

	write_trace(output, pc, operation, operands, result_str);
}

//store instructions
static void write_trace_S(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label,
	uint32_t addr, const char* operation, uint32_t value, int width){
	const uint8_t  rs2     = (instruction >> 20) & 0x1F;
	const uint8_t  rs1     = (instruction >> 15) & 0x1F;
	const uint16_t imm_raw = ((instruction >> 20) & 0xFE0)
							| ((instruction >> 7)  & 0x01F);
	char operands[16];
	char result_str[48];

	snprintf(operands, sizeof(operands), "%s,0x%03x(%s)",
			x_label[rs2], imm_raw, x_label[rs1]);

	if(width == 1){
		snprintf(result_str, sizeof(result_str), "mem[0x%08x]=0x%02x", addr, value);
	}
	else if(width == 2){
		snprintf(result_str, sizeof(result_str), "mem[0x%08x]=0x%04x", addr, value);
	}
	else{
		snprintf(result_str, sizeof(result_str), "mem[0x%08x]=0x%08x", addr, value);
	}

	write_trace(output, pc, operation, operands, result_str);
}

//write B-type
static const char* b_type_op(const char* operation){
	if(!strcmp(operation, "beq")) return "==";
	if(!strcmp(operation, "bne")) return "!=";
	if(!strcmp(operation, "blt") || !strcmp(operation, "bltu")) return "<";
	return ">=";                  // bge, bgeu
}
static void write_trace_B(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label, const uint32_t* x,
	const char* operation, uint32_t taken, uint32_t new_pc){
	const uint8_t  rs1    = (instruction >> 15) & 0x1F;
	const uint8_t  rs2    = (instruction >> 20) & 0x1F;
	const uint16_t disp   = ((instruction >> 31) & 1) << 11
							| ((instruction >> 7)  & 1) << 10
							| ((instruction >> 25) & 0x3F) << 4
							| ((instruction >> 8)  & 0xF);
	char operands[16];
	char result_str[48];

	snprintf(operands, sizeof(operands), "%s,%s,0x%03x",
			x_label[rs1], x_label[rs2], disp);
	snprintf(result_str, sizeof(result_str), "(0x%08x%s0x%08x)=%u->pc=0x%08x",
			x[rs1], b_type_op(operation), x[rs2], taken, new_pc);

	write_trace(output, pc, operation, operands, result_str);
}

//write jal
static void write_trace_JAL(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label,
	uint32_t new_pc, uint32_t rd_val){
	const uint8_t  rd   = (instruction >> 7) & 0x1F;
	const uint32_t disp = ((instruction >> 31) & 1) << 19
						| ((instruction >> 12) & 0xFF) << 11
						| ((instruction >> 20) & 1) << 10
						| ((instruction >> 21) & 0x3FF);
	char operands[16];
	char result_str[48];

	snprintf(operands, sizeof(operands), "%s,0x%05x", x_label[rd], disp);
	snprintf(result_str, sizeof(result_str), "pc=0x%08x,%s=0x%08x",
			new_pc, x_label[rd], rd_val);

	write_trace(output, pc, "jal", operands, result_str);
}

//write jalr
static void write_trace_JALR(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label, uint32_t base_pc, uint32_t rd_val){
	const uint8_t  rd      = (instruction >> 7)  & 0x1F;
	const uint8_t  rs1     = (instruction >> 15) & 0x1F;
	const uint16_t imm_raw = instruction >> 20;
	const uint32_t imm_I   = sign_extension(imm_raw, 12);
	char operands[16];
	char result_str[48];

	snprintf(operands, sizeof(operands), "%s,%s,0x%03x",
			x_label[rd], x_label[rs1], imm_raw);
	snprintf(result_str, sizeof(result_str), "pc=0x%08x+0x%08x,%s=0x%08x",
			base_pc, imm_I, x_label[rd], rd_val);

	write_trace(output, pc, "jalr", operands, result_str);
}
