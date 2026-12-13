#ifndef PESQUISA_LOCAL_H
#define PESQUISA_LOCAL_H

#include "problema.h"

typedef struct {
    Solucao melhor_solucao;
    int tem_valida;
    long long total_avaliadas;
    long long total_invalidas_geradas;
    double tempo_ms;
} ResultadoExecucao;

typedef struct {
    int num_iteracoes;
    int vizinhanca;               /* 1 = 1-flip, 2 = 1-flip ou 2-flip */
    int aceita_igual;             /* 0 = melhoria estrita, 1 = aceita qualidade igual */
    EstrategiaRestricao estrategia;
    /* Parametros exclusivos da Recristalizacao Simulada */
    double t_inicial;
    double t_final;
    double fator_arrefecimento;
    int iter_por_temp;
} ConfigPL;

/* Vizinhanca 1: inverte 1 gene aleatorio (0 <-> 1). */
void gera_vizinho_1(const Solucao *atual, Solucao *vizinho, int n);

/* Vizinhanca 2 (raio 2): com 50% de probabilidade faz 1-flip, caso contrario
 * inverte 2 genes distintos em simultaneo (permite trocar projetos num passo). */
void gera_vizinho_2(const Solucao *atual, Solucao *vizinho, int n);

/* Executa Trepa-Colinas First-choice a partir de uma solucao inicial dada. */
void trepa_colinas_a_partir_de(const Instancia *inst, const ConfigPL *cfg,
                               const Solucao *inicial, ResultadoExecucao *res);

/* Executa Trepa-Colinas First-choice com random start. */
void trepa_colinas(const Instancia *inst, const ConfigPL *cfg,
                   ResultadoExecucao *res);

/* Executa Recristalizacao Simulada a partir de uma solucao inicial dada. */
void recristalizacao_simulada_a_partir_de(const Instancia *inst,
                                          const ConfigPL *cfg,
                                          const Solucao *inicial,
                                          ResultadoExecucao *res);

/* Executa Recristalizacao Simulada com random start. */
void recristalizacao_simulada(const Instancia *inst, const ConfigPL *cfg,
                              ResultadoExecucao *res);

#endif /* PESQUISA_LOCAL_H */
