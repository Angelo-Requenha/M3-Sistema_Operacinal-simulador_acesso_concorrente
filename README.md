<p align="center">
  <b>UNIVERSIDADE DO VALE DO ITAJAÍ – UNIVALI</b><br>
  ESCOLA POLITÉCNICA<br>
  DISCIPLINA: SISTEMAS OPERACIONAIS<br>
  Avaliação M3 – Simulação de Gerenciamento de Arquivos Abertos e Acesso Concorrente
</p>

<p align="center">
  <b>Alunos:</b><br>
  ANGELO MIGUEL REQUENHA<br>
  BRUNO DE QUEIROZ<br>
  LUCAS HENRIQUE DE MELO GUBERT
</p>

<p align="center">ITAJAÍ – 2026/2</p>

---

# Simulador de Acesso Concorrente a Arquivo (C++)

Simula dois processos (**Proc1**, PID 1001, e **Proc2**, PID 1002) que atualizam o mesmo arquivo `dados.txt`. O arquivo começa com 100, o Proc1 soma 50 e o Proc2 soma 30, então o resultado correto é **180**.

- **Situação A – sem sincronização:** as etapas dos dois processos se intercalam, os dois leem 100 e a última escrita apaga a anterior. O resultado é **130** (condição de corrida).
- **Situação B – com exclusão mútua:** um bloqueio (lock) garante que só um processo por vez execute ler → somar → escrever. O resultado é **180**.

Não há threads: o próprio programa controla a intercalação, executando **uma etapa por vez** de cada processo. As operações `open()`, `close()`, `read()` e `write()` são funções próprias. Elas mantêm a tabela de descritores (FD) de cada processo e a tabela global de arquivos abertos, e leem e gravam o `dados.txt` de verdade.

## Como compilar e executar

Windows (mais simples): dê dois cliques em `compilar_e_executar.bat` ou rode no terminal:

```bat
compilar_e_executar.bat
```

O `.bat` procura o `g++` (MinGW) no PATH ou em `C:\mingw64`. Se não encontrar, procura o Visual Studio (MSVC). O executável é gerado em `build\simulador.exe`.

Compilando manualmente:

```bash
# Windows (MinGW)
g++ -std=c++17 -Wall -Wextra -O2 -static main.cpp src/*.cpp -o build/simulador.exe

# Linux / WSL
g++ -std=c++17 -Wall -Wextra -O2 main.cpp src/*.cpp -o simulador
./simulador
```

Sem argumentos, o programa abre um menu:

```
[1] Situação A - acesso sem sincronização (condição de corrida)
[2] Situação B - acesso com exclusão mútua
[3] Situações A e B + comparação
[4] Alterar valores e ordem das vezes
[5] Ligar o passo a passo
[0] Sair
```

Também é possível rodar direto pela linha de comando:

| Opção                                  | O que faz                                                          |
| -------------------------------------- | ------------------------------------------------------------------ |
| `[inicial] [incP1] [incP2]`            | muda os valores (padrão: `100 50 30`)                              |
| `--situacao a` / `b` / `ambas`         | roda a situação escolhida sem abrir o menu                         |
| `--passo`                              | pausa a cada etapa (ENTER), bom para apresentar                    |
| `--ordem 1122`                         | define de quem é cada vez (1 = Proc1, 2 = Proc2); depois alterna   |
| `--sem-cor`                            | desativa as cores (para salvar a saída em arquivo)                 |
| `--ajuda`                              | mostra a ajuda                                                     |

Exemplo: `compilar_e_executar.bat --situacao ambas --sem-cor > saida.txt`

## Estrutura do projeto

```
main.cpp                      menu, argumentos de linha de comando
src/ControleEtapas.hpp|cpp    FUNÇÃO OBRIGATÓRIA executarEtapa(): executa uma etapa por chamada
src/Processo.hpp|cpp          struct Processo (PCB): PID, etapa atual, estado, fd, valor local, tabela de FDs
src/SistemaArquivos.hpp|cpp   open(), close(), read(), write() e a tabela global de arquivos abertos
src/Bloqueio.hpp|cpp          exclusão mútua: lock com dono e fila de espera (BLOQUEADO -> PRONTO)
src/Cenario.hpp|cpp           escalonador (alterna P1/P2), tabelas de execução, resultado e comparação
src/Console.hpp|cpp           cores, UTF-8 no Windows, tabelas de texto
compilar_e_executar.bat       compila e executa no Windows
```

## Função obrigatória: `executarEtapa()`

Cada chamada executa **exatamente uma etapa** do processo e avança seu estado:

```
[BLOQUEIO] -> LEITURA -> ATUALIZAÇÃO -> ESCRITA -> FINALIZAÇÃO -> CONCLUÍDO
 (só na B)    open+read   valor+inc     write      close (+unlock na B)
```

O estado (etapa atual, `fd`, valor lido e valor calculado) fica guardado na `struct Processo` entre as chamadas. Assim o escalonador em `Cenario.cpp` consegue intercalar P1 e P2 na ordem que quiser. A mesma função é usada nas duas situações; a única diferença é que, na Situação B, o contexto recebe um `Bloqueio`.

## Exemplo de saída (Situação A)

```
+-------+----------------+-------------+-------------------------------------+-------+-----------+
| Etapa | Processo (PID) | Fase        | Operação                            | Valor | dados.txt |
+-------+----------------+-------------+-------------------------------------+-------+-----------+
| 1     | Proc1 (1001)   | LEITURA     | open() -> fd 3, read() -> 100       | 100   | 100       |
| 2     | Proc2 (1002)   | LEITURA     | open() -> fd 3, read() -> 100       | 100   | 100       |
| 3     | Proc1 (1001)   | ATUALIZAÇÃO | 100 + 50 = 150 (só na memória)      | 150   | 100       |
| 4     | Proc2 (1002)   | ATUALIZAÇÃO | 100 + 30 = 130 (só na memória)      | 130   | 100       |
| 5     | Proc1 (1001)   | ESCRITA     | write(fd 3, 150)                    | 150   | 150       |
| 6     | Proc2 (1002)   | ESCRITA     | write(fd 3, 130)                    | 130   | 130 (!)   |
| 7     | Proc1 (1001)   | FINALIZAÇÃO | close(fd 3): processo concluído     | 150   | 130       |
| 8     | Proc2 (1002)   | FINALIZAÇÃO | close(fd 3): processo concluído     | 130   | 130       |
+-------+----------------+-------------+-------------------------------------+-------+-----------+
dados.txt = 130   |   esperado = 180   |   INCONSISTENTE (diferença de 50)
```

## Relatório técnico

O relatório (PDF) fica em `relatorio/Relatorio_Trabalho_M3_Parte2.pdf`.
