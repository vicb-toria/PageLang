#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LEXEMA 256
#define MAX_TOKENS 1000

typedef enum {
    TOKEN_TITULO,
    TOKEN_SUBTITULO,
    TOKEN_PARAGRAFO,
    TOKEN_BOTAO,
    TOKEN_STRING,
    TOKEN_PONTO_VIRGULA,
    TOKEN_EOF,
    TOKEN_ERRO
} TipoToken;

typedef struct {
    TipoToken tipo;
    char lexema[MAX_LEXEMA];
    int linha;
} Token;

const char* nome_token(TipoToken tipo) {
    switch (tipo) {
        case TOKEN_TITULO:        return "TOKEN_TITULO (Palavra Reservada)";
        case TOKEN_SUBTITULO:     return "TOKEN_SUBTITULO (Palavra Reservada)";
        case TOKEN_PARAGRAFO:     return "TOKEN_PARAGRAFO (Palavra Reservada)";
        case TOKEN_BOTAO:         return "TOKEN_BOTAO (Palavra Reservada)";
        case TOKEN_STRING:        return "TOKEN_STRING (Literal)";
        case TOKEN_PONTO_VIRGULA: return "TOKEN_PONTO_VIRGULA (Delimitador)";
        case TOKEN_EOF:           return "TOKEN_EOF (Fim de Arquivo)";
        default:                  return "TOKEN_ERRO (Erro Lexico)";
    }
}

int analisar_lexico(const char *arquivo_entrada, Token tokens[], int *qtd_tokens) {
    FILE *in = fopen(arquivo_entrada, "r");
    if (in == NULL) {
        printf("Erro: nao foi possivel abrir '%s'.\n", arquivo_entrada);
        return 1;
    }

    int c;
    int linha = 1;
    int erros = 0;
    *qtd_tokens = 0;

    while ((c = fgetc(in)) != EOF) {
        // Ignora espacos e conta linhas
        if (c == '\n') {
            linha++;
            continue;
        }
        if (isspace(c)) {
            continue;
        }

        // Delimitador ';'
        if (c == ';') {
            Token t = {TOKEN_PONTO_VIRGULA, ";", linha};
            tokens[(*qtd_tokens)++] = t;
            continue;
        }

        // Literal de texto "..."
        if (c == '"') {
            char buffer[MAX_LEXEMA];
            int i = 0;
            int fechou = 0;

            while ((c = fgetc(in)) != EOF) {
                if (c == '"') {
                    fechou = 1;
                    break;
                }
                if (c == '\n') {
                    // Aspas abertas sem fechar na mesma linha
                    linha++;
                    break;
                }
                if (i < MAX_LEXEMA - 1) {
                    buffer[i++] = (char)c;
                }
            }
            buffer[i] = '\0';

            if (fechou) {
                Token t;
                t.tipo = TOKEN_STRING;
                strcpy(t.lexema, buffer);
                t.linha = linha;
                tokens[(*qtd_tokens)++] = t;
            } else {
                printf("ERRO LEXICO [Linha %d]: String nao fechada (faltou '\"').\n", linha);
                Token t = {TOKEN_ERRO, "STRING_NAO_FECHADA", linha};
                tokens[(*qtd_tokens)++] = t;
                erros++;
            }
            continue;
        }

        // Palavras reservadas (sequencia de letras)
        if (isalpha(c)) {
            char buffer[MAX_LEXEMA];
            int i = 0;
            buffer[i++] = (char)c;

            while ((c = fgetc(in)) != EOF && (isalnum(c) || c == '_')) {
                if (i < MAX_LEXEMA - 1) {
                    buffer[i++] = (char)c;
                }
            }
            buffer[i] = '\0';

            if (c != EOF) {
                ungetc(c, in); // devolve o ultimo caractere lido
            }

            Token t;
            strcpy(t.lexema, buffer);
            t.linha = linha;

            if (strcmp(buffer, "titulo") == 0) {
                t.tipo = TOKEN_TITULO;
            } else if (strcmp(buffer, "subtitulo") == 0) {
                t.tipo = TOKEN_SUBTITULO;
            } else if (strcmp(buffer, "paragrafo") == 0) {
                t.tipo = TOKEN_PARAGRAFO;
            } else if (strcmp(buffer, "botao") == 0) {
                t.tipo = TOKEN_BOTAO;
            } else {
                printf("ERRO LEXICO [Linha %d]: Palavra desconhecida '%s'.\n", linha, buffer);
                t.tipo = TOKEN_ERRO;
                erros++;
            }

            tokens[(*qtd_tokens)++] = t;
            continue;
        }

        // Qualquer outro caractere e invalido na PageLang
        char invalido[2] = {(char)c, '\0'};
        printf("ERRO LEXICO [Linha %d]: Caractere invalido '%c'.\n", linha, c);
        Token t;
        t.tipo = TOKEN_ERRO;
        strcpy(t.lexema, invalido);
        t.linha = linha;
        tokens[(*qtd_tokens)++] = t;
        erros++;
    }

    Token fim = {TOKEN_EOF, "EOF", linha};
    tokens[(*qtd_tokens)++] = fim;

    fclose(in);
    return erros;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Uso: ./lexico <arquivo_preprocessado>\n");
        return 1;
    }

    Token tokens[MAX_TOKENS];
    int qtd_tokens = 0;

    printf("=== INICIANDO ANALISE LEXICA (%s) ===\n\n", argv[1]);
    int erros = analisar_lexico(argv[1], tokens, &qtd_tokens);

    printf("\n=== LISTA DE TOKENS RECONHECIDOS ===\n");
    for (int i = 0; i < qtd_tokens; i++) {
        printf("Linha %2d | %-36s | Lexema: %s\n",
               tokens[i].linha,
               nome_token(tokens[i].tipo),
               tokens[i].lexema);
    }

    printf("\nResumo: %d token(s) gerados, %d erro(s) lexico(s).\n", qtd_tokens, erros);
    return 0;
}
