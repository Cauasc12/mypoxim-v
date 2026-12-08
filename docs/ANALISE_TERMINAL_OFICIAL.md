# Análise do terminal oficial e do log do site (28/10/2026)

## Arquivos e comparação

O `terminal.input` divulgado pelo professor tem 337 bytes: `30`, quebra de
linha, 30 inteiros decimais separados por espaços e quebra de linha final.
Ele é **idêntico byte a byte** à entrada anteriormente reconstruída do trace.
Assim, a hipótese de que os erros eram causados por outro formato de entrada
foi descartada para este caso.

O `terminal.output` oficial e o `.terminal` da primeira tentativa tinham
334 bytes cada. Os 30 inteiros apareciam na mesma ordem crescente e com
os mesmos valores; as únicas diferenças eram os 29 separadores: o professor
espera vírgulas (`0x2c`), enquanto o assembly anterior transmitia espaços
(`0x20`). Ambos terminavam com `\n`. O assembly passou a transmitir vírgulas;
`scripts/verify.sh` compara a saída completa com a fixture oficial.

## Trace e simulador C

O `.out` baixado da primeira tentativa era **idêntico byte a byte** ao
trace produzido aqui pelo simulador C e pelo assembly anteriores, com o
terminal IN oficial. O `.out` é o resultado da nossa submissão; não é o
trace esperado do simulador de referência. Portanto, baixá-lo não revela
o valor esperado na primeira linha divergente.

O primeiro log informa sucesso na execução (`exit code 0`) e mostra 212 linhas
`error:`. Todas correspondem a linhas consecutivas 2668–2879 do nosso
trace. A primeira é:

```text
0x80000c44:lb     t2,0x000(s10)       t2=mem[0x10000000]=0x00000033
```

Ela lê o primeiro byte da UART, ASCII `3` (`0x33`), que é exatamente o
primeiro byte do terminal IN oficial. As linhas anteriores, incluindo a
leitura de LSR `0x61` e o branch que entra no parser, não aparecem no log.
As 212 linhas seguintes são do parser, mas o comparador do site confronta
linhas por índice. Uma única diferença em valor ou no fluxo de execução
pode fazer muitas linhas posteriores aparecerem como erro. O log termina
no meio da leitura do segundo número; ele não permite afirmar que a
ordenação ou a transmissão estão corretas no trace de referência.

O código C guarda antecipadamente o primeiro byte com `fgetc`, devolve-o
na leitura de RBR (`0x10000000`) e só então busca o próximo. A leitura de
LSR (`0x10000005`) apenas consulta se há byte pendente. Isso explica o
`0x61` seguido de `0x33` no nosso trace; esse par também corresponde à
entrada oficial e ao comportamento observado no exemplo oficial
`2_hello_world`. Os oito `.out` publicados continuam idênticos na
regressão. A evidência atual localiza uma incompatibilidade com a comparação
do site na recepção UART, mas **não identifica o byte ou a linha esperada**
nem demonstra qual regra do simulador C deve mudar. Alterar o prefetch,
LSR ou RBR por conjectura poderia quebrar o exemplo oficial.
Uma execução independente no QEMU/GDB com o terminal IN oficial confirmou
`t2=0x00000033` logo após a instrução `lb` em `0x80000c44`. Isso reforça
que o primeiro byte produzido pelo C está coerente com a UART do QEMU;
não prova o conteúdo do trace interno usado pelo site como referência.

A versão enviada ao site registrava `mtval=0` para `instruction_fault`;
o log dessa versão começa após esses eventos e não contém erros neles.
Esse valor foi alterado em 31/10/2026 para seguir o QEMU, conforme abaixo.

## Verificação após a correção de formato

