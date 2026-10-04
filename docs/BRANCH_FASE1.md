# Branch Fase 1 - Conclusao: Infraestrutura Basica do Simulador

## Visao Geral

A Fase 1 foi concluida. O simulador carrega um arquivo `.hex` na memoria,
le instrucoes da memoria (fetch), extrai os campos da instrucao e termina
a execucao corretamente quando encontra a instrucao `ebreak`.

**Nao implementado nesta fase:** decodificacao de instrucoes, formatacao
de trace, execucao de operacoes. A saida (arquivo `output`) e aberta,
mas ainda nao recebe traces.

---

## 1. Arquivo de Origem

**Nome:** `c_programs/main.c` (arquivo unico)

**Includes utilizados:**
- `<stdio.h>` — fopen(), fclose(), fgets(), fprintf()
- `<stdint.h>` — tipos de largura fixa (uint8_t, uint32_t, etc.)
- `<stdlib.h>` — malloc(), free(), strtol()
- `<string.h>` — strtok(), strcspn()

**Compilacao (a partir da raiz do projeto):**
```bash
gcc -Wall -O3 c_programs/main.c -o simulador
```

---

## 2. Constantes e Tipos

### 2.1 Constantes

Usado `#define` (avaliado em tempo de compilacao, funciona em qualqu
contexto):

```c
#define OFFSET 0x80000000UL
#define MEM_SIZE (32 * 1024)
```

- `OFFSET` com sufixo `UL` para garantir tipo unsigned na comparaco com
  `uint32_t`
- `MEM_SIZE` = 32768 bytes (32 KiB)

### 2.2 Memoria

Array dinamico `uint8_t*` alocado com `malloc()`, com verificacao de NULL.
O indice e sempre `endereco - OFFSET`:

```
endereco_logico = 0x80000004
indice_array    = 0x80000004 - 0x80000000 = 4
```

### 2.3 Registradores

- `uint32_t x[32]` — 32 registradores, todos inicializados em zero
- `const char* x_label[32]` — labels ABI (zero, ra, sp, ..., t6) para
  impressao futura no trace
- A protecao de `x[0]` (zero) contra escritas fica para as Branches 2-6
  (execucao); nesta fase o array so e declarado

---

## 3. Funcao sign_extension

Funcao generica para estender valores de N bits para 32 bits preservando
o sinal:

```c
uint32_t sign_extension(uint32_t value, uint8_t bits){
	uint32_t mask = (1UL <<  bits) - 1;    // mascara de limpeza (bits bits)
	value = value & mask;                  // descarta bits acima de 'bits'

	uint32_t mask_msb = 1UL << (bits - 1); // mascara do bit de sinal

	if(value & mask_msb){                  // bit de sinal setado?
		value = value | ~mask;             // preenche bits altos com 1
	}
	return value;
}
```

**Por que `bits - 1`:** os bits comecam em 0, entao o ultimo bit de um
valor de N bits esta na posicao N-1.

**Exemplos:**
- `sign_extension(0xF60, 12)` = `0xFFFFF_F60` (negativo)
- `sign_extension(0x004, 12)` = `0x00000_004` (positivo)

---

## 4. Estrutura do main

```
1. Validar argc (== 3)
2. Abrir arquivo de entrada (argv[1], "r") e saida (argv[2], "w"),
   ambos com verificacao de NULL
3. Alocar 32 KiB de memoria com verificacao de NULL
4. Inicializar registradores (32 x 0) e PC = OFFSET
5. Carregar .hex na memoria (parser)
6. Loop de execucao (fetch + deteccao de ebreak + pc += 4)
7. Fechar arquivos, liberar memoria, retornar 0
```

---

## 5. Parser do Arquivo .hex

### 5.1 Formato suportado

```
@80000000                          <- directiva de endereco
6F 00 00 0A 6F 00 40 08           <- bytes hex separados por espaco
...
@800000C0                          <- nova directiva reposiciona ponteiro
00 00 00 00 01 00 00 00
```

### 5.2 Implementacao

- Leitura linha a linha com `fgets(buffer, 256, input)` (o proprio
  retorno NULL indica fim do arquivo)
- Remove o `\n` com `buffer[strcspn(buffer, "\n")] = '\0'`
- Linha que comeca com `@`: endereco = `strtol(buffer + 1, NULL, 16)`
  e `continue` pulando para a proxima linha
- Linha de bytes: `strtok(buffer, " ")` pegando cada token, convertido
  com `strtol(token, NULL, 16)` e escrito em `mem[indice]`
- Chamadas seguintes do `strtok` passam `NULL` (continua de onde parou)

### 5.3 Bounds check

```c
uint32_t indice = endereco_atual - OFFSET;
if(indice < MEM_SIZE){
	mem[indice] = byte;
}
```

Uma unica comparacao `indice < MEM_SIZE` cobre os dois casos, porque
`uint32_t` e unsigned: um endereco abaixo do OFFSET "envvolta" para um
numero enorme (maior que MEM_SIZE) e e rejeitado; um endereco acima do
limite tambem.

---

## 6. Fetch e Campos da Instrucao

### 6.1 Leitura little-endian

