#include "problema.h"
#include "utils.h"

#include <stdio.h>
#include <string.h>

int carregar_instancia(const char *caminho, Instancia *inst) {
    FILE *f = fopen(caminho, "r");
    if (!f) {
        fprintf(stderr, "Erro: nao foi possivel abrir o ficheiro '%s'.\n", caminho);
        return 0;
    }

    memset(inst, 0, sizeof(*inst));

    if (fscanf(f, "%d", &inst->n) != 1 || fscanf(f, "%d", &inst->m) != 1) {
        fprintf(stderr, "Erro: cabecalho N/M invalido em '%s'.\n", caminho);
        fclose(f);
        return 0;
    }

    if (inst->n < 1 || inst->n > MAX_PROJETOS) {
        fprintf(stderr, "Erro: N=%d fora dos limites [1, %d].\n", inst->n, MAX_PROJETOS);
        fclose(f);
        return 0;
    }

    if (inst->m < 0 || inst->m > MAX_INCOMPATIBILIDADES) {
        fprintf(stderr, "Erro: M=%d fora dos limites [0, %d].\n",
                inst->m, MAX_INCOMPATIBILIDADES);
        fclose(f);
        return 0;
    }

    inst->max_beneficio = 0.0;
    for (int i = 0; i < inst->n; i++) {
        if (fscanf(f, "%lf", &inst->beneficios[i]) != 1) {
            fprintf(stderr, "Erro: falha ao ler beneficio do projeto %d.\n", i + 1);
            fclose(f);
            return 0;
        }
        if (inst->beneficios[i] > inst->max_beneficio) {
            inst->max_beneficio = inst->beneficios[i];
        }
    }

    for (int k = 0; k < inst->m; k++) {
        int u = 0;
        int v = 0;
        if (fscanf(f, "%d %d", &u, &v) != 2) {
            fprintf(stderr, "Erro: falha ao ler par incompativel %d.\n", k + 1);
            fclose(f);
            return 0;
        }
        if (u < 1 || u > inst->n || v < 1 || v > inst->n || u == v) {
            fprintf(stderr, "Erro: par incompativel (%d, %d) invalido para N=%d.\n",
                    u, v, inst->n);
            fclose(f);
            return 0;
        }
        inst->pares[k][0] = u - 1;
        inst->pares[k][1] = v - 1;
    }

    fclose(f);
    return 1;
}

void copiar_solucao(const Solucao *origem, Solucao *destino, int n) {
    if (n > 0) {
        memcpy(destino->genes, origem->genes, (size_t)n * sizeof(int));
    }
    destino->beneficio = origem->beneficio;
    destino->conflitos = origem->conflitos;
    destino->valida = origem->valida;
    destino->fitness = origem->fitness;
}

void gerar_solucao_aleatoria(const Instancia *inst, Solucao *sol) {
    memset(sol, 0, sizeof(*sol));
    for (int i = 0; i < inst->n; i++) {
        sol->genes[i] = random_l_h(0, 1);
    }
}

void avaliar_basico(const Instancia *inst, Solucao *sol) {
    double beneficio = 0.0;
    for (int i = 0; i < inst->n; i++) {
        if (sol->genes[i]) {
            beneficio += inst->beneficios[i];
        }
    }

    int conflitos = 0;
    for (int k = 0; k < inst->m; k++) {
        int u = inst->pares[k][0];
        int v = inst->pares[k][1];
        if (sol->genes[u] && sol->genes[v]) {
            conflitos++;
        }
    }

    sol->beneficio = beneficio;
    sol->conflitos = conflitos;
    sol->valida = (conflitos == 0);
    /* Penalizacao por conflito superior ao maior beneficio individual:
     * remover um conflito melhora sempre a fitness face a manter um projeto em excesso. */
    sol->fitness = beneficio - (inst->max_beneficio + 1.0) * (double)conflitos;
}

void reparar_solucao(const Instancia *inst, Solucao *sol) {
    int conflitos_por_projeto[MAX_PROJETOS];

    while (1) {
        int total_conflitos = 0;
        memset(conflitos_por_projeto, 0, (size_t)inst->n * sizeof(int));

        for (int k = 0; k < inst->m; k++) {
            int u = inst->pares[k][0];
            int v = inst->pares[k][1];
            if (sol->genes[u] && sol->genes[v]) {
                conflitos_por_projeto[u]++;
                conflitos_por_projeto[v]++;
                total_conflitos++;
            }
        }

        if (total_conflitos == 0) {
            break;
        }

        int pior_idx = -1;
        double pior_racio = 0.0;
        for (int i = 0; i < inst->n; i++) {
            if (sol->genes[i] && conflitos_por_projeto[i] > 0) {
                double racio = inst->beneficios[i] / (double)conflitos_por_projeto[i];
                if (pior_idx == -1 || racio < pior_racio ||
                    (racio == pior_racio && inst->beneficios[i] < inst->beneficios[pior_idx])) {
                    pior_idx = i;
                    pior_racio = racio;
                }
            }
        }

        if (pior_idx == -1) {
            break;
        }
        sol->genes[pior_idx] = 0;
    }

    avaliar_basico(inst, sol);
}

void avaliar_solucao(const Instancia *inst, Solucao *sol,
                     EstrategiaRestricao estrategia, int *gerada_invalida) {
    avaliar_basico(inst, sol);
    if (gerada_invalida != NULL) {
        *gerada_invalida = (!sol->valida) ? 1 : 0;
    }

    if (estrategia == ESTRAT_REPARACAO && !sol->valida) {
        reparar_solucao(inst, sol);
    }
}

void imprimir_solucao(const Solucao *sol, int n) {
    printf("Beneficio=%.2f | Conflitos=%d | Valida=%s | Vetor=(",
           sol->beneficio, sol->conflitos, sol->valida ? "Sim" : "Nao");
    for (int i = 0; i < n; i++) {
        printf("%d%s", sol->genes[i], (i + 1 < n) ? "," : "");
    }
    printf(")\n");
}
