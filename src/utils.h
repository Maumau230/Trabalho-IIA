#ifndef UTILS_H
#define UTILS_H

typedef struct {
    int total_execucoes;
    int execucoes_validas;
    double melhor_beneficio;
    double media_beneficio;
    double desvio_padrao;
    double percentagem_invalidas;
    double tempo_medio_ms;
} Estatisticas;

void init_rand(unsigned int seed);
int random_l_h(int min, int max);
double rand_01(void);
int flip(double prob);
double tempo_atual_ms(void);

void calcular_estatisticas(const double *beneficios_validos, int num_validos,
                           int total_runs, long long total_geradas,
                           long long total_invalidas, double soma_tempos_ms,
                           Estatisticas *est);

#endif /* UTILS_H */
