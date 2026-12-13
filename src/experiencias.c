#include "experiencias.h"
#include "algoritmo_genetico.h"
#include "hibridos.h"
#include "pesquisa_local.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    MODO_TC = 0,
    MODO_RS = 1,
    MODO_AG = 2,
    MODO_H1 = 3,
    MODO_H2 = 4
} ModoExecucao;

typedef struct {
    const char *grupo;
    const char *nome;
    TipoEstudo categoria;
    ModoExecucao modo;
    ConfigPL pl;
    ConfigAG ag;
    ConfigHibrido hib;
} ExperienciaItem;

static void construir_caminho_detalhado(const char *csv_resumo, char *out,
                                        size_t out_sz) {
    const char *dot = strrchr(csv_resumo, '.');
    if (dot != NULL) {
        size_t prefix_len = (size_t)(dot - csv_resumo);
        if (prefix_len + 16 < out_sz) {
            snprintf(out, out_sz, "%.*s_detalhado%s", (int)prefix_len,
                     csv_resumo, dot);
            return;
        }
    }
    snprintf(out, out_sz, "%s_detalhado.csv", csv_resumo);
}

static ConfigPL criar_pl_base(int viz, EstrategiaRestricao est) {
    ConfigPL pl;
    pl.num_iteracoes = 2000;
    pl.vizinhanca = viz;
    pl.aceita_igual = 1;
    pl.estrategia = est;
    pl.t_inicial = 100.0;
    pl.t_final = 0.01;
    pl.fator_arrefecimento = 0.95;
    pl.iter_por_temp = 20;
    return pl;
}

static ConfigAG criar_ag_base(TipoSelecao sel, TipoRecombinacao rec,
                              TipoMutacao mut, EstrategiaRestricao est) {
    ConfigAG ag;
    ag.pop_size = 60;
    ag.num_geracoes = 100;
    ag.prob_recomb = 0.70;
    ag.prob_mut = (mut == MUT_BINARIA) ? 0.02 : 0.15;
    ag.tamanho_torneio = 3;
    ag.selecao = sel;
    ag.recombinacao = rec;
    ag.mutacao = mut;
    ag.estrategia = est;
    ag.elitismo = 1;
    return ag;
}

static ConfigHibrido criar_hibrido_base(int eh_memetico) {
    ConfigHibrido h;
    h.ag = criar_ag_base(SEL_TORNEIO, REC_UNIFORME, MUT_BINARIA, ESTRAT_REPARACAO);
    h.pl = criar_pl_base(2, ESTRAT_REPARACAO);
    h.usar_sa_na_pl = 0;
    if (eh_memetico) {
        h.pl.num_iteracoes = 400;
        h.num_individuos_pl = 3;
        h.intervalo_geracoes_pl = 10;
    } else {
        h.pl.num_iteracoes = 1500;
        h.num_individuos_pl = 5;
        h.intervalo_geracoes_pl = 10;
    }
    return h;
}

static void executar_item(const Instancia *inst, const ExperienciaItem *item,
                          ResultadoExecucao *res) {
    switch (item->modo) {
        case MODO_TC:
            trepa_colinas(inst, &item->pl, res);
            break;
        case MODO_RS:
            recristalizacao_simulada(inst, &item->pl, res);
            break;
        case MODO_AG:
            algoritmo_genetico(inst, &item->ag, res);
            break;
        case MODO_H1:
            hibrido_pos_otimizacao(inst, &item->hib, res);
            break;
        case MODO_H2:
            hibrido_memetico(inst, &item->hib, res);
            break;
    }
}

static void adicionar_pl(ExperienciaItem *lista, int *n, const char *grupo,
                         const char *nome, ModoExecucao modo, ConfigPL pl) {
    lista[*n].grupo = grupo;
    lista[*n].nome = nome;
    lista[*n].categoria = ESTUDO_PL;
    lista[*n].modo = modo;
    lista[*n].pl = pl;
    (*n)++;
}