`bash scripts/verify.sh` compila C e assembly, compara os três exemplos V1
e cinco V2 publicados, passa o scanner de cobertura V1/V2 e compara a
saída de 30 números com o terminal OUT oficial byte a byte. Todos passaram.
Isso confirma o reparo do formato do terminal. O primeiro ponto em que o
novo trace difere do `.out` anterior é a linha 9745, que troca o imediato
ASCII `0x20` por `0x2c` na impressão. A região da leitura inicial da UART
permanece idêntica; portanto, essa correção não resolve o primeiro erro do
log. O programa corrigido também terminou normalmente no QEMU/GDB e seus
334 bytes de saída coincidiram exatamente com o terminal OUT oficial. O
reteste do site mostrou que a divergência inicial na UART persistiu.

## Experimento adicional: RBR como primeiro acesso

O programa anterior consultava LSR antes de ler o primeiro byte de RBR.
O exemplo oficial `2_hello_world` inicia a recepção diretamente por RBR.
Como o primeiro erro do log aparece logo após a consulta inicial a LSR,
foi testada uma variante do assembly que lê RBR diretamente, mantendo a
saída com vírgulas. O C e o QEMU/GDB produziram os 334 bytes oficiais com
essa variante; a cobertura também passou, e o teste local sem entrada
continuou transmitindo `123`. O QEMU/GDB também terminou normalmente com
entrada vazia e transmitiu `123`. O simulador C não foi alterado.

Antes do reteste, esta mudança era apenas uma hipótese: o C e o QEMU já
concordavam no valor `0x33` após LSR. Ela removia a interação específica
com o periférico que antecedia o erro no site.

## Reteste do site às 12:22

O novo log corresponde à variante sem a leitura inicial de LSR. Seu primeiro
erro mudou de `0x80000c44` para `0x80000c38`, o novo endereço da primeira
leitura de RBR. As 212 linhas `error:` são novamente consecutivas no trace
local dessa variante e começam com `t2=mem[0x10000000]=0x00000033`.
Portanto, retirar a consulta inicial de LSR **não eliminou** a divergência.
Naquele momento o experimento foi desfeito no assembly principal, e a saída
com vírgulas permaneceu. A leitura direta de RBR foi adotada depois e está
na versão submetida em 05/11 (ver a última seção).

Os downloads feitos às 12:38 ainda eram cópias da tentativa anterior.
Após um novo download às 12:42, o `.out` passou a ser idêntico byte a byte
ao trace local da variante: 16.746 linhas e `lb` em `0x80000c38`. O
`.terminal` atualizado também passou a ser idêntico byte a byte aos 334
bytes do terminal OUT oficial, com vírgulas. Assim, o erro de formatação
foi corrigido no site; o erro do trace na primeira leitura de RBR permaneceu.

## Comparação operação por operação com QEMU/GDB

Com o terminal IN oficial, `scripts/compare_qemu_trace.py` alinhou o trace
do simulador C às instruções observadas no QEMU/GDB. As 18 entradas extras
do QEMU são PCs nos quais ele toma traps; o C registra os traps como eventos
separados. Os resultados foram:

| Verificação | Assembly de 31/10 (`LSR` antes de `RBR`) | Variante enviada em 28/10 (sem `LSR` inicial) |
|---|---:|---:|
| Instruções do C alinhadas aos PCs do QEMU | 16.720 / 16.720 | 16.717 / 16.717 |
| Escritas em GPR com valor diferente | 0 / 9.778 | 0 / 9.776 |
| Estados conhecidos de GPR antes da instrução diferentes | 0 / 403.974 | 0 / 403.914 |
| Operações de CSR com valor diferente | 0 / 164 | 0 / 164 |
| Endereços de load/store e valores enviados por store diferentes | 0 / 2.538 | 0 / 2.537 |
| Traps com causa ou EPC diferente | 0 / 29 | 0 / 29 |
| Saída UART diferente do QEMU ou do professor | 0 / 334 bytes | 0 / 334 bytes |

Na variante enviada ao site, as 337 leituras de RBR consomem exatamente os
337 bytes da entrada oficial; a primeira devolve `0x33` tanto no C quanto
no QEMU. O programa transmite 334 bytes, também idênticos nos dois.

