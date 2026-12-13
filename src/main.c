#include "experiencias.h"
#include "problema.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

static void garantir_diretorio_pai(const char *caminho) {
    char buf[512];
    snprintf(buf, sizeof(buf), "%s", caminho);

    char *sep1 = strrchr(buf, '/');
    char *sep2 = strrchr(buf, '\\');
    char *sep = (sep1 > sep2) ? sep1 : sep2;
    if (!sep) {
        return;
    }
    *sep = '\0';
    if (buf[0] == '\0') {
        return;
    }
#ifdef _WIN32
    _mkdir(buf);
#else
    mkdir(buf, 0755);
#endif
}

static void mostrar_ajuda(const char *prog) {
    printf("Uso: %s [opcoes]\n", prog);
    printf("Sem argumentos, abre o menu interativo.\n\n");
    printf("Opcoes CLI:\n");
    printf("  --instancia <ficheiro>  Caminho da instancia (padrao: instancias/exemplo_enunciado.txt)\n");
    printf("  --runs <N>              Numero de execucoes independentes (padrao: 10)\n");
    printf("  --seed <S>              Semente aleatoria base (padrao: 42)\n");
    printf("  --estudo <grupo>        todos | pl | ag | hibridos (padrao: todos)\n");
    printf("  --csv <ficheiro>        CSV de resumo (padrao: resultados/estudo_resumo.csv)\n");
    printf("  --help                  Mostra esta mensagem\n");
}

static TipoEstudo ler_estudo(const char *s) {
    if (strcmp(s, "pl") == 0) return ESTUDO_PL;
    if (strcmp(s, "ag") == 0) return ESTUDO_AG;
    if (strcmp(s, "hibridos") == 0) return ESTUDO_HIBRIDOS;
    return ESTUDO_TODOS;
}

static const char *extrair_nome_ficheiro(const char *caminho) {
    const char *s1 = strrchr(caminho, '/');
    const char *s2 = strrchr(caminho, '\\');
    const char *s = (s1 > s2) ? s1 : s2;
    return s ? (s + 1) : caminho;
}

static void limpar_linha(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' ||
                       s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
}

static void construir_csv_instancia(const char *nome_inst, char *out,
                                    size_t out_sz) {
    char base[128];
    snprintf(base, sizeof(base), "%s", nome_inst);
    char *dot = strrchr(base, '.');
    if (dot != NULL) {
        *dot = '\0';
    }
    snprintf(out, out_sz, "resultados/estudo_%s.csv", base);
}

static int executar_menu_interativo(void) {
    char caminho_inst[256] = "instancias/exemplo_enunciado.txt";
    char entrada[256];

    printf("==================================================\n");
    printf("  TP2 IIA - Selecao de Projetos Incompativeis\n");
    printf("==================================================\n");
    printf("Ficheiro da instancia [Enter = %s]: ", caminho_inst);
    if (fgets(entrada, sizeof(entrada), stdin) != NULL) {
        limpar_linha(entrada);
        if (entrada[0] != '\0') {
            snprintf(caminho_inst, sizeof(caminho_inst), "%s", entrada);
        }
    }

    Instancia inst;
    if (!carregar_instancia(caminho_inst, &inst)) {
        return 1;
    }
    printf("Instancia carregada: %s (N=%d projetos, M=%d incompatibilidades)\n",
           extrair_nome_ficheiro(caminho_inst), inst.n, inst.m);

    int opcao = -1;
    while (opcao != 0) {
        printf("\n--- Menu ---\n");
        printf("1. Trepa-Colinas First-Choice (10 runs)\n");
        printf("2. Recristalizacao Simulada (10 runs)\n");
        printf("3. Algoritmo Genetico (10 runs)\n");
        printf("4. Hibrido 1: AG + Pos-otimizacao PL (10 runs)\n");
        printf("5. Hibrido 2: Memetico AG + PL periodica (10 runs)\n");
        printf("6. Executar Estudo Experimental Completo (gera CSVs)\n");
        printf("0. Sair\n");
        printf("Opcao: ");

        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            break;
        }
        opcao = atoi(entrada);

        if (opcao >= 1 && opcao <= 5) {
            executar_demo_interativa(&inst, opcao, 10, 42);
        } else if (opcao == 6) {
            char csv[256];
            const char *nome_inst = extrair_nome_ficheiro(caminho_inst);
            construir_csv_instancia(nome_inst, csv, sizeof(csv));
            garantir_diretorio_pai(csv);
            executar_estudo_experimental(&inst, nome_inst,
                                         10, 42, csv, ESTUDO_TODOS);
        } else if (opcao != 0) {
            printf("Opcao invalida.\n");
        }
    }

    return 0;
}

int main(int argc, char **argv) {
    if (argc == 1) {
        return executar_menu_interativo();
    }

    const char *caminho_inst = "instancias/exemplo_enunciado.txt";
    const char *caminho_csv = "resultados/estudo_resumo.csv";
    int num_runs = 10;
    unsigned int seed_base = 42;
    TipoEstudo estudo = ESTUDO_TODOS;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            mostrar_ajuda(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--instancia") == 0 && i + 1 < argc) {
            caminho_inst = argv[++i];
        } else if (strcmp(argv[i], "--runs") == 0 && i + 1 < argc) {
            num_runs = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            seed_base = (unsigned int)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--estudo") == 0 && i + 1 < argc) {
            estudo = ler_estudo(argv[++i]);
        } else if (strcmp(argv[i], "--csv") == 0 && i + 1 < argc) {
            caminho_csv = argv[++i];
        } else {
            fprintf(stderr, "Opcao desconhecida ou incompleta: %s\n", argv[i]);
            mostrar_ajuda(argv[0]);
            return 1;
        }
    }

    Instancia inst;
    if (!carregar_instancia(caminho_inst, &inst)) {
        return 1;
    }

    garantir_diretorio_pai(caminho_csv);

    executar_estudo_experimental(&inst, extrair_nome_ficheiro(caminho_inst),
                                 num_runs, seed_base, caminho_csv, estudo);
    return 0;
}