static void adicionar_ag(ExperienciaItem *lista, int *n, const char *grupo,
                         const char *nome, ConfigAG ag) {
    lista[*n].grupo = grupo;
    lista[*n].nome = nome;
    lista[*n].categoria = ESTUDO_AG;
    lista[*n].modo = MODO_AG;
    lista[*n].ag = ag;
    (*n)++;
}

static int montar_suite_experiencias(ExperienciaItem *itens) {
    int n = 0;

    /* =====================================================================
     * 6.1 PESQUISA LOCAL (variacao controlada de 1 fator de cada vez)
     * ===================================================================== */
    ConfigPL tc_base = criar_pl_base(1, ESTRAT_REPARACAO);

    /* Numero de iteracoes */
    ConfigPL tc_500 = tc_base;
    tc_500.num_iteracoes = 500;
    adicionar_pl(itens, &n, "PL_TC_Iteracoes", "TC_Iter500", MODO_TC, tc_500);
    adicionar_pl(itens, &n, "PL_TC_Iteracoes", "TC_Iter2000", MODO_TC, tc_base);
    ConfigPL tc_5000 = tc_base;
    tc_5000.num_iteracoes = 5000;
    adicionar_pl(itens, &n, "PL_TC_Iteracoes", "TC_Iter5000", MODO_TC, tc_5000);

    /* Aceitacao de igualdade */
    ConfigPL tc_estrito = tc_base;
    tc_estrito.aceita_igual = 0;
    adicionar_pl(itens, &n, "PL_TC_AceitaIgual", "TC_AceitaIgual_Nao", MODO_TC, tc_estrito);
    adicionar_pl(itens, &n, "PL_TC_AceitaIgual", "TC_AceitaIgual_Sim", MODO_TC, tc_base);

    /* Comparacao de vizinhancas */
    adicionar_pl(itens, &n, "PL_TC_Vizinhanca", "TC_V1_BitFlip", MODO_TC, tc_base);
    adicionar_pl(itens, &n, "PL_TC_Vizinhanca", "TC_V2_Raio2", MODO_TC,
                 criar_pl_base(2, ESTRAT_REPARACAO));

    /* Comparacao de restricoes */
    adicionar_pl(itens, &n, "PL_TC_Restricoes", "TC_Penalizacao", MODO_TC,
                 criar_pl_base(1, ESTRAT_PENALIZACAO));
    adicionar_pl(itens, &n, "PL_TC_Restricoes", "TC_Reparacao", MODO_TC, tc_base);

    /* Recristalizacao Simulada */
    ConfigPL rs_base = criar_pl_base(1, ESTRAT_REPARACAO);

    ConfigPL rs_t10 = rs_base;
    rs_t10.t_inicial = 10.0;
    adicionar_pl(itens, &n, "PL_RS_TempInicial", "RS_Tini10", MODO_RS, rs_t10);
    adicionar_pl(itens, &n, "PL_RS_TempInicial", "RS_Tini100", MODO_RS, rs_base);
    ConfigPL rs_t500 = rs_base;
    rs_t500.t_inicial = 500.0;
    adicionar_pl(itens, &n, "PL_RS_TempInicial", "RS_Tini500", MODO_RS, rs_t500);

    ConfigPL rs_tf01 = rs_base;
    rs_tf01.t_final = 0.1;
    adicionar_pl(itens, &n, "PL_RS_TempFinal", "RS_Tfim0.1", MODO_RS, rs_tf01);
    adicionar_pl(itens, &n, "PL_RS_TempFinal", "RS_Tfim0.01", MODO_RS, rs_base);
    ConfigPL rs_tf0001 = rs_base;
    rs_tf0001.t_final = 0.001;
    adicionar_pl(itens, &n, "PL_RS_TempFinal", "RS_Tfim0.001", MODO_RS, rs_tf0001);

    ConfigPL rs_a90 = rs_base;
    rs_a90.fator_arrefecimento = 0.90;
    adicionar_pl(itens, &n, "PL_RS_Arrefecimento", "RS_Alpha0.90", MODO_RS, rs_a90);
    adicionar_pl(itens, &n, "PL_RS_Arrefecimento", "RS_Alpha0.95", MODO_RS, rs_base);
    ConfigPL rs_a99 = rs_base;
    rs_a99.fator_arrefecimento = 0.99;
    adicionar_pl(itens, &n, "PL_RS_Arrefecimento", "RS_Alpha0.99", MODO_RS, rs_a99);

    adicionar_pl(itens, &n, "PL_RS_Viz_Restr", "RS_V1_Reparacao", MODO_RS, rs_base);
    adicionar_pl(itens, &n, "PL_RS_Viz_Restr", "RS_V2_Reparacao", MODO_RS,
                 criar_pl_base(2, ESTRAT_REPARACAO));
    adicionar_pl(itens, &n, "PL_RS_Viz_Restr", "RS_V1_Penalizacao", MODO_RS,
                 criar_pl_base(1, ESTRAT_PENALIZACAO));

    /* =====================================================================
     * 6.2 ALGORITMO GENETICO (variacao controlada de 1 fator de cada vez)
     * ===================================================================== */
    ConfigAG ag_base = criar_ag_base(SEL_TORNEIO, REC_UM_PONTO, MUT_BINARIA,
                                     ESTRAT_REPARACAO);

    ConfigAG ag_p30 = ag_base;
    ag_p30.pop_size = 30;
    adicionar_ag(itens, &n, "AG_Populacao", "AG_Pop30", ag_p30);
    adicionar_ag(itens, &n, "AG_Populacao", "AG_Pop60", ag_base);
    ConfigAG ag_p100 = ag_base;
    ag_p100.pop_size = 100;
    adicionar_ag(itens, &n, "AG_Populacao", "AG_Pop100", ag_p100);

    ConfigAG ag_pr50 = ag_base;
    ag_pr50.prob_recomb = 0.50;
    adicionar_ag(itens, &n, "AG_ProbRecomb", "AG_Pr0.50", ag_pr50);
    adicionar_ag(itens, &n, "AG_ProbRecomb", "AG_Pr0.70", ag_base);
    ConfigAG ag_pr90 = ag_base;
    ag_pr90.prob_recomb = 0.90;
    adicionar_ag(itens, &n, "AG_ProbRecomb", "AG_Pr0.90", ag_pr90);

    ConfigAG ag_pm005 = ag_base;
    ag_pm005.prob_mut = 0.005;
    adicionar_ag(itens, &n, "AG_ProbMut", "AG_Pm0.005", ag_pm005);
    adicionar_ag(itens, &n, "AG_ProbMut", "AG_Pm0.02", ag_base);
    ConfigAG ag_pm05 = ag_base;
    ag_pm05.prob_mut = 0.05;
    adicionar_ag(itens, &n, "AG_ProbMut", "AG_Pm0.05", ag_pm05);

    adicionar_ag(itens, &n, "AG_Selecao", "AG_Sel_Torneio", ag_base);
    ConfigAG ag_roleta = ag_base;
    ag_roleta.selecao = SEL_ROLETA;
    adicionar_ag(itens, &n, "AG_Selecao", "AG_Sel_Roleta", ag_roleta);

    adicionar_ag(itens, &n, "AG_Recombinacao", "AG_Rec_1Ponto", ag_base);
    ConfigAG ag_unif = ag_base;
    ag_unif.recombinacao = REC_UNIFORME;
    adicionar_ag(itens, &n, "AG_Recombinacao", "AG_Rec_Uniforme", ag_unif);

    adicionar_ag(itens, &n, "AG_Mutacao", "AG_Mut_Binaria", ag_base);
    ConfigAG ag_troca = ag_base;
    ag_troca.mutacao = MUT_TROCA;
    ag_troca.prob_mut = 0.15;
    adicionar_ag(itens, &n, "AG_Mutacao", "AG_Mut_Troca", ag_troca);

    ConfigAG ag_penal = ag_base;
    ag_penal.estrategia = ESTRAT_PENALIZACAO;
    adicionar_ag(itens, &n, "AG_Restricoes", "AG_Penalizacao", ag_penal);
    adicionar_ag(itens, &n, "AG_Restricoes", "AG_Reparacao", ag_base);

    /* =====================================================================
     * 6.3 COMPARACAO FINAL (Melhor PL, Melhor AG e 2 Abordagens Hibridas)
     * ===================================================================== */
    itens[n].grupo = "Comparacao_Final";
    itens[n].nome = "Final_TrepaColinas";
    itens[n].categoria = ESTUDO_HIBRIDOS;
    itens[n].modo = MODO_TC;
    itens[n++].pl = criar_pl_base(2, ESTRAT_REPARACAO);

    itens[n].grupo = "Comparacao_Final";
    itens[n].nome = "Final_RecristSimulada";
    itens[n].categoria = ESTUDO_HIBRIDOS;
    itens[n].modo = MODO_RS;
    itens[n++].pl = criar_pl_base(2, ESTRAT_REPARACAO);

    itens[n].grupo = "Comparacao_Final";
    itens[n].nome = "Final_AG";
    itens[n].categoria = ESTUDO_HIBRIDOS;
    itens[n].modo = MODO_AG;
    itens[n++].ag = criar_ag_base(SEL_TORNEIO, REC_UNIFORME, MUT_BINARIA,
                                  ESTRAT_REPARACAO);

    itens[n].grupo = "Comparacao_Final";
    itens[n].nome = "Final_Hibrido1_PosTC";
    itens[n].categoria = ESTUDO_HIBRIDOS;
    itens[n].modo = MODO_H1;
    itens[n++].hib = criar_hibrido_base(0);

    itens[n].grupo = "Comparacao_Final";
    itens[n].nome = "Final_Hibrido2_Memetico";
    itens[n].categoria = ESTUDO_HIBRIDOS;
    itens[n].modo = MODO_H2;
    itens[n++].hib = criar_hibrido_base(1);

    return n;
}

