#ifndef EXPERIENCIAS_H
#define EXPERIENCIAS_H

#include "problema.h"

typedef enum {
    ESTUDO_TODOS = 0,
    ESTUDO_PL = 1,
    ESTUDO_AG = 2,
    ESTUDO_HIBRIDOS = 3
} TipoEstudo;

/* Executa o estudo experimental parametrizado (Seccao 6 do enunciado),
 * imprime a tabela resumo no ecra e exporta ficheiros CSV (resumo e detalhado). */
void executar_estudo_experimental(const Instancia *inst,
                                  const char *nome_instancia,
                                  int num_runs,
                                  unsigned int seed_base,
                                  const char *ficheiro_csv,
                                  TipoEstudo estudo);

/* Executa um unico metodo (1=TC, 2=RS, 3=AG, 4=Hibrido1, 5=Hibrido2)
 * durante num_runs execucoes e imprime as estatisticas e melhor solucao. */
void executar_demo_interativa(const Instancia *inst, int opcao,
                              int num_runs, unsigned int seed_base);

#endif /* EXPERIENCIAS_H */
