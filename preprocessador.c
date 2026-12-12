#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

void preprocessar(const char *arquivo_entrada, const char *arquivo_saida) {
    FILE *in = fopen(arquivo_entrada, "r");
    FILE *out = fopen(arquivo_saida, "w");

    if (in == NULL) {
        printf("Erro: nao foi possivel abrir o arquivo '%s'.\n", arquivo_entrada);
        exit(1);
    }
    if (out == NULL) {
        printf("Erro: nao foi possivel criar o arquivo '%s'.\n", arquivo_saida);
        fclose(in);
        exit(1);
    }

    int c;
    int dentro_string = 0;      // 1 se estivermos dentro de "..."
    int dentro_comentario = 0;  // 1 se estivermos apos '#'
    int espaco_pendente = 0;    // controla multiplos espacos seguidos
    int inicio_linha = 1;       // evita espacos no comeco da linha e linhas vazias

    while ((c = fgetc(in)) != EOF) {
        // Se estiver em comentario, ignora tudo ate a quebra de linha
        if (dentro_comentario) {
            if (c == '\n') {
                dentro_comentario = 0;
                if (!inicio_linha) {
                    fputc('\n', out);
                    inicio_linha = 1;
                }
                espaco_pendente = 0;
            }
            continue;
        }

        // Controle de abertura e fechamento de aspas
        if (c == '"') {
            if (espaco_pendente && !inicio_linha) {
                fputc(' ', out);
                espaco_pendente = 0;
            }
            dentro_string = !dentro_string;
            fputc(c, out);
            inicio_linha = 0;
            continue;
        }

        // Dentro de string, preserva exatamente todos os caracteres
        if (dentro_string) {
            fputc(c, out);
            continue;
        }

        // Inicio de comentario fora de string
        if (c == '#') {
            dentro_comentario = 1;
            continue;
        }

        // Quebra de linha: so escreve se a linha atual tiver conteudo
        if (c == '\n' || c == '\r') {
            if (!inicio_linha) {
                fputc('\n', out);
                inicio_linha = 1;
            }
            espaco_pendente = 0;
            continue;
        }

        // Espacos e tabulacoes fora de string
        if (isspace(c)) {
            if (!inicio_linha) {
                espaco_pendente = 1;
            }
            continue;
        }

        // Qualquer outro caractere valido
        if (espaco_pendente && !inicio_linha) {
            // Nao coloca espaco antes de ';'
            if (c != ';') {
                fputc(' ', out);
            }
            espaco_pendente = 0;
        }

        fputc(c, out);
        inicio_linha = 0;
    }

    fclose(in);
    fclose(out);
}

void exibir_arquivo(const char *nome) {
    FILE *f = fopen(nome, "r");
    if (f == NULL) return;
    int c;
    while ((c = fgetc(f)) != EOF) {
        putchar(c);
    }
    fclose(f);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Uso: ./preprocessador <arquivo_fonte>\n");
        return 1;
    }

    const char *entrada = argv[1];
    const char *saida = "saida_preprocessada.txt";

    printf("=== CODIGO ORIGINAL (%s) ===\n", entrada);
    exibir_arquivo(entrada);

    preprocessar(entrada, saida);

    printf("\n=== CODIGO PRE-PROCESSADO ===\n");
    exibir_arquivo(saida);

    return 0;
}