static void correr_conjunto_runs(const Instancia *inst,
                                 const char *nome_instancia,
                                 const ExperienciaItem *item,
                                 int num_runs,
                                 unsigned int seed_base,
                                 FILE *f_resumo,
                                 FILE *f_detalhe,
                                 double *beneficios_validos,
                                 Solucao *melhor_global,
                                 int *tem_melhor_global) {
    int num_validos = 0;
    long long total_geradas = 0;
    long long total_invalidas = 0;
    double soma_tempos = 0.0;

    if (tem_melhor_global) {
        *tem_melhor_global = 0;
    }

    for (int r = 0; r < num_runs; r++) {
        unsigned int seed = seed_base + (unsigned int)r;
        init_rand(seed);

        ResultadoExecucao res;
        executar_item(inst, item, &res);

        total_geradas += res.total_avaliadas;
        total_invalidas += res.total_invalidas_geradas;
        soma_tempos += res.tempo_ms;

        if (res.tem_valida) {
            beneficios_validos[num_validos++] = res.melhor_solucao.beneficio;
            if (melhor_global && tem_melhor_global) {
                if (!(*tem_melhor_global) ||
                    res.melhor_solucao.beneficio > melhor_global->beneficio) {
                    copiar_solucao(&res.melhor_solucao, melhor_global, inst->n);
                    *tem_melhor_global = 1;
                }
            }
        }

        if (f_detalhe) {
            fprintf(f_detalhe, "%s,%s,%s,%d,%u,%d,%.4f,%d,%lld,%lld,%.4f\n",
                    nome_instancia, item->grupo, item->nome, r + 1, seed,
                    res.tem_valida ? 1 : 0,
                    res.tem_valida ? res.melhor_solucao.beneficio : 0.0,
                    res.melhor_solucao.conflitos,
                    res.total_avaliadas,
                    res.total_invalidas_geradas,
                    res.tempo_ms);
        }
    }

    Estatisticas est;
    calcular_estatisticas(beneficios_validos, num_validos, num_runs,
                          total_geradas, total_invalidas, soma_tempos, &est);

    if (est.execucoes_validas > 0) {
        printf("%-19s | %-24s | %3d/%-3d | %9.2f | %9.2f | %8.2f | %7.2f%% | %8.2f\n",
               item->grupo, item->nome,
               est.execucoes_validas, est.total_execucoes,
               est.melhor_beneficio, est.media_beneficio, est.desvio_padrao,
               est.percentagem_invalidas, est.tempo_medio_ms);
    } else {
        printf("%-19s | %-24s | %3d/%-3d | %9s | %9s | %8s | %7.2f%% | %8.2f\n",
               item->grupo, item->nome,
               est.execucoes_validas, est.total_execucoes,
               "N/A", "N/A", "N/A",
               est.percentagem_invalidas, est.tempo_medio_ms);
    }

    if (f_resumo) {
        fprintf(f_resumo, "%s,%s,%s,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                nome_instancia, item->grupo, item->nome,
                est.total_execucoes, est.execucoes_validas,
                est.melhor_beneficio, est.media_beneficio, est.desvio_padrao,
                est.percentagem_invalidas, est.tempo_medio_ms);
    }
}

