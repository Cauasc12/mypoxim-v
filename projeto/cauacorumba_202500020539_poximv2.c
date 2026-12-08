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

static uint32_t csr_index(uint32_t adress);

static uint32_t raise_trap(FILE *output, uint32_t csr_values[7], uint32_t epc, uint32_t cause, uint32_t tval);

static uint32_t mem_acess_validation(uint32_t adress, uint32_t size);

static uint32_t clint_acess_validation(uint32_t adress, uint32_t size);

static uint32_t plic_acess_validation(uint32_t adress, uint32_t size);

static uint32_t uart_acess_validation(uint32_t adress, uint32_t size);

//#IA
//#GPT-6.1-SOL["Ajuste a interrupcao de transmissao da UART no simulador: separe a indicacao de THR vazio no IIR da requisicao enviada ao PLIC, limpe o IIR na leitura, sinalize o IIR ao habilitar a interrupcao no IER, ignore escritas no registrador de pendencia do PLIC e so ative o MEIP enquanto a requisicao da UART estiver ativa, mantendo os traces oficiais identicos."]
static uint32_t mem_read(uint8_t *mem, uint32_t adress, uint32_t size, uint32_t *value, uint32_t *msip, uint64_t *mtime, uint64_t *mtimecmp, FILE *uart_rx, int *uart_next_rx, uint8_t *uart_ier, uint8_t *uart_iir_tx_pending, uint32_t *plic_priority, uint32_t *plic_pending, uint32_t *plic_enable, uint32_t *plic_threshold, uint32_t *plic_in_service, uint8_t *uart_tx_irq_asserted);

static uint32_t mem_write(uint8_t *mem, uint32_t adress, uint32_t size, uint32_t value, uint32_t *msip, uint64_t *mtime, uint64_t *mtimecmp, FILE *uart_tx, uint8_t *uart_ier, uint8_t *uart_tx_int_pending, uint8_t *uart_iir_tx_pending, uint32_t *plic_priority, uint32_t *plic_enable, uint32_t *plic_threshold, uint32_t *plic_in_service);

static void update_mip(uint32_t *mip, uint32_t msip, uint64_t mtime, uint64_t mtimecmp, uint32_t *plic_priority, uint32_t *plic_pending, uint32_t *plic_enable, uint32_t *plic_threshold, uint32_t *plic_in_service, uint8_t uart_tx_irq_asserted);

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

//#IA
//#GPT-6SOL["Seguindo os helpers de trace existentes e o formato de OUTPUT, crie o trace das seis instrucoes CSR, incluindo nomes de registradores e CSRs, imediato de cinco bits, valor antigo, operando fonte e resultado, e registre a chamada antes do writeback."]
static void write_trace_CSR(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label, const char* const* csr_label, uint32_t csr,
	uint32_t old_csr, uint32_t source, uint32_t new_csr);

