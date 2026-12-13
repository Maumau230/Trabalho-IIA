#include "pesquisa_local.h"
#include "utils.h"

#include <math.h>
#include <string.h>

static void gera_vizinho(const Solucao *atual, Solucao *vizinho, int n, int tipo) {
    if (tipo == 2) {
        gera_vizinho_2(atual, vizinho, n);
    } else {
        gera_vizinho_1(atual, vizinho, n);
    }
}

static void registar_se_melhor_valida(const Solucao *cand, int n,
                                      ResultadoExecucao *res) {
    if (!cand->valida) {
        return;
    }
    if (!res->tem_valida || cand->beneficio > res->melhor_solucao.beneficio) {
        copiar_solucao(cand, &res->melhor_solucao, n);
        res->tem_valida = 1;
    }
}

void gera_vizinho_1(const Solucao *atual, Solucao *vizinho, int n) {
    copiar_solucao(atual, vizinho, n);
    if (n <= 0) {
        return;
    }
    int pos = random_l_h(0, n - 1);
    vizinho->genes[pos] = 1 - vizinho->genes[pos];
}

void gera_vizinho_2(const Solucao *atual, Solucao *vizinho, int n) {
    if (n < 2 || flip(0.5)) {
        gera_vizinho_1(atual, vizinho, n);
        return;
    }

    copiar_solucao(atual, vizinho, n);
    int p1 = random_l_h(0, n - 1);
    int p2 = random_l_h(0, n - 1);
    while (p2 == p1) {
        p2 = random_l_h(0, n - 1);
    }
    vizinho->genes[p1] = 1 - vizinho->genes[p1];
    vizinho->genes[p2] = 1 - vizinho->genes[p2];
}

void trepa_colinas_a_partir_de(const Instancia *inst, const ConfigPL *cfg,
                               const Solucao *inicial, ResultadoExecucao *res) {
    double t_inicio = tempo_atual_ms();
    memset(res, 0, sizeof(*res));

    Solucao atual;
    Solucao vizinho;
    copiar_solucao(inicial, &atual, inst->n);

    int inv = 0;
    avaliar_solucao(inst, &atual, cfg->estrategia, &inv);
    res->total_avaliadas++;
    res->total_invalidas_geradas += inv;
    registar_se_melhor_valida(&atual, inst->n, res);

    for (int it = 0; it < cfg->num_iteracoes; it++) {
        gera_vizinho(&atual, &vizinho, inst->n, cfg->vizinhanca);
        avaliar_solucao(inst, &vizinho, cfg->estrategia, &inv);
        res->total_avaliadas++;
        res->total_invalidas_geradas += inv;

        int aceita = 0;
        if (vizinho.fitness > atual.fitness) {
            aceita = 1;
        } else if (cfg->aceita_igual && vizinho.fitness == atual.fitness) {
            aceita = 1;
        }

        if (aceita) {
            copiar_solucao(&vizinho, &atual, inst->n);
            registar_se_melhor_valida(&atual, inst->n, res);
        }
    }

    if (!res->tem_valida) {
        copiar_solucao(&atual, &res->melhor_solucao, inst->n);
    }
    res->tempo_ms = tempo_atual_ms() - t_inicio;
}

void trepa_colinas(const Instancia *inst, const ConfigPL *cfg,
                   ResultadoExecucao *res) {
    Solucao inicial;
    gerar_solucao_aleatoria(inst, &inicial);
    trepa_colinas_a_partir_de(inst, cfg, &inicial, res);
}

void recristalizacao_simulada_a_partir_de(const Instancia *inst,
                                          const ConfigPL *cfg,
                                          const Solucao *inicial,
                                          ResultadoExecucao *res) {
    double t_inicio = tempo_atual_ms();
    memset(res, 0, sizeof(*res));

    Solucao atual;
    Solucao vizinho;
    copiar_solucao(inicial, &atual, inst->n);

    int inv = 0;
    avaliar_solucao(inst, &atual, cfg->estrategia, &inv);
    res->total_avaliadas++;
    res->total_invalidas_geradas += inv;
    registar_se_melhor_valida(&atual, inst->n, res);

    double temp = cfg->t_inicial;
    double t_final = (cfg->t_final > 1e-9) ? cfg->t_final : 1e-9;
    double alpha = cfg->fator_arrefecimento;
    int passo_por_temp = (cfg->iter_por_temp > 0) ? cfg->iter_por_temp : 1;
    int max_passos = (cfg->num_iteracoes > 0) ? cfg->num_iteracoes : 100000;
    int passos = 0;

    if (alpha <= 0.0 || alpha >= 1.0) {
        alpha = 0.95;
    }

    while (temp > t_final && passos < max_passos) {
        for (int k = 0; k < passo_por_temp && passos < max_passos; k++) {
            passos++;
            gera_vizinho(&atual, &vizinho, inst->n, cfg->vizinhanca);
            avaliar_solucao(inst, &vizinho, cfg->estrategia, &inv);
            res->total_avaliadas++;
            res->total_invalidas_geradas += inv;

            double delta = vizinho.fitness - atual.fitness;
            int aceita = 0;
            if (delta > 0.0) {
                aceita = 1;
            } else if (delta == 0.0) {
                aceita = cfg->aceita_igual ? 1 : 0;
            } else {
                double prob = exp(delta / temp);
                if (rand_01() < prob) {
                    aceita = 1;
                }
            }

            if (aceita) {
                copiar_solucao(&vizinho, &atual, inst->n);
                registar_se_melhor_valida(&atual, inst->n, res);
            }
        }
        temp *= alpha;
    }

    if (!res->tem_valida) {
        copiar_solucao(&atual, &res->melhor_solucao, inst->n);
    }
    res->tempo_ms = tempo_atual_ms() - t_inicio;
}

void recristalizacao_simulada(const Instancia *inst, const ConfigPL *cfg,
                              ResultadoExecucao *res) {
    Solucao inicial;
    gerar_solucao_aleatoria(inst, &inicial);
    recristalizacao_simulada_a_partir_de(inst, cfg, &inicial, res);
}
