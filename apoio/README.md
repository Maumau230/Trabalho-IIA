# Trabalho Prático n.º 2 — IIA (Seleção de Projetos Incompatíveis)

Implementação modular em C11 para o TP2 de Introdução à Inteligência Artificial (2026/2027).

## Estrutura do Projeto

- `CMakeLists.txt` — Configuração CMake para CLion / GCC / MSVC.
- `instancias/` — Colocar aqui os 4 ficheiros de instância do Moodle (inclui `exemplo_enunciado.txt` para validação).
- `resultados/` — Pasta de saída para os ficheiros CSV gerados pelas experiências.
- `src/`
  - `problema.h` / `problema.c` — Leitura das instâncias, vetor binário, avaliação, penalização e reparação gulosa.
  - `utils.h` / `utils.c` — Aleatoriedade, temporização e estatísticas (melhor válido, média, desvio-padrão, `%` inválidas).
  - `pesquisa_local.h` / `pesquisa_local.c` — Vizinhança 1 (`1-flip`), Vizinhança 2 (`1-flip ou 2-flip`), Trepa-Colinas First-choice e Recristalização Simulada.
  - `algoritmo_genetico.h` / `algoritmo_genetico.c` — Seleção (Torneio e Roleta), Recombinação (1 Ponto e Uniforme), Mutação (Binária e Troca) e Elitismo.
  - `hibridos.h` / `hibridos.c` — Híbrido 1 (AG + pós-otimização por Pesquisa Local) e Híbrido 2 (Memético: Pesquisa Local periódica ao longo das gerações).
  - `experiencias.h` / `experiencias.c` — Bateria experimental controlada (um fator de cada vez) para a Secção 6 do enunciado e modo de demonstração.
  - `main.c` — Menu interativo (sem argumentos) e interface CLI (com argumentos).

## Compilação

### Via GCC (MinGW / Linux)
```bash
gcc -std=c11 -Wall -Wextra -O2 src/main.c src/problema.c src/utils.c src/pesquisa_local.c src/algoritmo_genetico.c src/hibridos.c src/experiencias.c -o tp2_iia.exe -lm
```

### Via CLion / CMake
Abrir a pasta `Trabalho Pratico 2` no CLion (que deteta o `CMakeLists.txt`) ou executar:
```bash
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

## Execução

### Modo interativo (sem argumentos)
Executar `./tp2_iia.exe` abre um menu numerado para testar qualquer um dos 5 métodos ou correr o estudo experimental completo.

### Modo linha de comandos (CLI)
Correr o estudo experimental completo numa instância (10 runs por defeito):
```bash
./tp2_iia.exe --instancia instancias/exemplo_enunciado.txt --runs 10 --seed 42 --estudo todos --csv resultados/estudo_exemplo.csv
```

Opções disponíveis:
- `--instancia <ficheiro>` — Ficheiro da instância (predefinição: `instancias/exemplo_enunciado.txt`)
- `--runs <N>` — Número de execuções independentes (predefinição: `10`)
- `--seed <S>` — Semente base (predefinição: `42`; cada execução usa `seed + r`)
- `--estudo <grupo>` — `todos` | `pl` | `ag` | `hibridos` (predefinição: `todos`)
- `--csv <ficheiro>` — Ficheiro CSV de resumo (gera também `<nome>_detalhado.csv`)
- `--help` — Mostra a ajuda

## Estudo Experimental e Empacotamento Automático

Depois de colocar as 4 instâncias do Moodle em `instancias/` e o relatório (ex.: `Relatorio_TP2.pdf`) na pasta `Trabalho Pratico 2/`, basta correr:
```bash
python gerar_entrega.py
```
Este comando:
1. Executa `tp2_iia.exe` em todas as instâncias e gera os CSVs em `resultados/`.
2. Cria o livro Excel `Estudo_Experimental_TP2.xlsx` com resumos, tabelas por secção (6.1, 6.2, 6.3), gráficos e dados detalhados.
3. Empacota o ficheiro `MauricioMineiro_2024145083.zip` pronto para submeter no Moodle (excluindo PDFs das aulas, enunciado e guias internos).
