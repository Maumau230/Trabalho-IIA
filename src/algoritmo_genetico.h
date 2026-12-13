#ifndef ALGORITMO_GENETICO_H
#define ALGORITMO_GENETICO_H

#include "pesquisa_local.h"
#include "problema.h"

typedef enum {
    SEL_TORNEIO = 0,
    SEL_ROLETA = 1
} TipoSelecao;

typedef enum {
    REC_UM_PONTO = 0,
    REC_UNIFORME = 1
} TipoRecombinacao;

typedef enum {
    MUT_BINARIA = 0,
    MUT_TROCA = 1
} TipoMutacao;

typedef struct {
    int pop_size;
    int num_geracoes;
    double prob_recomb;
    double prob_mut;
    int tamanho_torneio;
    TipoSelecao selecao;
    TipoRecombinacao recombinacao;
    TipoMutacao mutacao;
    EstrategiaRestricao estrategia;
    int elitismo;
} ConfigAG;

/* Seleciona o indice de um individuo da populacao (Torneio ou Roleta). */
int ag_selecionar_pai(const Solucao *pop, int pop_size, const ConfigAG *cfg);

/* Aplica recombinacao (1 Ponto ou Uniforme) entre dois pais. */
void ag_recombinar(const Solucao *p1, const Solucao *p2, Solucao *f1,
                   Solucao *f2, int n, const ConfigAG *cfg);

/* Aplica mutacao (Binaria ou Troca) a um individuo. */
void ag_mutar(Solucao *ind, int n, const ConfigAG *cfg);

/* Gera e avalia a populacao inicial aleatoria. */
void ag_inicializar_populacao(const Instancia *inst, const ConfigAG *cfg,
                              Solucao *pop, ResultadoExecucao *res);

/* Cria a geracao seguinte em nova_pop a partir de pop. */
void ag_executar_geracao(const Instancia *inst, const ConfigAG *cfg,
                         const Solucao *pop, Solucao *nova_pop,
                         ResultadoExecucao *res);

/* Devolve o indice do individuo com maior fitness na populacao. */
int ag_indice_melhor(const Solucao *pop, int pop_size);

/* Atualiza res->melhor_solucao caso exista na populacao uma solucao valida melhor. */
void ag_atualizar_melhor(const Solucao *pop, int pop_size, int n,
                         ResultadoExecucao *res);

/* Executa o Algoritmo Genetico completo. */
void algoritmo_genetico(const Instancia *inst, const ConfigAG *cfg,
                        ResultadoExecucao *res);

#endif /* ALGORITMO_GENETICO_H */