```c
uint8_t byte0 = mem[pc - OFFSET];
uint8_t byte1 = mem[pc - OFFSET+1];
uint8_t byte2 = mem[pc - OFFSET+2];
uint8_t byte3 = mem[pc - OFFSET+3];
const uint32_t instruction = (uint32_t)byte0
                           | (uint32_t)byte1<<8
                           | (uint32_t)byte2<<16
                           | (uint32_t)byte3<<24;
```

**Nota:** os casts para `uint32_t` evitam overflow signed (o `byte3 << 24`
sem cast seria comportamento indefinido).

**Validacao com `1_empty.hex`:**
- `mem[0]=0xEF`, `mem[1]=0x00`, `mem[2]=0x00`, `mem[3]=0x10`
- `instruction = 0x100000EF`

### 6.2 Campos extraidos

| Campo | Shift | Mascara | Bits |
|-------|-------|---------|------|
| opcode | 0 | 0x7F | [6:0] |
| rd | 7 | 0x1F | [11:7] |
| funct3 | 12 | 0x07 | [14:12] |
| rs1 | 15 | 0x1F | [19:15] |
| rs2 | 20 | 0x1F | [24:20] |
| funct7 | 25 | 0x7F | [31:25] |
| uimm (shamt) | 20 | 0x1F | [24:20] |
| imm12 (I-type cru) | 20 | 0xFFF | [31:20] |
| imm20 (I-type estendido) | - | - | sign_extension(imm12, 12) |

**Nota:** os campos B-type e J-type ainda nao foram montados — ficam
para a Branch 2.

---

## 7. Loop de Execucao e Ebreak

### 7.1 Estrutura

```c
int run = 1;
while(run){
	// FETCH
	// extrai campos
	// DECODE do ebreak
	if(opcode == 0x73 && (instruction >> 20) == 0x001){
		run = 0;
	}
	pc += 4;
}
```

### 7.2 Deteccao do ebreak

`ebreak` e a instrucao fixa `0x00100073`:
- `opcode` = 0x73 (SYSTEM)
- `funct12` (bits[31:20]) = 0x001

```c
if(opcode == 0x73 && (instruction >> 20) == 0x001){
	run = 0;
}
```

`(instruction >> 20)` extrai exatamente os bits [31:20] (funct12). Somente
`0x001` (ebreak) encerra a execucao; valores diferentes (ecall, mret etc.)
sao ignorados nesta fase.

### 7.3 Atualizacao do PC

- `pc += 4` ocorre no final de cada iteracao (regra fundamental do plano)
- No ebreak, `run = 0` encerra o loop. O `pc += 4` "extra" e inofensivo
  nesta fase
- **Atencao para a Branch 6:** saltos e branches deverao ajustar
  `pc = destino - 4` para compensar esse incremento no final

---

## 8. Gerenciamento de Arquivos

- `argv[1]` = input.hex (obrigatorio), `argv[2]` = output.out (obrigatorio)
- `argc != 3` → erro de uso e `return 1`
- `fopen()` de entrada/saida com verificacao de NULL (sem `fclose(NULL)`)
- Final: `fclose(input); fclose(output); free(mem); return 0;`

---

## 9. Testes Realizados

### Teste minimo (aprovado)

```bash
gcc -Wall -O3 c_programs/main.c -o simulador
./simulador tests/1_empty.hex /dev/null
```

O programa carrega o `1_empty.hex`, executa o fetch no loop, detecta o
`ebreak` presente no programa e **termina sem erros e sem crash**.

**Nota:** rodar o simulador a partir de `c_programs/` exige caminho
relativo correto, ex: `./simulador ../tests/1_empty.hex /dev/null`.

---

## 10. Decisoes de Implementacao

| Decisao | Escolhido | Motivacao |
|---------|-----------|-----------|
| Offset/tamanho | `#define` | avaliado em tempo de compilacao, funciona em arrays e comparacoes |
| Memoria | `uint8_t*` byte a byte | portavel, sem problema de alinhamento do host (diferente de `uint32_t*`, que exigiria `indice >> 2`) |
| Comparacao do indice | unica: `< MEM_SIZE` | unsigned wrap-around cobre endereco abaixo do offset |
| ebreak | `opcode == 0x73 && funct12 == 0x001` | corresponde exatamente a `0x00100073` |
| PC | `pc += 4` no final | regra do plano; saltos/branches ajustarao com `- 4` na Branch 6 |

---

## 11. Pendente para as Proximas Branches

- **Branch 2:** montagem dos imediatos B-type e J-type, sign-extend de 13 e
  21 bits, switch por opcode, execucao de LUI/AUIPC (U-type)
- **Branches 3-6:** execucao das instrucoes e formatacao do trace
- Formatacao minimal do trace (endereco + instrucao) na saida — adiada
- Bounds check no PC durante o fetch (protecao contra segfault se o
  programa rodar alem da memoria carregada)
- dump de memoria como ferramenta de debug (opcional, nao implementado)

---

## 12. Riscos Observados

1. **Loop infinito se nao houver ebreak** — se o programa rodar alem do
   fim sem ebreak, o loop nunca termina. A Branch 2+ deve tratar opcode invalido.
2. **Memoria fora de bounds no fetch** — `mem[pc - OFFSET]` sem verificacao
   pode segfault. Implementar protecao nas proximas branches.
3. **Overflow do parser** — `endereco_atual` evolui a cada byte; a
   verificacao `indice < MEM_SIZE` ja protege contra escrita fora do array.