void executar_estudo_experimental(const Instancia *inst,
                                  const char *nome_instancia,
                                  int num_runs,
                                  unsigned int seed_base,
                                  const char *ficheiro_csv,
                                  TipoEstudo estudo) {
    if (num_runs < 1) {
        num_runs = 10;
    }

    ExperienciaItem itens[64];
    memset(itens, 0, sizeof(itens));
    int n_itens = montar_suite_experiencias(itens);

    FILE *f_resumo = NULL;
    FILE *f_detalhe = NULL;
    char caminho_det[512] = "";
    if (ficheiro_csv != NULL && ficheiro_csv[0] != '\0') {
        f_resumo = fopen(ficheiro_csv, "w");
        if (f_resumo) {
            fprintf(f_resumo,
                    "Instancia,Grupo,Metodo,Runs,Validas,MelhorBeneficio,"
                    "MediaBeneficio,DesvioPadrao,PctInvalidas,TempoMedioMs\n");
        } else {
            fprintf(stderr, "Aviso: nao foi possivel criar '%s'.\n", ficheiro_csv);
        }

        construir_caminho_detalhado(ficheiro_csv, caminho_det, sizeof(caminho_det));
        f_detalhe = fopen(caminho_det, "w");
        if (f_detalhe) {
            fprintf(f_detalhe,
                    "Instancia,Grupo,Metodo,Run,Seed,Valida,Beneficio,"
                    "Conflitos,Avaliadas,InvalidasGeradas,TempoMs\n");
        }
    }

    double *beneficios_validos = (double *)malloc((size_t)num_runs * sizeof(double));
    if (!beneficios_validos) {
        fprintf(stderr, "Erro: memoria insuficiente para resultados.\n");
        if (f_resumo) fclose(f_resumo);
        if (f_detalhe) fclose(f_detalhe);
        return;
    }

    printf("\n=== Estudo Experimental TP2 ===\n");
    printf("Instancia: %s (N=%d, M=%d) | Runs=%d | Seed base=%u\n\n",
           nome_instancia, inst->n, inst->m, num_runs, seed_base);
    printf("%-19s | %-24s | %7s | %9s | %9s | %8s | %8s | %8s\n",
           "Grupo", "Metodo", "Validas", "Melhor", "Media", "DesvPad", "%Inval", "Tempo");
    printf("--------------------+--------------------------+---------+-----------+-----------+----------+----------+---------\n");

    for (int idx = 0; idx < n_itens; idx++) {
        if (estudo != ESTUDO_TODOS && itens[idx].categoria != estudo) {
            continue;
        }
        correr_conjunto_runs(inst, nome_instancia, &itens[idx], num_runs,
                             seed_base, f_resumo, f_detalhe,
                             beneficios_validos, NULL, NULL);
    }

    free(beneficios_validos);
    if (f_resumo) {
        fclose(f_resumo);
        printf("\nCSV resumo:    %s\n", ficheiro_csv);
    }
    if (f_detalhe) {
        fclose(f_detalhe);
        printf("CSV detalhado: %s\n", caminho_det);
    }
}