Na comparação de 28/10 havia **duas diferenças de `mtval`**: nos fetch
faults com EPC 4 e 8, o QEMU registra respectivamente 4 e 8; o C
registrava zero. Em 31/10 o C passou a registrar o PC da busca, seguindo
o critério do QEMU. Uma nova comparação do assembly de 31/10 apresentou
zero diferenças de `mtval` nos 29 traps. Essa mudança foi incluída na
submissão de 05/11.

Para reproduzir a comparação do assembly após `bash scripts/verify.sh`
e `make run PROJECT=out/teste_v2` com `qemu.terminal.in` igual à fixture:

```bash
python3 scripts/compare_qemu_trace.py \
    out/site_vector_ordenado.out out/qemu_oficial_atual.log \
    out/site_vector_ordenado.tx qemu.terminal.out \
    fixtures/terminal_professor.output
```

O resultado mostra que a divergência inicial do log do site **não foi
reproduzida no QEMU com a entrada divulgada**. Sem o trace esperado, não é
possível determinar se a comparação do site usou outra sequência de bytes,
inseriu algum evento antes de RBR ou aplica uma regra de UART diferente.
Não há, nesta reprodução, uma operação do C ou do assembly a corrigir no
ponto em que o log começa.

## Reteste completo de 31/10/2026

`bash scripts/verify.sh` passou novamente: os oito traces dos exemplos
publicados coincidiram byte a byte, os scanners V1/V2 aprovaram os dois
programas próprios, e a saída UART de 30 números coincidiu com a oficial.
Os oito `.s` dos exemplos foram recompilados em HEX idêntico ao divulgado;
todos encerraram no QEMU, com saída UART idêntica à do C. Os programas
próprios V1 e V2 também encerraram no QEMU, inclusive o V2 com a entrada
oficial. A comparação operação por operação dos programas próprios deu
zero diferenças de GPR, CSR, endereços de memória, causa/EPC/`mtval` dos
traps e bytes UART. Para o V2 com entrada oficial foram 16.720 instruções
alinhadas, 29 traps e 334 bytes UART idênticos.

Dois exemplos publicados, contudo, **não coincidem integralmente com o
QEMU**: em `2_exception`, a instrução ilegal em `0x8000012c` registra
`mtval=0xf0c0f0fe` no `.out` divulgado e `0x0000f0fe` no QEMU; em
`2_uart_interruption`, a leitura do PLIC em `0x800000f4` retorna `0` no
`.out` divulgado e `0x400` no QEMU. A leitura do PLIC retornou `0x400` em
três repetições independentes. A execução e os bytes UART posteriores
coincidiram. Por isso, a equivalência dos programas próprios com o QEMU
está demonstrada para os casos testados, mas ainda não se pode afirmar que
o simulador C reproduz o QEMU em **todos** os exemplos do professor.

## Submissão de 05/11/2026

A versão submetida em 05/11 lê o primeiro byte direto de RBR, separa os
números por vírgulas e registra em `mtval` o PC dos fetch faults. O log do
site terminou com `exit code 0` e **não contém nenhuma linha `error:`**. Os
arquivos baixados ficam em `site/`, fora do controle de versão:

- `cauacorumba_202500020539_poximv2.out` (16.749 linhas) é idêntico byte a
  byte ao trace gerado localmente com `fixtures/terminal_professor.input`;
- `cauacorumba_202500020539_poximv2.terminal` é idêntico byte a byte a
  `fixtures/terminal_professor.output`.

Entre 28/10 e 05/11 mudaram o assembly (leitura direta de RBR, indicador de
dígito em `s11`) e o `mtval` dos fetch faults no simulador. O log anterior
não identificava a linha esperada, e o trace de referência do site não é
publicado; por isso não é possível apontar qual dessas mudanças eliminou a
divergência. O ajuste posterior da interrupção de transmissão da UART
([Branch 5](BRANCH_FASE5_V2.md#4-ajuste-da-interrupcao-de-transmissao))
não altera o trace desse caso: o simulador anterior ao ajuste gera o mesmo
`.out`.
