> **Nota:** Este ficheiro é um guia pessoal de estudo para preparar a defesa oral. **Não incluir no ZIP de entrega no Moodle.**

# Guia de Estudo e Defesa — TP2 IIA (Seleção de Projetos Incompatíveis)

Este trabalho segue diretamente a base teórica das aulas do professor (`06 Melhoramento Iterativo.pdf` e `Ficha5_Algoritmos_genéticos.pdf`), mantendo o código simples e modular.

## 1. Ligação às Aulas do Professor

| Conceito nas Aulas (`PDF`) | Como foi implementado no projeto |
|---|---|
| **Representação Binária** (`06 Melhoramento Iterativo`, pág. 9, slide 17) | `genes[i] = 1` (projeto selecionado) ou `0` (não selecionado) em `Solucao`. |
| **Vizinhança por Distância de Hamming** (`06 Melhoramento Iterativo`, pág. 9 e 12, slides 18 e 23) | `gera_vizinho_1`: `1-flip` (Hamming = 1). `gera_vizinho_2`: `1-flip` (50%) ou `2-flip` (50%, Hamming = 1 ou 2). |
| **Avaliação e Penalização** (`06 Melhoramento Iterativo`, pág. 10, slides 19–20) | `avaliar_basico`: soma benefícios se válido; aplica penalização `(max_beneficio + 1) * conflitos` se inválido. |
| **Trepa-Colinas First-Choice e Planaltos** (`06 Melhoramento Iterativo`, pág. 13, slides 25–26) | `trepa_colinas_a_partir_de`: escolhe vizinho aleatório e aceita o primeiro melhor (ou igual quando `aceita_igual == 1`). |
| **Reinício Aleatório (Random Restart)** (`06 Melhoramento Iterativo`, pág. 8 e 13, slides 15 e 25) | `trepa_colinas` / `recristalizacao_simulada` geram nova solução inicial aleatória em cada uma das `num_runs` execuções. |
| **Recristalização Simulada** (`06 Melhoramento Iterativo`, pág. 14–16, slides 27–32) | `recristalizacao_simulada_a_partir_de`: aceita piores com probabilidade $e^{\Delta E / T}$ e reduz `T *= fator_arrefecimento`. |
| **Seleção por Roleta e Torneio** (`Ficha 05`, Questões 1a e 2b) | `selecao_roleta` (probabilidade proporcional à fitness deslocada para valores positivos) e `selecao_torneio` (melhor de `k=3` aleatórios). |
| **Recombinação 1 Ponto e Uniforme** (`Ficha 05`, Questões 1b e 2c) | `ag_recombinar`: corte num ponto aleatório (`REC_UM_PONTO`) ou troca gene a gene a 50% (`REC_UNIFORME`). |
| **Mutação** (`Ficha 05`, Questões 1b e 2d) | `ag_mutar`: inversão bit-a-bit com probabilidade `prob_mut` (`MUT_BINARIA`) ou troca de 2 posições (`MUT_TROCA`). |
| **Combinação AG + Pesquisa Local** (`Ficha 05`, Questão 2e) | `hibrido_pos_otimizacao` (PL no fim do AG) e `hibrido_memetico` (PL periódica durante a evolução do AG). |

---

## 2. Visão Geral dos Ficheiros (`src/`)

| Ficheiro | O que faz |
|---|---|
| `problema.h` / `problema.c` | Lê a instância (`N`, `M`, benefícios e pares incompatíveis), gera soluções aleatórias, calcula benefício/conflitos/fitness, aplica **penalização** ou **reparação gulosa**. |
| `utils.h` / `utils.c` | Gerador aleatório (`init_rand`, `random_l_h`, `rand_01`, `flip`), medição de tempo (`tempo_atual_ms`) e cálculo de estatísticas (melhor válido, média, desvio-padrão, `%` inválidas). |
| `pesquisa_local.h` / `pesquisa_local.c` | Implementa `gera_vizinho_1`, `gera_vizinho_2`, **Trepa-Colinas First-choice** e **Recristalização Simulada**. |
| `algoritmo_genetico.h` / `algoritmo_genetico.c` | Implementa **Seleção** (Torneio e Roleta), **Recombinação** (1 Ponto e Uniforme), **Mutação** (Binária e Troca), **Elitismo** e o ciclo geracional. |
| `hibridos.h` / `hibridos.c` | Implementa **Híbrido 1** (AG + Pesquisa Local no final) e **Híbrido 2** (Memético: AG com Pesquisa Local periódica ao longo das gerações). |
| `experiencias.h` / `experiencias.c` | Executa as experiências controladas da Secção 6 (variando um parâmetro de cada vez) e exporta os CSVs de resumo e detalhe. |
| `main.c` | Menu interativo (sem argumentos) e CLI com flags (`--instancia`, `--runs`, `--estudo`, `--csv`). |

