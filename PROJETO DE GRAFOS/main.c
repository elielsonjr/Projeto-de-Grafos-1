#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <ctype.h>

/* definicoes de macros em letras minusculas para respeitar a regra de caixa baixa */
/* codigos de cores ansi em letras minusculas */
#define clr_reset   "\033[0m"
#define clr_negrito "\033[1m"
#define clr_ciano   "\033[1;36m"
#define clr_verde   "\033[1;32m"
#define clr_amarelo "\033[1;33m"
#define clr_vermelho "\033[1;31m"
#define clr_azul    "\033[1;34m"

/* estrutura de dados para representar uma aresta */
struct aresta {
    int aresta_esquerda; /* indice do vertice esquerdo (1-based) */
    int aresta_direita;  /* indice do vertice direito (1-based) */
};

/* estrutura de dados para a matriz de adjacencia */
struct matriz {
    int** dados;
    int linhas;
    int colunas;
};

/* estrutura auxiliar para concatenacao eficiente de strings (stringbuilder) */
struct stringbuilder {
    char* data;
    size_t len;
    size_t cap;
};

/* --- prototipos das funcoes --- */
struct aresta criar_aresta(int esq, int dir);
void obter_nome_aresta(struct aresta aresta, char* buffer, size_t tamanho_buffer);
struct matriz criar_matriz(int linhas, int colunas);
void desalocar_matriz(struct matriz* m);
int contar_numeros_na_linha(const char* linha);
struct matriz ler_matriz_de_arquivo(const char* nome_arquivo, char* erro_buffer, size_t tamanho_erro);
void sb_init(struct stringbuilder* sb);
void sb_append(struct stringbuilder* sb, const char* str);
char* sb_to_string_and_free(struct stringbuilder* sb);
char* converter_grafo_de_aresta(struct matriz m);
void imprimir_matriz_com_rotulos(struct matriz m);
void limpar_buffer();

/* --- implementacao das funcoes em letras minusculas --- */

/* cria uma aresta e converte os indices 0-based para 1-based */
struct aresta criar_aresta(int esq, int dir) {
    struct aresta a;
    a.aresta_esquerda = esq + 1;
    a.aresta_direita = dir + 1;
    return a;
}

/* escreve o nome formatado da aresta como a(i,j) no buffer */
void obter_nome_aresta(struct aresta aresta, char* buffer, size_t tamanho_buffer) {
    if (buffer != NULL && tamanho_buffer > 0) {
        snprintf(buffer, tamanho_buffer, "A(%d,%d)", aresta.aresta_esquerda, aresta.aresta_direita);
    }
}

/* aloca memoria dinamicamente para uma matriz */
struct matriz criar_matriz(int linhas, int colunas) {
    struct matriz m;
    m.linhas = linhas;
    m.colunas = colunas;
    if (linhas <= 0 || colunas <= 0) {
        m.dados = NULL;
        return m;
    }
    /* complexidade: o(l) - aloca o vetor de ponteiros para as linhas */
    m.dados = (int**)malloc(linhas * sizeof(int*));
    /* complexidade: o(l * c) - inicializa cada elemento com zero via calloc */
    for (int i = 0; i < linhas; i++) {
        m.dados[i] = (int*)calloc(colunas, sizeof(int));
    }
    return m;
}

/* libera a memoria dinamicamente alocada da matriz */
void desalocar_matriz(struct matriz* m) {
    if (m == NULL || m->dados == NULL) return;
    /* complexidade: o(l) - libera o vetor de dados de cada linha */
    for (int i = 0; i < m->linhas; i++) {
        free(m->dados[i]);
    }
    free(m->dados);
    m->dados = NULL;
    m->linhas = 0;
    m->colunas = 0;
}

/* conta a quantidade de numeros separados por espacos em uma string */
int contar_numeros_na_linha(const char* linha) {
    int contagem = 0;
    int no_numero = 0;
    /* complexidade: o(s) - onde s e o comprimento dos caracteres da string */
    while (*linha) {
        if (isspace((unsigned char)*linha)) {
            no_numero = 0;
        } else {
            if (!no_numero) {
                contagem++;
                no_numero = 1;
            }
        }
        linha++;
    }
    return contagem;
}

/* le o arquivo txt contendo a matriz de adjacencia e preenche a estrutura */
struct matriz ler_matriz_de_arquivo(const char* nome_arquivo, char* erro_buffer, size_t tamanho_erro) {
    char caminho[512];
    size_t len = strlen(nome_arquivo);

