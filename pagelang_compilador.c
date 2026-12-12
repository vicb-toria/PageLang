#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LEXEMA 256
#define MAX_TOKENS 1000
#define MAX_COMANDOS 500

/* =========================================================
   ESTRUTURAS DE DADOS
   ========================================================= */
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

typedef struct {
    TipoToken tipo;
    char texto[MAX_LEXEMA];
    int linha;
} Comando;

/* Variaveis globais do analisador */
Token tokens[MAX_TOKENS];
int qtd_tokens = 0;
int pos_atual = 0;

Comando comandos[MAX_COMANDOS];
int qtd_comandos = 0;

int erros_sintaticos = 0;
int erros_semanticos = 0;
int qtd_titulos = 0; // Contador usado na regra semantica

/* =========================================================
   PASSO 1: PRE-PROCESSADOR
   ========================================================= */
int preprocessar(const char *arquivo_entrada, const char *arquivo_saida) {
    FILE *in = fopen(arquivo_entrada, "r");
    FILE *out = fopen(arquivo_saida, "w");

    if (in == NULL || out == NULL) {
        printf("Erro ao abrir arquivos no pre-processamento.\n");
        if (in) fclose(in);
        if (out) fclose(out);
        return 1;
    }

    int c;
    int dentro_string = 0;
    int dentro_comentario = 0;
    int espaco_pendente = 0;
    int inicio_linha = 1;

    while ((c = fgetc(in)) != EOF) {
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

        if (dentro_string) {
            fputc(c, out);
            continue;
        }

        if (c == '#') {
            dentro_comentario = 1;
            continue;
        }

        if (c == '\n' || c == '\r') {
            if (!inicio_linha) {
                fputc('\n', out);
                inicio_linha = 1;
            }
            espaco_pendente = 0;
            continue;
        }

        if (isspace(c)) {
            if (!inicio_linha) espaco_pendente = 1;
            continue;
        }

        if (espaco_pendente && !inicio_linha) {
            if (c != ';') fputc(' ', out);
            espaco_pendente = 0;
        }

        fputc(c, out);
        inicio_linha = 0;
    }

    fclose(in);
    fclose(out);
    return 0;
}

/* =========================================================
   PASSO 2: ANALISADOR LEXICO
   ========================================================= */
const char* nome_token(TipoToken tipo) {
    switch (tipo) {
        case TOKEN_TITULO:        return "TOKEN_TITULO";
        case TOKEN_SUBTITULO:     return "TOKEN_SUBTITULO";
        case TOKEN_PARAGRAFO:     return "TOKEN_PARAGRAFO";
        case TOKEN_BOTAO:         return "TOKEN_BOTAO";
        case TOKEN_STRING:        return "TOKEN_STRING";
        case TOKEN_PONTO_VIRGULA: return "TOKEN_PONTO_VIRGULA";
        case TOKEN_EOF:           return "TOKEN_EOF";
        default:                  return "TOKEN_ERRO";
    }
}

