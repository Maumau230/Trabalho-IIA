#include "algoritmo_genetico.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int selecao_torneio(const Solucao *pop, int pop_size, int k) {
    if (k < 1) {
        k = 2;
    }
    int melhor = random_l_h(0, pop_size - 1);
    for (int i = 1; i < k; i++) {
        int cand = random_l_h(0, pop_size - 1);
        if (pop[cand].fitness > pop[melhor].fitness) {
            melhor = cand;
        }
    }
    return melhor;
}

static int selecao_roleta(const Solucao *pop, int pop_size) {
    double min_fit = pop[0].fitness;
    for (int i = 1; i < pop_size; i++) {
        if (pop[i].fitness < min_fit) {
            min_fit = pop[i].fitness;
        }
    }

    double soma_pesos = 0.0;
    for (int i = 0; i < pop_size; i++) {
        soma_pesos += (pop[i].fitness - min_fit) + 1.0;
    }

    if (soma_pesos <= 0.0) {
        return random_l_h(0, pop_size - 1);
    }

    double r = rand_01() * soma_pesos;
    double acum = 0.0;
    for (int i = 0; i < pop_size; i++) {
        acum += (pop[i].fitness - min_fit) + 1.0;
        if (acum >= r) {
            return i;
        }
    }
    return pop_size - 1;
}

int ag_selecionar_pai(const Solucao *pop, int pop_size, const ConfigAG *cfg) {
    if (cfg->selecao == SEL_ROLETA) {
        return selecao_roleta(pop, pop_size);
    }
    return selecao_torneio(pop, pop_size, cfg->tamanho_torneio);
}

void ag_recombinar(const Solucao *p1, const Solucao *p2, Solucao *f1,
                   Solucao *f2, int n, const ConfigAG *cfg) {
    copiar_solucao(p1, f1, n);
    copiar_solucao(p2, f2, n);

    if (n <= 1 || !flip(cfg->prob_recomb)) {
        return;
    }

    if (cfg->recombinacao == REC_UNIFORME) {
        for (int i = 0; i < n; i++) {
            if (flip(0.5)) {
                f1->genes[i] = p2->genes[i];
                f2->genes[i] = p1->genes[i];
            }
        }
    } else {
        int ponto = random_l_h(1, n - 1);
        for (int i = ponto; i < n; i++) {
            f1->genes[i] = p2->genes[i];
            f2->genes[i] = p1->genes[i];
        }
    }
}

void ag_mutar(Solucao *ind, int n, const ConfigAG *cfg) {
    if (n <= 0) {
        return;
    }

    if (cfg->mutacao == MUT_TROCA) {
        if (n >= 2 && flip(cfg->prob_mut)) {
            int i = random_l_h(0, n - 1);
            int j = random_l_h(0, n - 1);
            while (j == i) {
                j = random_l_h(0, n - 1);
            }
            int tmp = ind->genes[i];
            ind->genes[i] = ind->genes[j];
            ind->genes[j] = tmp;
        }
    } else {
        for (int i = 0; i < n; i++) {
            if (flip(cfg->prob_mut)) {
                ind->genes[i] = 1 - ind->genes[i];
            }
        }
    }
}

int ag_indice_melhor(const Solucao *pop, int pop_size) {
    int best = 0;
    for (int i = 1; i < pop_size; i++) {
        if (pop[i].fitness > pop[best].fitness) {
            best = i;
        }
    }
    return best;
}

void ag_atualizar_melhor(const Solucao *pop, int pop_size, int n,
                         ResultadoExecucao *res) {
    for (int i = 0; i < pop_size; i++) {
        if (pop[i].valida) {
            if (!res->tem_valida ||
                pop[i].beneficio > res->melhor_solucao.beneficio) {
                copiar_solucao(&pop[i], &res->melhor_solucao, n);
                res->tem_valida = 1;
            }
        }
    }
}

void ag_inicializar_populacao(const Instancia *inst, const ConfigAG *cfg,
                              Solucao *pop, ResultadoExecucao *res) {
    int pop_size = (cfg->pop_size >= 2) ? cfg->pop_size : 2;
    for (int i = 0; i < pop_size; i++) {
        int inv = 0;
        gerar_solucao_aleatoria(inst, &pop[i]);
        avaliar_solucao(inst, &pop[i], cfg->estrategia, &inv);
        res->total_avaliadas++;
        res->total_invalidas_geradas += inv;
    }
    ag_atualizar_melhor(pop, pop_size, inst->n, res);
}

void ag_executar_geracao(const Instancia *inst, const ConfigAG *cfg,
                         const Solucao *pop, Solucao *nova_pop,
                         ResultadoExecucao *res) {
    int pop_size = (cfg->pop_size >= 2) ? cfg->pop_size : 2;
    int start_idx = 0;

    if (cfg->elitismo) {
        int elite_idx = ag_indice_melhor(pop, pop_size);
        copiar_solucao(&pop[elite_idx], &nova_pop[0], inst->n);
        start_idx = 1;
    }

    for (int i = start_idx; i < pop_size; i += 2) {
        int p1 = ag_selecionar_pai(pop, pop_size, cfg);
        int p2 = ag_selecionar_pai(pop, pop_size, cfg);
        Solucao f1;
        Solucao f2;

        ag_recombinar(&pop[p1], &pop[p2], &f1, &f2, inst->n, cfg);
        ag_mutar(&f1, inst->n, cfg);
        ag_mutar(&f2, inst->n, cfg);

        int inv1 = 0;
        avaliar_solucao(inst, &f1, cfg->estrategia, &inv1);
        res->total_avaliadas++;
        res->total_invalidas_geradas += inv1;
        copiar_solucao(&f1, &nova_pop[i], inst->n);

        if (i + 1 < pop_size) {
            int inv2 = 0;
            avaliar_solucao(inst, &f2, cfg->estrategia, &inv2);
            res->total_avaliadas++;
            res->total_invalidas_geradas += inv2;
            copiar_solucao(&f2, &nova_pop[i + 1], inst->n);
        }
    }
}

void algoritmo_genetico(const Instancia *inst, const ConfigAG *cfg,
                        ResultadoExecucao *res) {
    double t_inicio = tempo_atual_ms();
    memset(res, 0, sizeof(*res));

    int pop_size = (cfg->pop_size >= 2) ? cfg->pop_size : 2;
    Solucao *pop = (Solucao *)calloc((size_t)pop_size, sizeof(Solucao));
    Solucao *nova_pop = (Solucao *)calloc((size_t)pop_size, sizeof(Solucao));
    if (!pop || !nova_pop) {
        fprintf(stderr, "Erro: falha de alocacao de memoria no AG.\n");
        free(pop);
        free(nova_pop);
        return;
    }

    ag_inicializar_populacao(inst, cfg, pop, res);

    for (int g = 0; g < cfg->num_geracoes; g++) {
        ag_executar_geracao(inst, cfg, pop, nova_pop, res);

        Solucao *tmp = pop;
        pop = nova_pop;
        nova_pop = tmp;

        ag_atualizar_melhor(pop, pop_size, inst->n, res);
    }

    if (!res->tem_valida) {
        int best_idx = ag_indice_melhor(pop, pop_size);
        copiar_solucao(&pop[best_idx], &res->melhor_solucao, inst->n);
    }

    free(pop);
    free(nova_pop);
    res->tempo_ms = tempo_atual_ms() - t_inicio;
}
