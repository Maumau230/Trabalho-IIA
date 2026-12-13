#ifndef PROBLEMA_H
#define PROBLEMA_H

#define MAX_PROJETOS 500
#define MAX_INCOMPATIBILIDADES 2000

typedef enum {
    ESTRAT_PENALIZACAO = 0,
    ESTRAT_REPARACAO = 1
} EstrategiaRestricao;

typedef struct {
    int n;
    int m;
    double beneficios[MAX_PROJETOS];
    int pares[MAX_INCOMPATIBILIDADES][2];
    double max_beneficio;
} Instancia;

typedef struct {
    int genes[MAX_PROJETOS];
    double beneficio;
    int conflitos;
    int valida;
    double fitness;
} Solucao;

/* Carrega uma instancia a partir de ficheiro. Devolve 1 em sucesso, 0 em erro. */
int carregar_instancia(const char *caminho, Instancia *inst);

/* Copia os campos e os primeiros n genes de origem para destino. */
void copiar_solucao(const Solucao *origem, Solucao *destino, int n);

/* Gera um vetor binario aleatorio de n posicoes (0 ou 1). */
void gerar_solucao_aleatoria(const Instancia *inst, Solucao *sol);

/* Calcula beneficio, numero de conflitos, validade e fitness penalizado. */
void avaliar_basico(const Instancia *inst, Solucao *sol);

/* Repara uma solucao invalida removendo projetos em conflito de forma gulosa
 * (menor racio beneficio / numero de conflitos ativos). */
void reparar_solucao(const Instancia *inst, Solucao *sol);

/* Avalia a solucao aplicando penalizacao ou reparacao.
 * Se gerada_invalida != NULL, regista se a solucao era invalida antes da reparacao. */
void avaliar_solucao(const Instancia *inst, Solucao *sol,
                     EstrategiaRestricao estrategia, int *gerada_invalida);

/* Imprime uma solucao de forma legivel no stdout. */
void imprimir_solucao(const Solucao *sol, int n);

#endif /* PROBLEMA_H */