int main(int argc, char* argv[]) {

	if(argc != 5){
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
	FILE* uart_rx = fopen(argv[3], "r");
	if(uart_rx == NULL){
		fprintf(stderr, "Error: Received a NULL pointer in output data.\n");
		fclose(input);
		fclose(output);
		return 1;
	}

	FILE* uart_tx = fopen(argv[4], "w");
	if(uart_tx == NULL){
		fprintf(stderr, "Error: Received a NULL pointer in output data.\n");
		fclose(input);
		fclose(output);
		fclose(uart_rx);
		return 1;
	}
	
	//memory alocation
	uint8_t* mem = (uint8_t*)(calloc(MEM_SIZE, 1));
	if(mem == NULL){
		fprintf(stderr, "Error: Failed to allocate memory.\n");
		return 1;
	}
	
	//creating 32 registers initialized with zero and labels
	uint32_t x[32] = {0};
	const char* x_label[32] = {
	"zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", 
	"s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5", 
	"a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7", 
	"s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};
	
	//creating 7 csr initialized with zero and labels
	uint32_t csr_values[7] = {0};
	csr_values[6] = 0x00000080;
	const char* csr_label[7] = {
		"mstatus", "mie", "mtvec", "mepc",
		"mcause", "mtval", "mip"
	};

	//CLINT variables
	uint32_t msip = 0;
	uint64_t mtime = 0;
	uint64_t mtimecmp = 0;

	//UART variables
	int uart_next_rx = fgetc(uart_rx);
	uint8_t uart_ier = 0;
	uint8_t uart_tx_int_pending = 0;
	uint8_t uart_iir_tx_pending = 0;
	uint8_t uart_tx_irq_asserted = 0;

	//PLIC variables
	uint32_t plic_priority = 0;
	uint32_t plic_pending = 0;
	uint32_t plic_enable = 0;
	uint32_t plic_threshold = 0;
	uint32_t plic_in_service = 0;

	//creating pc register
	uint32_t pc = OFFSET;
	
	//.hex parser
	char buffer[256];
	uint32_t adress = 0;
	char* token;
	uint8_t byte;
	
	while(fgets(buffer, sizeof(buffer), input)){
		buffer[strcspn(buffer, "\n")] = '\0';

		if(buffer[0] == '@'){
			adress = strtol(buffer+1, NULL, 16);
			continue;
		}
		
		token = strtok(buffer, " ");
		while(token != NULL){
			byte = strtol(token, NULL, 16);
			

			if(!mem_acess_validation(adress, 1) || !mem_write(mem, adress, 1, byte, &msip, &mtime, &mtimecmp, uart_tx, &uart_ier, &uart_tx_int_pending, &uart_iir_tx_pending, &plic_priority, &plic_enable, &plic_threshold, &plic_in_service)){
    			fprintf(stderr, "Error: Memory access out of bounds.\n");
				fclose(input);
				fclose(output);
				free(mem);
				return 1;
			}

			adress++;
			token = strtok(NULL, " ");
		}
	}
	
	//run loop
	int run = 1;
	while (run){
		
		//delivering the uart request for plic
		if(uart_tx_int_pending){
			plic_pending = plic_pending | 1UL << 10;
			uart_tx_irq_asserted = 1;
			uart_tx_int_pending = 0;
		}

		//updating mip
		update_mip(&csr_values[6], msip, mtime, mtimecmp, &plic_priority, &plic_pending, &plic_enable, &plic_threshold, &plic_in_service, uart_tx_irq_asserted);

		//mie masks
		const uint32_t mie_mask = 1Ul << 3;
		const uint32_t msie_mask = 1UL << 3;
		const uint32_t mtie_mask = 1UL << 7;
		const uint32_t meie_mask = 1UL << 11;
		
		if(csr_values[0] & mie_mask){
			uint32_t enable_pending = csr_values[1] & csr_values[6];

			if(enable_pending & meie_mask){
				pc = raise_trap(output, csr_values, pc, 0x8000000bUL, 0) + 4;
				continue;
			}

			if(enable_pending & msie_mask){
				pc = raise_trap(output, csr_values, pc, 0x80000003UL, 0) + 4;
				continue;
			}

			if(enable_pending & mtie_mask){
				pc = raise_trap(output, csr_values, pc, 0x80000007UL, 0) + 4;
				continue;
			}
		}

		//reading instruction from memory
		uint32_t instruction = 0;
		
		if(!mem_acess_validation(pc, 4) || !mem_read(mem, pc, 4, &instruction, &msip, &mtime, &mtimecmp, uart_rx, &uart_next_rx, &uart_ier, &uart_iir_tx_pending, &plic_priority, &plic_pending, &plic_enable, &plic_threshold, &plic_in_service, &uart_tx_irq_asserted)){	
			pc = raise_trap(output, csr_values, pc, 1, 0) + 4;
			continue;
		}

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

		const uint8_t zimm = (instruction >> 15) & 0x1F;
		const uint16_t csr_adress = (instruction >> 20) & 0x0FFF;

		const uint32_t csr_mstatus = 0;
		const uint32_t csr_mepc = 3;

		const uint32_t mpie = 1UL << 7;
		const uint32_t mpp = 3UL << 11;

		int ilegal = 0;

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
						else if(func7 == 0x20){
							result = x[rs1] - x[rs2];
							write_trace_R(output, pc, instruction, x_label, x, "sub", result);

						}
						else{
							ilegal = 1;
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
						else if(func7 == 0x01){
							result = get_63_32((int64_t)(int32_t)x[rs1] * (int64_t)((int32_t)x[rs2]));
							write_trace_R(output, pc, instruction, x_label, x, "mulh", result);
						}
						else{
							ilegal = 1;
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
						else if(func7 == 0x01){
							result = get_63_32((int64_t)(int32_t)x[rs1] * (uint64_t)x[rs2]);
							write_trace_R(output, pc, instruction, x_label, x, "mulhsu", result);
						}
						else{
							ilegal = 1;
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
						else if(func7 == 0x01){
							result = get_63_32((uint64_t)x[rs1] * (uint64_t)x[rs2]);
							write_trace_R(output, pc, instruction, x_label, x, "mulhu", result);
						}
						else{
							ilegal = 1;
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
						else if(func7 == 0x01){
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
						else{
							ilegal = 1;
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
						else if(func7 == 0x20){
							result = (int32_t)x[rs1] >> (int32_t)get_4_0(x[rs2]);
							write_trace_R(output, pc, instruction, x_label, x, "sra", result);
						}
						else{
							ilegal = 1;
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
						else if (func7 == 0x01){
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
						else{
							ilegal = 1;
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
						else if(func7 == 0x01){
							if(x[rs2] == 0){
								result = x[rs1];
							}
							else{
								result = x[rs1] % x[rs2];
							}
							write_trace_R(output, pc, instruction, x_label, x, "remu", result);
						}
						else{
							ilegal = 1;
						}
						break;
					}
					default:{
						 
						ilegal = 1;
						break;
					}
				}
				if(!ilegal && rd != 0){
					x[rd] = result;
				}
				break;
			}

			//I-type
			//load
			case 0x03:{
				const uint32_t imm_I = sign_extension(imm, 12);
				uint32_t result = 0;
				uint32_t value = 0;
				uint32_t size = 0;
				const char *operation = NULL;
				const uint32_t adress = x[rs1] + imm_I;

				switch(func3){
					case 0x00: size = 1; operation = "lb";  break;
					case 0x01: size = 2; operation = "lh";  break;
					case 0x02: size = 4; operation = "lw";  break;
					case 0x04: size = 1; operation = "lbu"; break;
					case 0x05: size = 2; operation = "lhu"; break;
					default: ilegal = 1; break;
				}

				if(ilegal){
					break;
				}

				if(!mem_read(mem, adress, size, &value, &msip, &mtime, &mtimecmp, uart_rx, &uart_next_rx, &uart_ier, &uart_iir_tx_pending, &plic_priority, &plic_pending, &plic_enable, &plic_threshold, &plic_in_service, &uart_tx_irq_asserted)){
					pc = raise_trap(output, csr_values, pc, 5, adress);
					break;
				}

				switch(func3){
					case 0x00: result = (uint32_t)(int32_t)(int8_t)value; break;
					case 0x01: result = (uint32_t)(int32_t)(int16_t)value; break;
					default: result = value; break;
				}

				write_trace_L(output, pc, instruction, x_label, adress, operation, result);
					
				if(!ilegal && rd != 0){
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
						if(func7 != 0x00){
							ilegal = 1;
							break;
						}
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
						else if(func7 == 0x00){
							result = x[rs1] >> uimm;
							write_trace_I(output, pc, instruction, x_label, x, "srli", result);
						}
						else{
							ilegal = 1;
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
						 
						ilegal = 1;
						break;
					}
				}
				if(!ilegal && rd != 0){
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
					
					ilegal = 1;
				}
				break;
			}

			//S-type
			//store
			case 0x23:{
				const uint32_t imm_S = sign_extension((imm & 0xFE0) | rd, 12); 
				const uint32_t adress = x[rs1] + imm_S;
				const uint32_t value = x[rs2];
				const char  *operation;
				uint32_t size;

				switch(func3){
					case 0x00: size = 1; operation = "sb"; break;
					case 0x01: size = 2; operation = "sh"; break;
					case 0x02: size = 4; operation = "sw"; break;
					default: ilegal = 1; break;
				}
				
				if(ilegal){
					break;
				}

				if(!mem_write(mem, adress, size, value, &msip, &mtime, &mtimecmp, uart_tx, &uart_ier, &uart_tx_int_pending, &uart_iir_tx_pending, &plic_priority, &plic_enable, &plic_threshold, &plic_in_service)){
					pc = raise_trap(output, csr_values, pc, 7, adress);
					break;
				}
				
				uint32_t trace_value = value;
				if(size == 1){
					trace_value = trace_value & 0xFF;
				}
				else if(size == 2){
					trace_value = trace_value & 0xFFFF;
				}

				write_trace_S(output, pc, instruction, x_label, adress, operation, trace_value, size);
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
						 
						ilegal = 1;
						break;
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
			case 0x73: {
				//ebrak
				if (instruction == 0x00100073u){
					fprintf(output, "0x%08x:ebreak\n", pc);
					run = 0;
					break;
				}
				//ecall
				if(instruction == 0x00000073){
					fprintf(output, "0x%08x:ecall\n", pc);
					pc = raise_trap(output, csr_values, pc, 0x0000000b, 0);
					break;
				}
				//mret
				if(instruction == 0x30200073){
					uint32_t return_pc = csr_values[csr_mepc];
					uint32_t status = csr_values[csr_mstatus];

					if (status & mpie) {
						status = status | mie_mask;
					} else {
						status = status & ~mie_mask;
					}
					status = status | mpie;
					status = status & ~mpp;
					csr_values[csr_mstatus] = status;

					char result_str[32];
					snprintf(result_str, sizeof(result_str), "pc=0x%08x", return_pc);
					write_trace(output, pc, "mret", "", result_str);
					
					pc = return_pc - 4;
					break;
				}

				uint32_t csr = csr_index(csr_adress);
				if (csr >= 7) {
					
					ilegal = 1;
					break;
				}
				uint32_t result = 0;
				uint32_t csr_imm = sign_extension(zimm, 8);
				uint32_t csr_source = (func3 & 0x04) ? csr_imm : x[rs1];
				//ebreak
				switch(func3){
					//csrrw
					case 0x01:{
						result = csr_values[csr];
						csr_values[csr] = x[rs1];
						break;
					}
					//csrrs
					case 0x02:
						if(rs1 == 0){
							result = csr_values[csr];
							break;
						}
						result = csr_values[csr];
						csr_values[csr] = csr_values[csr] | x[rs1];
						break;
					//csrrc
					case 0x03:{
						if(rs1 == 0){
							result = csr_values[csr];
							break;
						}
						result = csr_values[csr];
						csr_values[csr] = csr_values[csr] & ~x[rs1];
						break;
					}
					//csrrwi
					case 0x05:{
						result = csr_values[csr];
						csr_values[csr] = csr_imm;
						break;
					}
					//csrrsi
					case 0x06:{
						if(csr_imm == 0){
							result = csr_values[csr];
							break;
						}
						result = csr_values[csr];
						csr_values[csr] = csr_values[csr] | csr_imm;
						break;
					}
					//csrrci
					case 0x07:{
						if(csr_imm == 0){
							result = csr_values[csr];
							break;
						}
						result = csr_values[csr];
						csr_values[csr] = csr_values[csr] & ~csr_imm;
						break;
					}
					default:{
						 
						ilegal = 1;
						break;
					}
				}
				if(!ilegal){
					write_trace_CSR(output, pc, instruction, x_label, csr_label,
						csr, result, csr_source, csr_values[csr]);
				}
				if(!ilegal && rd != 0){
						x[rd] = result;
					}
				break;
			}
			default: 
				 
				ilegal = 1;
		}
		
		if(ilegal){
			pc = raise_trap(output, csr_values, pc, 2, instruction);
		}

		pc+= 4;
		mtime++;
	}
	
	fclose(input);
	fclose(output);
	fclose(uart_rx);
	fclose(uart_tx);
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

static uint32_t csr_index(uint32_t adress){
	switch(adress){
		case 0x300:
			return 0;
		case 0x304:
			return 1;
		case 0x305:
			return 2;
		case 0x341:
			return 3;
		case 0x342:
			return 4;
		case 0x343:
			return 5;
		case 0x344:
			return 6;
		default:
			return 7;
	}
}

static uint32_t raise_trap(FILE *output, uint32_t csr_values[7], uint32_t epc, uint32_t cause, uint32_t tval){

	uint32_t mie = 1UL << 3;
	uint32_t mpie = 1UL << 7;

	uint32_t mstatus = csr_values[0];
	if(mstatus & mie){
		mstatus = mstatus | mpie;
	}
	else{
		mstatus = mstatus & ~mpie;
	}
	mstatus = mstatus & ~mie;
	mstatus = mstatus | 3UL << 11; //mpp

	csr_values[0] = mstatus;
	csr_values[3] = epc;
	csr_values[4] = cause;
	csr_values[5] = tval;

	uint32_t mtvec = csr_values[2];
	uint32_t base  = mtvec & ~3UL;
	uint32_t mode = mtvec & 3UL;
	uint32_t destination = base;
	uint32_t cause_code = cause & 0x7FFFFFFFUL;
	uint32_t interrupt_bit = cause & 0x80000000UL;

	if((interrupt_bit) && mode == 1){
		destination = base + 4 * cause_code;
	}
	
	const char *type = "unknown";
	const char *event = "unknown";
	if (interrupt_bit) {
		type = "interrupt";
		switch (cause_code) {
			case 3:  event = "software"; break;
			case 7:  event = "timer"; break;
			case 11: event = "external"; break;
		}
	} 
	else {
		type = "exception";
		switch (cause_code) {
			case 1:  event = "instruction_fault"; break;
			case 2:  event = "illegal_instruction"; break;
			case 5:  event = "load_fault"; break;
			case 7:  event = "store_fault"; break;
			case 11: event = "environment_call"; break;
		}
	}

	fprintf(output,">%s:%-27scause=0x%08x,epc=0x%08x,tval=0x%08x\n",type, event, cause, epc, tval);

	return destination - 4;
}

static uint32_t mem_acess_validation(uint32_t adress, uint32_t size){
	if(size != 1 && size != 2 && size != 4){
		return 0;
	}
	if(adress < OFFSET){
		return 0;
	}
	return adress - OFFSET <= MEM_SIZE - size;
}

static uint32_t clint_acess_validation(uint32_t adress, uint32_t size){
	//MSIP
	if (adress == 0x02000000 && size == 4)
        return 1;

	//mtimecmp
    if ((adress == 0x02004000 || adress == 0x02004004) && size == 4)
        return 1;

	//mtime
    if ((adress == 0x0200bff8 || adress == 0x0200bffc) && size == 4)
        return 1;

    return 0;
}

static uint32_t plic_acess_validation(uint32_t adress, uint32_t size){
	if (size != 4)
        return 0;

    if (adress == 0x0c000028 ||  // prioridade da fonte 10 (UART)
        adress == 0x0c001000 ||  // pending
        adress == 0x0c002000 ||  // enable
        adress == 0x0c200000 ||  // threshold
        adress == 0x0c200004)    // claim/complete
        return 1;

    return 0;
}

static uint32_t uart_acess_validation(uint32_t adress, uint32_t size){
	
	if (size == 1 && (adress == 0x10000000 || adress == 0x10000001 || adress == 0x10000002 || adress == 0x10000005)){		
        return 1;
	}

    return 0;
}

static uint32_t mem_read(uint8_t *mem, uint32_t adress, uint32_t size, uint32_t *value, 
						uint32_t *msip, uint64_t *mtime, uint64_t *mtimecmp, 
						FILE *uart_rx, int *uart_next_rx, uint8_t *uart_ier, uint8_t *uart_iir_tx_pending, uint32_t *plic_priority, 
						uint32_t *plic_pending, uint32_t *plic_enable, uint32_t *plic_threshold, uint32_t *plic_in_service, uint8_t *uart_tx_irq_asserted){
	
	if(mem_acess_validation(adress, size)){
	*value = 0;
	for (uint8_t i = 0; i < size; i++){
		*value = (uint32_t) *value | (uint32_t)mem[adress+i - OFFSET]<< (i*8);
	}
	return 1;
	}

	if(clint_acess_validation(adress, size)){
		switch ((adress)){
		case 0x02000000: *value = *msip; break;
		case 0x02004000: *value = (uint32_t)*mtimecmp; break;
        case 0x02004004: *value = (uint32_t)(*mtimecmp >> 32); break;
        case 0x0200bff8: *value = (uint32_t)*mtime; break;
        case 0x0200bffc: *value = (uint32_t)(*mtime >> 32); break;
		}
		return 1;
	}

	if(uart_acess_validation(adress, size)){
		*value = 0;
		switch(adress){
			//RBR
			case 0x10000000: {
				if(*uart_next_rx != EOF){
					*value = (uint8_t) *uart_next_rx;
					*uart_next_rx = fgetc(uart_rx);
				}
				return 1;
			}
			//IER
			case 0x10000001: 
				*value = *uart_ier; 
				return 1;
			//IIR
			case 0x10000002:{
				*value = *uart_iir_tx_pending ? 0x02 : 0x01;
				*uart_iir_tx_pending = 0;
				return 1;
			}
			//LSRR
			case 0x10000005: 
				*value = 0x60 | (*uart_next_rx != EOF); 
				return 1;
		}
		return 0;
	}

	if(plic_acess_validation(adress, size)){
		*value = 0;
		switch(adress){
			//priority
			case 0x0c000028:
				*value = *plic_priority;
				return 1;
			//pending
			case 0x0c001000:
				*value = *plic_pending;
				return 1;
			//enable
			case 0x0c002000:
				*value = *plic_enable;
				return 1;
			//threshold
			case 0x0c200000:
				*value  = *plic_threshold;
				return 1;
			//claim
			case 0x0c200004:{
				const uint32_t uart_mask = 1UL << 10;
				
				if((*plic_pending & uart_mask) && (*plic_enable & uart_mask)
					&& (*plic_priority > *plic_threshold) && !*plic_in_service){
					
					*value = 10;
					*plic_pending = *plic_pending & ~uart_mask;
					*uart_tx_irq_asserted = 0;
					*plic_in_service = 1;
				}
				return 1;
			}
			return 0;
		}
		return 0;
	}

	return 0;
}

static uint32_t mem_write(uint8_t *mem, uint32_t adress, uint32_t size, uint32_t value,
						uint32_t *msip, uint64_t *mtime, uint64_t *mtimecmp, 
						FILE *uart_tx, uint8_t *uart_ier, uint8_t *uart_tx_int_pending, uint8_t *uart_iir_tx_pending, 
						uint32_t *plic_priority, uint32_t *plic_enable, uint32_t *plic_threshold, uint32_t *plic_in_service){
	
	if(mem_acess_validation(adress, size)){
		for(uint8_t i = 0; i < size; i++){
			mem[adress+i - OFFSET] = value>>(i*8) & 0xFF;
		}
		return 1;
	}

	if(clint_acess_validation(adress, size)){
		switch(adress){
			case 0x02000000:
				*msip = value & 1;
				break;
			case 0x02004000:
				*mtimecmp = (*mtimecmp & 0xFFFFFFFF00000000ULL) | value;
				break;
			case 0x02004004:
				*mtimecmp = (*mtimecmp & 0x00000000FFFFFFFFULL) | ((uint64_t)value << 32);
				break;
			case 0x0200bff8:
				*mtime = (*mtime & 0xFFFFFFFF00000000ULL) | value;
				break;
			case 0x0200bffc:
				*mtime = (*mtime & 0x00000000FFFFFFFFULL) | ((uint64_t)value << 32);
				break;		
		}
		return 1;
	}

	if(uart_acess_validation(adress, size)){
		switch(adress){
			case 0x10000000: 
				value = value & 0xFF;
				if(fputc(value, uart_tx) == EOF){
					return 0;
				}
				if(*uart_ier & 0x02){
					*uart_tx_int_pending = 1;
					*uart_iir_tx_pending = 1;
				}
				return 1;
			case 0x10000001:
				if((value & 0x02) && !(*uart_ier & 0x02)){
					*uart_iir_tx_pending = 1;
				}
				if(!(value & 0x02)){
					*uart_iir_tx_pending = 0;
				}
				*uart_ier = value & 0xFF;
				return 1;
		}
		return 0;
	}

	if(plic_acess_validation(adress, size)){
		switch(adress){
			//priority
			case 0x0c000028:
				*plic_priority = value;
				return 1;
			//pending
			case 0x0c001000:
				return 1;
			//enable
			case 0x0c002000:
				*plic_enable = value;
				return 1;
			//threshold
			case 0x0c200000:
				*plic_threshold = value;
				return 1;
			//complete
			case 0x0c200004:{
				if(value == 10 && *plic_in_service){
					*plic_in_service = 0;
				}
				return 1;
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

static void update_mip(uint32_t *mip, uint32_t msip, uint64_t mtime, uint64_t mtimecmp,uint32_t *plic_priority, 
						uint32_t *plic_pending, uint32_t *plic_enable, uint32_t *plic_threshold, uint32_t *plic_in_service, uint8_t uart_tx_irq_asserted){
	const uint32_t msip_mask = 1UL << 3;
	const uint32_t mtip_mask = 1UL << 7;
	const uint32_t meip_mask = 1UL << 11;
	const uint32_t uart_mask = 1UL << 10;

	*mip = *mip & ~(msip_mask | mtip_mask | meip_mask);
	
	if(uart_tx_irq_asserted && (*plic_pending & uart_mask) && (*plic_enable & uart_mask) && !*plic_in_service && (*plic_priority > *plic_threshold)){
		*mip = *mip | meip_mask;
	}
	
	if(msip & 1){
		*mip = *mip | msip_mask;
	}

	if(mtime >= mtimecmp){
		*mip = *mip | mtip_mask;
	}

}

//generic write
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

//write CSR instructions
static void write_trace_CSR(FILE *output, uint32_t pc, uint32_t instruction,
	const char* const* x_label, const char* const* csr_label, uint32_t csr,
	uint32_t old_csr, uint32_t source, uint32_t new_csr){
	const uint8_t rd = (instruction >> 7) & 0x1F;
	const uint8_t func3 = (instruction >> 12) & 0x07;
	const uint8_t rs1 = (instruction >> 15) & 0x1F;
	const char* operation;
	const char* source_label = x_label[rs1];
	char immediate_label[8];
	char operands[32];
	char result_str[128];

	if(func3 & 0x04){
		snprintf(immediate_label, sizeof(immediate_label), "%u", rs1);
		source_label = immediate_label;
	}

	switch(func3){
		case 0x01: operation = "csrrw"; break;
		case 0x02: operation = "csrrs"; break;
		case 0x03: operation = "csrrc"; break;
		case 0x05: operation = "csrrwi"; break;
		case 0x06: operation = "csrrsi"; break;
		case 0x07: operation = "csrrci"; break;
		default: return;
	}

	snprintf(operands, sizeof(operands), "%s,%s,%s",
		x_label[rd], csr_label[csr], source_label);

	if(func3 == 0x01 || func3 == 0x05){
		snprintf(result_str, sizeof(result_str), "%s=%s=0x%08x,%s=%s=0x%08x",
			x_label[rd], csr_label[csr], old_csr,
			csr_label[csr], source_label, new_csr);
	}
	else if(func3 == 0x02 || func3 == 0x06){
		snprintf(result_str, sizeof(result_str), "%s=%s=0x%08x,%s|=%s=0x%08x|0x%08x=0x%08x",
			x_label[rd], csr_label[csr], old_csr,
			csr_label[csr], source_label, old_csr, source, new_csr);
	}
	else{
		snprintf(result_str, sizeof(result_str), "%s=%s=0x%08x,%s&~=%s=0x%08x&~0x%08x=0x%08x",
			x_label[rd], csr_label[csr], old_csr,
			csr_label[csr], source_label, old_csr, source, new_csr);
	}

	write_trace(output, pc, operation, operands, result_str);
}