---

## 3. Decisões de Desenho (Como Explicar na Defesa)

### Tratamento de Soluções Inválidas (Penalização vs. Reparação)
1. **Penalização (`ESTRAT_PENALIZACAO`)**:
   - Fórmula: `fitness = beneficio - (max_beneficio + 1.0) * conflitos`.
   - *Porquê `max_beneficio + 1.0`?* Garante que eliminar qualquer conflito (mesmo desligando o projeto mais valioso) melhora sempre a `fitness`, guiando a pesquisa para soluções válidas.
2. **Reparação (`ESTRAT_REPARACAO`)**:
   - Enquanto existirem conflitos, conta quantos conflitos ativos cada projeto selecionado provoca e desliga (`0`) o projeto com **menor rácio `beneficio / conflitos_ativos`** (desempate pelo menor benefício).
   - *Nota importante:* A `%` de soluções inválidas geradas (`%Inval`) é registada **antes** da reparação, para comparar honestamente quantas soluções inválidas cada algoritmo gera.

### Duas Vizinhanças da Pesquisa Local
1. **Vizinhança 1 (`gera_vizinho_1` — 1-flip)**: inverte 1 bit aleatório (`0 <-> 1`).
2. **Vizinhança 2 (`gera_vizinho_2` — raio 2: 1-flip ou 2-flip)**: com 50% de probabilidade faz 1-flip e com 50% inverte 2 bits distintos ao mesmo tempo (permite trocar um projeto por outro incompatível num único passo).

### Abordagens Híbridas
1. **Híbrido 1 (`hibrido_pos_otimizacao`)**: corre o AG completo para explorar globalmente o espaço de soluções e, no fim, aplica Pesquisa Local aos `k` melhores indivíduos da população final.
2. **Híbrido 2 (`hibrido_memetico`)**: de `intervalo` em `intervalo` gerações, aplica uma busca local curta aos `k` melhores indivíduos e guarda os melhoramentos de volta na população (modelo Lamarckiano).

---

## 4. Perguntas Típicas de Defesa e Respostas Curtas

1. **Porque guardam `melhor_solucao` à parte em vez de devolver apenas `atual` no fim do Trepa-Colinas / Recristalização Simulada?**
   - Na Recristalização Simulada podem ser aceites soluções piores e, com penalização, o estado final pode até ser inválido. Guardar a melhor solução válida observada garante que devolvemos sempre o melhor resultado válido encontrado durante a execução.
2. **Porque é que a Roleta desloca os valores de fitness com `(fitness - min_fit) + 1.0`?**
   - Como a penalização pode produzir valores de fitness negativos e a seleção por roleta exige pesos positivos para calcular probabilidades proporcionais (`peso / soma_pesos`), deslocamos todos os valores para cima de zero mantendo as diferenças relativas.
3. **Como garantiram que o estudo experimental é justo?**
   - Todas as configurações usam as mesmas sementes (`seed_base + r`) em `>= 10` execuções independentes com *random start* diferente em cada execução, e variam um único parâmetro de cada vez dentro de cada grupo experimental.
4. **Qual é a diferença principal entre o Híbrido 1 e o Híbrido 2?**
   - No Híbrido 1 a Pesquisa Local só atua no final do AG (pós-otimização). No Híbrido 2 (memético) atua periodicamente durante a evolução e atualiza os indivíduos dentro da própria população.