    /* garante a extensao .txt automaticamente sem que o usuario precise digita-la */
    if (len >= 4 && strcmp(nome_arquivo + len - 4, ".txt") == 0) {
        snprintf(caminho, sizeof(caminho), "%s", nome_arquivo);
    } else {
        snprintf(caminho, sizeof(caminho), "%s.txt", nome_arquivo);
    }

    FILE* file = fopen(caminho, "r");
    if (!file) {
        if (erro_buffer && tamanho_erro > 0) {
            snprintf(erro_buffer, tamanho_erro, "erro ao ler arquivo \"%s\": arquivo nao encontrado.", caminho);
        }
        return criar_matriz(0, 0);
    }

    /* primeira passagem: contar linhas e colunas para alocacao dinamica */
    /* complexidade da leitura e contagem: o(l * c) onde l e linhas e c e colunas */
    char buffer_linha[4096];
    int contagem_linhas = 0;
    int contagem_colunas = 0;

    while (fgets(buffer_linha, sizeof(buffer_linha), file)) {
        int num_na_linha = contar_numeros_na_linha(buffer_linha);
        if (num_na_linha > 0) {
            contagem_linhas++;
            if (num_na_linha > contagem_colunas) {
                contagem_colunas = num_na_linha;
            }
        }
    }

    if (contagem_linhas == 0 || contagem_colunas == 0) {
        fclose(file);
        if (erro_buffer && tamanho_erro > 0) {
            snprintf(erro_buffer, tamanho_erro, "erro ao ler arquivo \"%s\": arquivo vazio ou invalido.", caminho);
        }
        return criar_matriz(0, 0);
    }

    /* segunda passagem: alocar e ler os dados de fato */
    rewind(file);
    struct matriz m = criar_matriz(contagem_linhas, contagem_colunas);
    int linha_atual = 0;

    /* complexidade do preenchimento da matriz: o(l * c) - dois loops aninhados implicitamente pelo strtok */
    while (fgets(buffer_linha, sizeof(buffer_linha), file) && linha_atual < contagem_linhas) {
        int num_na_linha = contar_numeros_na_linha(buffer_linha);
        if (num_na_linha == 0) continue;

        char* token = strtok(buffer_linha, " \t\r\n");
        int col_atual = 0;
        while (token && col_atual < contagem_colunas) {
            m.dados[linha_atual][col_atual] = atoi(token);
            col_atual++;
            token = strtok(NULL, " \t\r\n");
        }
        linha_atual++;
    }

    fclose(file);
    if (erro_buffer && tamanho_erro > 0) {
        erro_buffer[0] = '\0';
    }
    return m;
}

/* inicializa o stringbuilder dinamico */
void sb_init(struct stringbuilder* sb) {
    sb->cap = 2048;
    sb->data = (char*)malloc(sb->cap);
    sb->data[0] = '\0';
    sb->len = 0;
}

/* anexa uma string ao stringbuilder */
void sb_append(struct stringbuilder* sb, const char* str) {
    size_t slen = strlen(str);
    if (sb->len + slen + 1 > sb->cap) {
        while (sb->len + slen + 1 > sb->cap) {
            sb->cap *= 2;
        }
        sb->data = (char*)realloc(sb->data, sb->cap);
    }
    strcpy(sb->data + sb->len, str);
    sb->len += slen;
}

/* retorna a string finalizada e libera a estrutura interna */
char* sb_to_string_and_free(struct stringbuilder* sb) {
    char* result = sb->data;
    return result;
}

