# PageLang — Mini-Tradutor para HTML

**Disciplina:** Compiladores — PUC Goiás\
**Aluno(s):** Victoria D. Maia Bartesaghi

---

## 1. Finalidade da Linguagem

A **PageLang** é uma linguagem declarativa simples, desenvolvida em **C**, com o objetivo de descrever a estrutura básica de uma página web e traduzi-la automaticamente para código **HTML**.

O projeto integra todas as etapas fundamentais de um compilador/tradutor:

1. **Pré-processamento:** leitura do arquivo-fonte, remoção de comentários (`#`), eliminação de espaços extras e linhas em branco (preservando o conteúdo dentro de aspas).
2. **Análise Léxica:** identificação de lexemas, classificação em tokens e detecção de erros léxicos.
3. **Análise Sintática:** validação estrutural dos comandos usando um analisador descendente recursivo baseado em uma Gramática Livre de Contexto (GLC).
4. **Análise Semântica:** verificação de significado sobre construções sintaticamente válidas.
5. **Geração de Código:** tradução dos comandos validados para um arquivo `.html`.

### Comandos Disponíveis

| Comando PageLang | Tradução HTML | Descrição |
| :--- | :--- | :--- |
| `titulo "texto";` | `<h1>texto</h1>` | Define o título principal da página |
| `subtitulo "texto";` | `<h2>texto</h2>` | Define um subtítulo |
| `paragrafo "texto";` | `<p>texto</p>` | Insere um parágrafo de texto |
| `botao "texto";` | `<button>texto</button>` | Insere um botão |

---

## 2. Lista de Tokens Reconhecidos

| Token | Categoria | Lexemas / Exemplo |
| :--- | :--- | :--- |
| `TOKEN_TITULO` | Palavra reservada | `titulo` |
| `TOKEN_SUBTITULO` | Palavra reservada | `subtitulo` |
| `TOKEN_PARAGRAFO` | Palavra reservada | `paragrafo` |
| `TOKEN_BOTAO` | Palavra reservada | `botao` |
| `TOKEN_STRING` | Literal de texto | `"Bem-vindo a PageLang"` |
| `TOKEN_PONTO_VIRGULA` | Delimitador | `;` |
| `TOKEN_EOF` | Fim de arquivo | *(final da entrada)* |
| `TOKEN_ERRO` | Erro léxico | Palavras desconhecidas, símbolos inválidos (`@`) ou strings sem fechar |

---

## 3. Gramática Livre de Contexto (GLC)

```text
<Programa>      ::= <ListaComandos>
<ListaComandos> ::= <Comando> <ListaComandos> | ε
<Comando>       ::= <TipoComando> TOKEN_STRING TOKEN_PONTO_VIRGULA
<TipoComando>   ::= TOKEN_TITULO
                  | TOKEN_SUBTITULO
                  | TOKEN_PARAGRAFO
                  | TOKEN_BOTAO
```

---

## 4. Regra Semântica Implementada

* **Regra:** Uma página escrita em PageLang pode conter **no máximo um comando `titulo`**.
* **Como funciona:** Durante a análise, um contador (`qtd_titulos`) registra cada comando `titulo` encontrado. Caso um segundo `titulo` apareça no código, o analisador semântico dispara um erro e impede a geração do arquivo HTML.

### Diferença entre Erro Sintático e Erro Semântico

* **Erro Sintático:** ocorre quando a estrutura do código viola a gramática da linguagem. Exemplo: `titulo "Minha Pagina"` (faltou o delimitador `;`) ou `paragrafo ;` (faltou o literal de texto).
* **Erro Semântico:** ocorre quando o código obedece perfeitamente à gramática, mas viola uma regra de significado. Exemplo: escrever dois comandos `titulo "A";` e `titulo "B";` no mesmo arquivo — ambos são sintaticamente válidos, mas semanticamente inválidos na PageLang.

---

## 5. Instruções de Execução

### Em Terminal Local (Linux / macOS / Windows com MinGW)

```bash
gcc pagelang_compilador.c -o pagelang
./pagelang exemplo1.plang
```

---

## 6. Testes Realizados

| Arquivo de Teste | Cenário Testado | Resultado Esperado |
| :--- | :--- | :--- |
| `exemplo1.plang` | Código válido com comentários (`#`), espaços extras e `#` dentro de string | Pré-processa, valida todas as fases e gera `pagina_gerada.html` |
| `erro_lexico.plang` | Palavra desconhecida (`imagem`), caractere inválido (`@`) e string não fechada | Interrompe na Análise Léxica exibindo linha e motivo dos erros |
| `erro_sintatico.plang` | Comando sem `;` no final e comando sem texto entre aspas | Interrompe na Análise Sintática indicando o token esperado |
| `erro_semantico.plang` | Código sintaticamente válido contendo dois comandos `titulo` | Passa na Análise Sintática, mas é rejeitado na Análise Semântica |