void executar_demo_interativa(const Instancia *inst, int opcao,
                              int num_runs, unsigned int seed_base) {
    if (num_runs < 1) {
        num_runs = 10;
    }

    ExperienciaItem item;
    memset(&item, 0, sizeof(item));

    switch (opcao) {
        case 1:
            item.grupo = "Demo";
            item.nome = "Trepa_Colinas_V2_Rep";
            item.modo = MODO_TC;
            item.pl = criar_pl_base(2, ESTRAT_REPARACAO);
            break;
        case 2:
            item.grupo = "Demo";
            item.nome = "Recrist_Simulada_V2_Rep";
            item.modo = MODO_RS;
            item.pl = criar_pl_base(2, ESTRAT_REPARACAO);
            break;
        case 3:
            item.grupo = "Demo";
            item.nome = "AG_Torneio_Unif_Rep";
            item.modo = MODO_AG;
            item.ag = criar_ag_base(SEL_TORNEIO, REC_UNIFORME, MUT_BINARIA,
                                    ESTRAT_REPARACAO);
            break;
        case 4:
            item.grupo = "Demo";
            item.nome = "Hibrido1_PosTC";
            item.modo = MODO_H1;
            item.hib = criar_hibrido_base(0);
            break;
        case 5:
            item.grupo = "Demo";
            item.nome = "Hibrido2_Memetico";
            item.modo = MODO_H2;
            item.hib = criar_hibrido_base(1);
            break;
        default:
            fprintf(stderr, "Opcao invalida.\n");
            return;
    }

    double *beneficios_validos = (double *)malloc((size_t)num_runs * sizeof(double));
    if (!beneficios_validos) {
        fprintf(stderr, "Erro: memoria insuficiente.\n");
        return;
    }

    printf("\n%-19s | %-24s | %7s | %9s | %9s | %8s | %8s | %8s\n",
           "Grupo", "Metodo", "Validas", "Melhor", "Media", "DesvPad", "%Inval", "Tempo");
    printf("--------------------+--------------------------+---------+-----------+-----------+----------+----------+---------\n");

    Solucao melhor_global;
    int tem_melhor = 0;
    correr_conjunto_runs(inst, "Instancia", &item, num_runs, seed_base,
                         NULL, NULL, beneficios_validos,
                         &melhor_global, &tem_melhor);

    if (tem_melhor) {
        printf("\nMelhor solucao valida encontrada:\n");
        if (inst->n <= 40) {
            imprimir_solucao(&melhor_global, inst->n);
        } else {
            int selecionados = 0;
            for (int i = 0; i < inst->n; i++) {
                selecionados += melhor_global.genes[i];
            }
            printf("Beneficio=%.2f | Conflitos=%d | Projetos selecionados=%d/%d\n",
                   melhor_global.beneficio, melhor_global.conflitos,
                   selecionados, inst->n);
        }
    } else {
        printf("\nNenhuma solucao valida encontrada.\n");
    }

    free(beneficios_validos);
}