int analisar_lexico(const char *arquivo_entrada) {
    FILE *in = fopen(arquivo_entrada, "r");
    if (in == NULL) return 1;

    int c, linha = 1, erros = 0;
    qtd_tokens = 0;

    while ((c = fgetc(in)) != EOF) {
        if (c == '\n') { linha++; continue; }
        if (isspace(c)) continue;

        if (c == ';') {
            Token t = {TOKEN_PONTO_VIRGULA, ";", linha};
            tokens[qtd_tokens++] = t;
            continue;
        }

        if (c == '"') {
            char buffer[MAX_LEXEMA];
            int i = 0, fechou = 0;
            while ((c = fgetc(in)) != EOF) {
                if (c == '"') { fechou = 1; break; }
                if (c == '\n') { linha++; break; }
                if (i < MAX_LEXEMA - 1) buffer[i++] = (char)c;
            }
            buffer[i] = '\0';

            if (fechou) {
                Token t;
                t.tipo = TOKEN_STRING;
                strcpy(t.lexema, buffer);
                t.linha = linha;
                tokens[qtd_tokens++] = t;
            } else {
                printf("ERRO LEXICO [Linha %d]: String nao fechada.\n", linha);
                erros++;
            }
            continue;
        }

        if (isalpha(c)) {
            char buffer[MAX_LEXEMA];
            int i = 0;
            buffer[i++] = (char)c;
            while ((c = fgetc(in)) != EOF && (isalnum(c) || c == '_')) {
                if (i < MAX_LEXEMA - 1) buffer[i++] = (char)c;
            }
            buffer[i] = '\0';
            if (c != EOF) ungetc(c, in);

            Token t;
            strcpy(t.lexema, buffer);
            t.linha = linha;

            if (strcmp(buffer, "titulo") == 0) t.tipo = TOKEN_TITULO;
            else if (strcmp(buffer, "subtitulo") == 0) t.tipo = TOKEN_SUBTITULO;
            else if (strcmp(buffer, "paragrafo") == 0) t.tipo = TOKEN_PARAGRAFO;
            else if (strcmp(buffer, "botao") == 0) t.tipo = TOKEN_BOTAO;
            else {
                printf("ERRO LEXICO [Linha %d]: Palavra desconhecida '%s'.\n", linha, buffer);
                t.tipo = TOKEN_ERRO;
                erros++;
            }
            tokens[qtd_tokens++] = t;
            continue;
        }

        printf("ERRO LEXICO [Linha %d]: Caractere invalido '%c'.\n", linha, c);
        erros++;
    }

    Token fim = {TOKEN_EOF, "EOF", linha};
    tokens[qtd_tokens++] = fim;

    fclose(in);
    return erros;
}

/* =========================================================
   PASSO 3A e 3B: ANALISADOR SINTATICO + SEMANTICO
   ========================================================= */
Token token_atual() {
    return tokens[pos_atual];
}

void avancar() {
    if (pos_atual < qtd_tokens - 1) pos_atual++;
}

// Regra Semantica: verifica se ja existe um 'titulo' na pagina
void verificar_semantica(Comando cmd) {
    if (cmd.tipo == TOKEN_TITULO) {
        qtd_titulos++;
        if (qtd_titulos > 1) {
            printf("ERRO SEMANTICO [Linha %d]: Mais de um comando 'titulo' encontrado. "
                   "A PageLang permite apenas um titulo principal por pagina.\n", cmd.linha);
            erros_semanticos++;
        }
    }
}

// <Comando> ::= <TipoComando> TOKEN_STRING TOKEN_PONTO_VIRGULA
void parse_comando() {
    Token t_cmd = token_atual();

    // 1. Verifica <TipoComando>
    if (t_cmd.tipo != TOKEN_TITULO &&
        t_cmd.tipo != TOKEN_SUBTITULO &&
        t_cmd.tipo != TOKEN_PARAGRAFO &&
        t_cmd.tipo != TOKEN_BOTAO) {
        printf("ERRO SINTATICO [Linha %d]: Esperado um comando (titulo, subtitulo, paragrafo ou botao), "
               "mas encontrado '%s' (%s).\n", t_cmd.linha, t_cmd.lexema, nome_token(t_cmd.tipo));
        erros_sintaticos++;
        avancar();
        return;
    }
    avancar();

    // 2. Verifica TOKEN_STRING
    Token t_str = token_atual();
    if (t_str.tipo != TOKEN_STRING) {
        printf("ERRO SINTATICO [Linha %d]: Esperado texto entre aspas apos '%s', "
               "mas encontrado '%s'.\n", t_str.linha, t_cmd.lexema, t_str.lexema);
        erros_sintaticos++;
        return;
    }
    avancar();

    // 3. Verifica TOKEN_PONTO_VIRGULA
    Token t_pv = token_atual();
    if (t_pv.tipo != TOKEN_PONTO_VIRGULA) {
        printf("ERRO SINTATICO [Linha %d]: Esperado ';' apos \"%s\", "
               "mas encontrado '%s'.\n", t_str.linha, t_str.lexema, t_pv.lexema);
        erros_sintaticos++;
        return;
    }
    avancar();

    // Se chegou aqui, o comando e sintaticamente valido!
    Comando cmd;
    cmd.tipo = t_cmd.tipo;
    strcpy(cmd.texto, t_str.lexema);
    cmd.linha = t_cmd.linha;

    // Executa a verificacao semantica
    verificar_semantica(cmd);

    comandos[qtd_comandos++] = cmd;
}

