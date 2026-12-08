# Caso oficial de ordenação

`terminal_professor.input` é o terminal IN divulgado pelo professor: uma
contagem (`30`) seguida de 30 inteiros decimais com sinal. Seus bytes são
idênticos aos da entrada que havíamos reconstruído a partir do trace.

`terminal_professor.output` é o terminal OUT esperado: os 30 inteiros em
ordem crescente, separados por vírgulas e terminados por `\n`.

O script `scripts/verify.sh` usa os dois arquivos para testar o programa de
ordenação sem depender dos arquivos gerados em `out/`.