/* converte o grafo original em grafo de aresta */
char* converter_grafo_de_aresta(struct matriz matriz) {
    int linhas = matriz.linhas;
    int colunas = matriz.colunas;
    int n = (linhas < colunas) ? linhas : colunas;

    if (n <= 0) {
        char* err = (char*)malloc(50);
        strcpy(err, "matriz de entrada vazia.");
        return err;
    }

    /* acha todas as arestas analisando o triangulo superior (grafo nao-dirigido) */
    /* complexidade assintotica: o(n^2) - varredura completa da metade da matriz */
    int max_arestas = (n * (n + 1)) / 2;
    struct aresta* indices_dos_uns = (struct aresta*)malloc(max_arestas * sizeof(struct aresta));
    int total_arestas = 0;

    for (int i = 0; i < n; i++) {
        for (int j = i; j < n; j++) {
            if (matriz.dados[i][j] == 1) {
                indices_dos_uns[total_arestas] = criar_aresta(i, j);
                total_arestas++;
            }
        }
    }

    if (total_arestas == 0) {
        free(indices_dos_uns);
        char* msg = (char*)malloc(128);
        strcpy(msg, "o grafo de entrada nao possui aresta");
        return msg;
    }

    /* constroi a matriz resultante de adjacencia do grafo de aresta */
    /* complexidade assintotica: o(m^2) - onde m e a quantidade total de arestas encontradas */
    struct stringbuilder sb;
    sb_init(&sb);

    int tamanho_matriz = total_arestas + 1;
    char buffer_nome[64];

    for (int i = 0; i < tamanho_matriz; i++) {
        for (int j = 0; j < tamanho_matriz; j++) {
            char temp[128];
            if (i == 0) {
                if (j == 0) {
                    snprintf(temp, sizeof(temp), "%-8s", "");
                } else {
                    obter_nome_aresta(indices_dos_uns[j - 1], buffer_nome, sizeof(buffer_nome));
                    snprintf(temp, sizeof(temp), "%8s", buffer_nome);
                }
            } else if (j == 0) {
                obter_nome_aresta(indices_dos_uns[i - 1], buffer_nome, sizeof(buffer_nome));
                snprintf(temp, sizeof(temp), "%-8s", buffer_nome);
            } else {
                int i_esq = indices_dos_uns[i - 1].aresta_esquerda;
                int i_dir = indices_dos_uns[i - 1].aresta_direita;
                int j_esq = indices_dos_uns[j - 1].aresta_esquerda;
                int j_dir = indices_dos_uns[j - 1].aresta_direita;

                int val = 0;
                if (i_esq == j_esq && i_dir == j_dir) {
                    val = 0;
                } else if (i_esq == j_esq || i_dir == j_dir || i_esq == j_dir || i_dir == j_esq) {
                    val = 1;
                }
                snprintf(temp, sizeof(temp), "%8d", val);
            }
            sb_append(&sb, temp);
        }
        sb_append(&sb, "\n");
    }

    free(indices_dos_uns);
    return sb_to_string_and_free(&sb);
}

/* imprime a matriz no console com numeracao e rotulos superiores e laterais (1-based) */
void imprimir_matriz_com_rotulos(struct matriz m) {
    if (m.linhas <= 0 || m.colunas <= 0) {
        printf("nenhuma matriz carregada ou vazia.\n");
        return;
    }

    /* calcula n (vertices) e m (arestas) */
    int n_vertices = m.linhas;
    int m_arestas = 0;
    /* complexidade: o(n^2) - conta a quantidade de arestas (considerando grafo nao-dirigido) */
    for (int i = 0; i < n_vertices; i++) {
        for (int j = i; j < n_vertices; j++) {
            if (m.dados[i][j] == 1) {
                m_arestas++;
            }
        }
    }

    printf(clr_negrito "\nmatriz de adjacencia de entrada:\n" clr_reset);
    printf("n (quantidade de vertices) = %d\n", n_vertices);
    printf("m (quantidade de arestas) = %d\n\n", m_arestas);
    
    /* imprime os numeros das colunas como rotulos superiores */
    printf("     ");
    for (int j = 0; j < m.colunas; j++) {
        printf(clr_ciano "%3d " clr_reset, j + 1);
    }
    printf("\n");

    /* imprime a linha de separacao superior */
    printf("     ");
    for (int j = 0; j < m.colunas; j++) {
        printf("----");
    }
    printf("\n");

    /* imprime cada uma das linhas contendo o rotulo lateral */
    /* complexidade assintotica: o(l * c) - dois loops encadeados para a matriz */
    for (int i = 0; i < m.linhas; i++) {
        printf(clr_ciano "%3d |" clr_reset, i + 1);
        for (int j = 0; j < m.colunas; j++) {
            if (m.dados[i][j] == 1) {
                printf(clr_verde "%3d " clr_reset, m.dados[i][j]);
            } else {
                printf("%3d ", m.dados[i][j]);
            }
        }
        printf("\n");
    }
    printf("\n");
}

