#include "utils.h"

#include <math.h>
#include <stdlib.h>
#include <time.h>

void init_rand(unsigned int seed) {
    srand(seed);
}

int random_l_h(int min, int max) {
    if (max <= min) {
        return min;
    }
    return min + rand() % (max - min + 1);
}

double rand_01(void) {
    return (double)rand() / ((double)RAND_MAX + 1.0);
}

int flip(double prob) {
    return rand_01() < prob;
}

double tempo_atual_ms(void) {
    return ((double)clock() * 1000.0) / (double)CLOCKS_PER_SEC;
}

void calcular_estatisticas(const double *beneficios_validos, int num_validos,
                           int total_runs, long long total_geradas,
                           long long total_invalidas, double soma_tempos_ms,
                           Estatisticas *est) {
    est->total_execucoes = total_runs;
    est->execucoes_validas = num_validos;
    est->melhor_beneficio = 0.0;
    est->media_beneficio = 0.0;
    est->desvio_padrao = 0.0;

    if (num_validos > 0) {
        double soma = 0.0;
        double melhor = beneficios_validos[0];
        for (int i = 0; i < num_validos; i++) {
            double v = beneficios_validos[i];
            soma += v;
            if (v > melhor) {
                melhor = v;
            }
        }
        double media = soma / (double)num_validos;
        double sq_diff = 0.0;
        for (int i = 0; i < num_validos; i++) {
            double d = beneficios_validos[i] - media;
            sq_diff += d * d;
        }
        est->melhor_beneficio = melhor;
        est->media_beneficio = media;
        est->desvio_padrao = (num_validos > 1)
                                 ? sqrt(sq_diff / (double)(num_validos - 1))
                                 : 0.0;
    }

    est->percentagem_invalidas = (total_geradas > 0)
                                     ? (100.0 * (double)total_invalidas / (double)total_geradas)
                                     : 0.0;
    est->tempo_medio_ms = (total_runs > 0) ? (soma_tempos_ms / (double)total_runs) : 0.0;
}
