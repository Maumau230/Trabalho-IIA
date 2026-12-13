#ifndef HIBRIDOS_H
#define HIBRIDOS_H

#include "algoritmo_genetico.h"
#include "pesquisa_local.h"
#include "problema.h"

typedef struct {
    ConfigAG ag;
    ConfigPL pl;
    int usar_sa_na_pl;         /* 0 = Trepa-Colinas, 1 = Recristalizacao Simulada */
    int num_individuos_pl;     /* Quantos melhores individuos refinar com PL */
    int intervalo_geracoes_pl; /* Intervalo de geracoes no Hibrido 2 (memetico) */
} ConfigHibrido;

/* Abordagem Hibrida 1 (Pos-otimizacao): executa o AG e no fim aplica
 * Pesquisa Local aos melhores individuos da populacao final. */
void hibrido_pos_otimizacao(const Instancia *inst, const ConfigHibrido *cfg,
                            ResultadoExecucao *res);

/* Abordagem Hibrida 2 (Memetica): durante a evolucao do AG, aplica Pesquisa Local
 * periodicamente aos melhores individuos e guarda os melhoramentos na populacao. */
void hibrido_memetico(const Instancia *inst, const ConfigHibrido *cfg,
                      ResultadoExecucao *res);

#endif /* HIBRIDOS_H */