/* limpa o buffer do teclado */
void limpar_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* funcao principal contendo o menu interativo tui */
int main() {
    struct matriz matriz_atual = criar_matriz(0, 0);
    char* resultado_conversao = NULL;
    char erro_buffer[512] = {0};
    int opcao = 0;

    while (true) {
        printf(clr_ciano "========================================================\n" clr_reset);
        printf(clr_ciano "      conversor e visualizador de grafos em c           \n" clr_reset);
        printf(clr_ciano "========================================================\n" clr_reset);
        printf(clr_negrito "menu principal:\n" clr_reset);
        printf("  [" clr_azul "1" clr_reset "] carregar matriz de arquivo (nome sem .txt)\n");
        printf("  [" clr_azul "2" clr_reset "] digitar matriz de adjacencia diretamente\n");
        printf("  [" clr_azul "3" clr_reset "] converter para grafo de aresta\n");
        printf("  [" clr_azul "4" clr_reset "] exibir matriz carregada no console com rotulos\n");
        printf("  [" clr_azul "5" clr_reset "] sair\n");
        printf(clr_ciano "--------------------------------------------------------\n" clr_reset);
        printf("escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) {
            limpar_buffer();
            printf(clr_vermelho "\n[erro] opcao invalida. digite um numero de 1 a 5.\n\n" clr_reset);
            continue;
        }
        limpar_buffer();

        switch (opcao) {
            case 1: {
                char nome_arquivo[256];
                printf("digite o nome do arquivo (ex: numeros): ");
                if (fgets(nome_arquivo, sizeof(nome_arquivo), stdin)) {
                    nome_arquivo[strcspn(nome_arquivo, "\n")] = '\0';
                    
                    desalocar_matriz(&matriz_atual);
                    if (resultado_conversao) {
                        free(resultado_conversao);
                        resultado_conversao = NULL;
                    }

                    matriz_atual = ler_matriz_de_arquivo(nome_arquivo, erro_buffer, sizeof(erro_buffer));
                    
                    if (matriz_atual.linhas > 0) {
                        printf(clr_verde "\n[sucesso] arquivo carregado com sucesso!\n" clr_reset);
                        imprimir_matriz_com_rotulos(matriz_atual);
                    } else {
                        printf(clr_vermelho "\n%s\n\n" clr_reset, erro_buffer);
                    }
                }
                break;
            }
            case 2: {
                int n = 0;
                printf("digite a quantidade de vertices do grafo (1 a 100): ");
                if (scanf("%d", &n) != 1 || n <= 0 || n > 100) {
                    limpar_buffer();
                    printf(clr_vermelho "\n[erro] quantidade invalida (deve ser de 1 ate 100).\n\n" clr_reset);
                    break;
                }
                limpar_buffer();

                desalocar_matriz(&matriz_atual);
                if (resultado_conversao) {
                    free(resultado_conversao);
                    resultado_conversao = NULL;
                }

                matriz_atual = criar_matriz(n, n);
                printf("\ndigite as linhas da matriz (use 0 ou 1 separados por espaco):\n");
                bool erro_leitura = false;

                for (int i = 0; i < n; i++) {
                    printf("linha %d (%d numeros): ", i + 1, n);
                    for (int j = 0; j < n; j++) {
                        if (scanf("%d", &matriz_atual.dados[i][j]) != 1) {
                            erro_leitura = true;
                        }
                    }
                    limpar_buffer();
                }

                if (erro_leitura) {
                    printf(clr_vermelho "\n[erro] falha ao ler alguns valores. a matriz pode conter dados incorretos.\n" clr_reset);
                } else {
                    printf(clr_verde "\n[sucesso] matriz inserida com sucesso!\n" clr_reset);
                    imprimir_matriz_com_rotulos(matriz_atual);
                }
                break;
            }
            case 3: {
                if (matriz_atual.linhas <= 0) {
                    printf(clr_amarelo "\n[atencao] carregue ou digite uma matriz de adjacencia primeiro (opcoes 1 ou 2).\n\n" clr_reset);
                    break;
                }
                
                /* exibe obrigatoriamente a matriz de entrada com numeracao de linhas e colunas antes de exibir o resultado */
                imprimir_matriz_com_rotulos(matriz_atual);

                if (resultado_conversao) {
                    free(resultado_conversao);
                }

                resultado_conversao = converter_grafo_de_aresta(matriz_atual);

                printf(clr_ciano "\n========================================================\n" clr_reset);
                printf(clr_ciano "          resultado - matriz do grafo de arestas        \n" clr_reset);
                printf(clr_ciano "========================================================\n" clr_reset);
                printf("%s", resultado_conversao);
                printf(clr_ciano "========================================================\n\n" clr_reset);
                break;
            }
            case 4: {
                imprimir_matriz_com_rotulos(matriz_atual);
                break;
            }
            case 5: {
                desalocar_matriz(&matriz_atual);
                if (resultado_conversao) {
                    free(resultado_conversao);
                }
                printf(clr_verde "\nobrigado por usar o conversor de grafos! ate logo.\n\n" clr_reset);
                return 0;
            }
            default: {
                printf(clr_vermelho "\n[erro] opcao invalida. digite um numero de 1 a 5.\n\n" clr_reset);
                break;
            }
        }
    }

    return 0;
}
