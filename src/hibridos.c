#include "hibridos.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void selecionar_top_indices(const Solucao *pop, int pop_size, int k,
                                   int *indices_out, int *num_out) {
    unsigned char *usado = (unsigned char *)calloc((size_t)pop_size, 1);
    if (!usado) {
        *num_out = 0;
        return;
    }

    int limite = (k < pop_size) ? k : pop_size;
    int count = 0;
    for (int step = 0; step < limite; step++) {
        int best = -1;
        for (int i = 0; i < pop_size; i++) {
            if (!usado[i] && (best == -1 || pop[i].fitness > pop[best].fitness)) {
                best = i;
            }
        }
        if (best == -1) {
            break;
        }
        usado[best] = 1;
        indices_out[count++] = best;
    }

    free(usado);
    *num_out = count;
}

static void refinar_melhores(const Instancia *inst, const ConfigHibrido *cfg,
                             Solucao *pop, int pop_size,
                             ResultadoExecucao *res) {
    int k = (cfg->num_individuos_pl > 0) ? cfg->num_individuos_pl : 1;
    int *top_idx = (int *)malloc((size_t)pop_size * sizeof(int));
    if (!top_idx) {
        return;
    }

    int n_sel = 0;
    selecionar_top_indices(pop, pop_size, k, top_idx, &n_sel);

    for (int i = 0; i < n_sel; i++) {
        Solucao *ind = &pop[top_idx[i]];
        ResultadoExecucao res_pl;

        if (cfg->usar_sa_na_pl) {
            recristalizacao_simulada_a_partir_de(inst, &cfg->pl, ind, &res_pl);
        } else {
            trepa_colinas_a_partir_de(inst, &cfg->pl, ind, &res_pl);
        }

        res->total_avaliadas += res_pl.total_avaliadas;
        res->total_invalidas_geradas += res_pl.total_invalidas_geradas;

        if (res_pl.tem_valida) {
            if (!ind->valida || res_pl.melhor_solucao.fitness > ind->fitness) {
                copiar_solucao(&res_pl.melhor_solucao, ind, inst->n);
            }
            if (!res->tem_valida ||
                res_pl.melhor_solucao.beneficio > res->melhor_solucao.beneficio) {
                copiar_solucao(&res_pl.melhor_solucao, &res->melhor_solucao, inst->n);
                res->tem_valida = 1;
            }
        }
    }

    free(top_idx);
}

void hibrido_pos_otimizacao(const Instancia *inst, const ConfigHibrido *cfg,
                            ResultadoExecucao *res) {
    double t_inicio = tempo_atual_ms();
    memset(res, 0, sizeof(*res));

    int pop_size = (cfg->ag.pop_size >= 2) ? cfg->ag.pop_size : 2;
    Solucao *pop = (Solucao *)calloc((size_t)pop_size, sizeof(Solucao));
    Solucao *nova_pop = (Solucao *)calloc((size_t)pop_size, sizeof(Solucao));
    if (!pop || !nova_pop) {
        fprintf(stderr, "Erro: falha de alocacao no Hibrido 1.\n");
        free(pop);
        free(nova_pop);
        return;
    }

    ag_inicializar_populacao(inst, &cfg->ag, pop, res);

    for (int g = 0; g < cfg->ag.num_geracoes; g++) {
        ag_executar_geracao(inst, &cfg->ag, pop, nova_pop, res);
        Solucao *tmp = pop;
        pop = nova_pop;
        nova_pop = tmp;
        ag_atualizar_melhor(pop, pop_size, inst->n, res);
    }

    /* Refinamento local apenas no final da evolucao */
    refinar_melhores(inst, cfg, pop, pop_size, res);

    if (!res->tem_valida) {
        int best_idx = ag_indice_melhor(pop, pop_size);
        copiar_solucao(&pop[best_idx], &res->melhor_solucao, inst->n);
    }

    free(pop);
    free(nova_pop);
    res->tempo_ms = tempo_atual_ms() - t_inicio;
}

void hibrido_memetico(const Instancia *inst, const ConfigHibrido *cfg,
                      ResultadoExecucao *res) {
    double t_inicio = tempo_atual_ms();
    memset(res, 0, sizeof(*res));

    int pop_size = (cfg->ag.pop_size >= 2) ? cfg->ag.pop_size : 2;
    int intervalo = (cfg->intervalo_geracoes_pl > 0) ? cfg->intervalo_geracoes_pl : 10;
    Solucao *pop = (Solucao *)calloc((size_t)pop_size, sizeof(Solucao));
    Solucao *nova_pop = (Solucao *)calloc((size_t)pop_size, sizeof(Solucao));
    if (!pop || !nova_pop) {
        fprintf(stderr, "Erro: falha de alocacao no Hibrido 2.\n");
        free(pop);
        free(nova_pop);
        return;
    }

    ag_inicializar_populacao(inst, &cfg->ag, pop, res);

    for (int g = 0; g < cfg->ag.num_geracoes; g++) {
        ag_executar_geracao(inst, &cfg->ag, pop, nova_pop, res);
        Solucao *tmp = pop;
        pop = nova_pop;
        nova_pop = tmp;

        ag_atualizar_melhor(pop, pop_size, inst->n, res);

        if ((g + 1) % intervalo == 0 || (g + 1) == cfg->ag.num_geracoes) {
            refinar_melhores(inst, cfg, pop, pop_size, res);
        }
    }

    if (!res->tem_valida) {
        int best_idx = ag_indice_melhor(pop, pop_size);
        copiar_solucao(&pop[best_idx], &res->melhor_solucao, inst->n);
    }

    free(pop);
    free(nova_pop);
    res->tempo_ms = tempo_atual_ms() - t_inicio;
}