// <Programa> ::= <ListaComandos>
void parse_programa() {
    pos_atual = 0;
    qtd_comandos = 0;
    erros_sintaticos = 0;
    erros_semanticos = 0;
    qtd_titulos = 0;

    while (token_atual().tipo != TOKEN_EOF) {
        parse_comando();
    }
}

/* =========================================================
   FINALIZACAO: GERADOR DE CODIGO HTML
   ========================================================= */
void gerar_html(const char *arquivo_html) {
    FILE *out = fopen(arquivo_html, "w");
    if (out == NULL) {
        printf("Erro ao criar arquivo HTML.\n");
        return;
    }

    fprintf(out, "<!DOCTYPE html>\n<html lang=\"pt-BR\">\n<head>\n");
    fprintf(out, "    <meta charset=\"UTF-8\">\n");
    fprintf(out, "    <title>Pagina Gerada pela PageLang</title>\n");
    fprintf(out, "</head>\n<body>\n");

    for (int i = 0; i < qtd_comandos; i++) {
        switch (comandos[i].tipo) {
            case TOKEN_TITULO:
                fprintf(out, "    <h1>%s</h1>\n", comandos[i].texto);
                break;
            case TOKEN_SUBTITULO:
                fprintf(out, "    <h2>%s</h2>\n", comandos[i].texto);
                break;
            case TOKEN_PARAGRAFO:
                fprintf(out, "    <p>%s</p>\n", comandos[i].texto);
                break;
            case TOKEN_BOTAO:
                fprintf(out, "    <button>%s</button>\n", comandos[i].texto);
                break;
            default:
                break;
        }
    }

    fprintf(out, "</body>\n</html>\n");
    fclose(out);

    // Exibe o HTML gerado no terminal
    printf("\n=== HTML GERADO (%s) ===\n", arquivo_html);
    FILE *in = fopen(arquivo_html, "r");
    int c;
    while ((c = fgetc(in)) != EOF) putchar(c);
    fclose(in);
}

/* =========================================================
   FUNCAO PRINCIPAL
   ========================================================= */
int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Uso: ./pagelang <arquivo.plang>\n");
        return 1;
    }

    const char *entrada = argv[1];
    const char *preproc = "saida_preprocessada.txt";
    const char *saida_html = "pagina_gerada.html";

    printf("==================================================\n");
    printf("COMPILANDO: %s\n", entrada);
    printf("==================================================\n");

    // 1. Pre-processamento
    if (preprocessar(entrada, preproc) != 0) return 1;
    printf("[1/4] Pre-processamento concluido.\n");

    // 2. Analise Lexica
    int erros_lexicos = analisar_lexico(preproc);
    if (erros_lexicos > 0) {
        printf("[2/4] Falha na Analise Lexica (%d erro(s)). Compilacao interrompida.\n", erros_lexicos);
        return 1;
    }
    printf("[2/4] Analise Lexica concluida (%d tokens, 0 erros).\n", qtd_tokens);

    // 3. Analise Sintatica e Semantica
    parse_programa();
    if (erros_sintaticos > 0) {
        printf("[3/4] Falha na Analise Sintatica (%d erro(s)). Compilacao interrompida.\n", erros_sintaticos);
        return 1;
    }
    printf("[3/4] Analise Sintatica concluida (0 erros).\n");

    if (erros_semanticos > 0) {
        printf("[4/4] Falha na Analise Semantica (%d erro(s)). HTML nao gerado.\n", erros_semanticos);
        return 1;
    }
    printf("[4/4] Analise Semantica concluida (0 erros).\n");

    // 4. Traducao final para HTML
    gerar_html(saida_html);
    return 0;
}
