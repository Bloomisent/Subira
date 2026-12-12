#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "../include/lexer.hpp"


Lexer_T* Init_Lexer(const char* contents) {

    Lexer_T* lexer = (Lexer_T*)calloc(1, sizeof(Lexer_T));

    if (!lexer) exit(EXIT_FAILURE);

    lexer->contents = contents ? contents : "";

    lexer->content_size = strlen(lexer->contents);
    lexer->i = 0;
    lexer->c = lexer->content_size ? lexer->contents[0] : '\0';
    lexer->location.file_id = 0;
    lexer->location.offset = 0;
    lexer->location.line = 1;
    lexer->location.column = 1;

    return lexer;
}

void Lexer_Advance(Lexer_T* lexer) {
    if (!lexer || lexer->i >= lexer->content_size) return;

    if (lexer->c == '\r') {
        // Treat CRLF as one newline while keeping offsets byte-based.
        if (lexer->i + 1 < lexer->content_size &&
            lexer->contents[lexer->i + 1] == '\n') {
            lexer->i += 2;
        } else {
            lexer->i += 1;
        }
        lexer->location.line++;
        lexer->location.column = 1;
    } else if (lexer->c == '\n') {
        lexer->i++;
        lexer->location.line++;
        lexer->location.column = 1;
    } else {
        if (lexer->c == '\t') {
            lexer->location.column += 4 - ((lexer->location.column - 1) % 4);
        } else {
            lexer->location.column++;
        }
        lexer->i++;
    }

    lexer->location.offset = lexer->i;
    lexer->c = lexer->i < lexer->content_size
        ? lexer->contents[lexer->i]
        : '\0';
}

void Lexer_Skip_WhiteSpace(Lexer_T* lexer) {

    while (lexer->c && isspace((unsigned char)lexer->c)) {
        Lexer_Advance(lexer);
    }
}

static char Lexer_Peek(Lexer_T* lexer) {
    size_t next = lexer->i + 1;
    return next < lexer->content_size ? lexer->contents[next] : '\0';
}

char* Lexer_Get_Current_Char_As_String(Lexer_T* lexer) {
    char* s = (char*)malloc(2);
    if (!s) exit(EXIT_FAILURE);
    s[0] = lexer->c;
    s[1] = '\0';
    return s;
}

static Token_T* Lexer_Advance_With_Token_Width(
    Lexer_T* lexer, Token_T* token, size_t width
) {
    token->location = lexer->location;
    while (width-- > 0 && lexer->c != '\0') {
        Lexer_Advance(lexer);
    }
    return token;
}

Token_T* Lexer_Advance_With_Token(Lexer_T* lexer, Token_T* token) {
    return Lexer_Advance_With_Token_Width(lexer, token, 1);
}

Token_T* Lexer_Collect_String(Lexer_T* lexer) {
    SourceLocation start = lexer->location;
    Lexer_Advance(lexer);

    size_t capacity = 32;
    size_t length = 0;

    char* value = (char*)malloc(capacity);

    if (!value) exit(EXIT_FAILURE);

    while (lexer->c != '"' && lexer->c != '\0') {

        char ch = lexer->c;

        if (ch == '\\') {
            Lexer_Advance(lexer);
            if(lexer->c == '\0') {
                free(value);
                fprintf(
                    stderr,
                    "Lexer error: "
                    "unterminated escape sequence"
                    "at line %d, col %d\n",
                    lexer->location.line,
                    lexer->location.column
                );
                exit(EXIT_FAILURE);
            }

            switch (lexer->c) {

                case 'n':
                    ch = '\n';
                    break;

                case 't':
                    ch = '\t';
                    break;

                case '"':
                    ch = '"';
                    break;

                case '\\':
                    ch = '\\';
                    break;

                default:
                    ch = lexer->c;
                    break;
            }

        }

        if (length + 2 > capacity) {
            capacity *= 2;
            char* new_value = (char*)realloc(value, capacity);

            if (!new_value) {
                free(value);
                exit(EXIT_FAILURE);
            }
            value = new_value;
        }

        value[length++] = ch;
        Lexer_Advance(lexer);
    }

    if(lexer->c == '\0') {
        free(value);
        fprintf(
            stderr,
            "Lexer error: "
            "unterminated string"
            "at line %d, col %d\n",
            lexer->location.line,
            lexer->location.column
        );
        exit(EXIT_FAILURE);
    }

    value[length] = '\0';
    Lexer_Advance(lexer);

    Token_T* token = Init_Token(TOKEN_STRING, value);
    token->location = start;
    free(value);

    return token;
}

Token_T* Lexer_Collect_Number(Lexer_T* lexer) {
    SourceLocation start = lexer->location;

    size_t capacity = 32;
    size_t length = 0;

    int decimal_found = 0;

    char* value = (char*)malloc(capacity);

    if (!value) exit(EXIT_FAILURE);

    while (isdigit((unsigned char)lexer->c) || lexer->c == '.') {
        if (lexer->c == '.') {
            if (decimal_found) {
                free(value);
                fprintf(
                    stderr,
                    "Lexer error: invalid number at line %d, col %d\n",
                    lexer->location.line,
                    lexer->location.column
                );
                exit(EXIT_FAILURE);
            }
            decimal_found = 1;
        }
        if (length + 2 > capacity) {
            capacity *= 2;
            char* new_value = (char*)realloc(value, capacity);

            if (!new_value) {
                free(value);
                exit(EXIT_FAILURE);
            };
            value = new_value;
        }

        value[length++] = lexer->c;
        Lexer_Advance(lexer);
    }

    value[length] = '\0';

    Token_T* token = Init_Token(TOKEN_NUMBER, value);
    token->location = start;
    free(value);

    return token;
}

Token_T* Lexer_Collect_Id(Lexer_T* lexer) {
    SourceLocation start = lexer->location;

    size_t capacity = 32;
    size_t length = 0;

    char* value = (char*)malloc(capacity);

    if (!value) exit(EXIT_FAILURE);

    while (isalnum((unsigned char)lexer->c) || lexer->c == '_') {
        if (length + 2 > capacity) {
            capacity *= 2;

            char* new_value = (char*)realloc(value,capacity);

            if (!new_value) {
                free(value);
                exit(EXIT_FAILURE);
            }
            value = new_value;
        }
        value[length++] = lexer->c;
        Lexer_Advance(lexer);
    }

    value[length] = '\0';

    Token_T* token = Init_Token(TOKEN_ID, value);
    token->location = start;
    free(value);

    return token;
}

Token_T* Lexer_Get_Next_Token(Lexer_T* lexer) {
    while (lexer->c != '\0') {
        if (isspace((unsigned char)lexer->c)) {
            Lexer_Skip_WhiteSpace(lexer);
            continue;
        }

        if (isalpha((unsigned char)lexer->c) ||
            lexer->c == '_') {
            return Lexer_Collect_Id(lexer);
        }

        if (isdigit((unsigned char)lexer->c)) {
            return Lexer_Collect_Number(lexer);
        }

        if (lexer->c == '"') {
            return Lexer_Collect_String(lexer);
        }

        if (lexer->c == '#') {
            Lexer_Advance(lexer);
            while (lexer->c != '#' && lexer->c != '\0') {
                Lexer_Advance(lexer);
            };
            if (lexer->c == '#') {
                Lexer_Advance(lexer);
            } else {
                fprintf(stderr, "Lexer Error: unterminated comment at position %zu, line %d, col %d\n", lexer->i, lexer->location.line, lexer->location.column);
                exit(EXIT_FAILURE);
            };
            continue;
        };

        switch (lexer->c) {

            case ';':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_SEMI,
                        ";"
                    )
                );

            case '(':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_LPAREN,
                        "("
                    )
                );

            case ')':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_RPAREN,
                        ")"
                    )
                );

            case '{':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_LCURLY,
                        "{"
                    )
                );

            case '}':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_RCURLY,
                        "}"
                    )
                );

            case '[':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_LSQUARE,
                        "["
                    )
                );

            case ']':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_RSQUARE,
                        "]"
                    )
                );

            case ',':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_COMMA,
                        ","
                    )
                );

            case ':':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_COLON,
                        ":"
                    )
                );

            case '+':
                if (Lexer_Peek(lexer) == '=') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_ADD, "+="), 2);
                };
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_PLUS,
                        "+"
                    )
                );

            case '-':
                if (Lexer_Peek(lexer) == '=') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_SUB, "-="), 2);
                };
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_MINUS,
                        "-"
                    )
                );

            case '*':
                if (Lexer_Peek(lexer) == '=') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_MULT, "*="), 2);
                };
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_MULTIPLY,
                        "*"
                    )
                );

            case '/':
                if (Lexer_Peek(lexer) == '=') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_DIV, "/="), 2);
                };
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_DIVIDE,
                        "/"
                    )
                );
            case '&':
                if (Lexer_Peek(lexer) == '&') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_AND, "&&"), 2);
                };
                fprintf(stderr, "Lexer error: '&' must be followed by another '&' at position %zu, line %d, col %d\n", lexer->i, lexer->location.line, lexer->location.column);
                exit(EXIT_FAILURE);

            case '|':
                if (Lexer_Peek(lexer) == '|') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_OR, "||"), 2);
                };
                fprintf(stderr, "Lexer error: '|' must be followed by another '|' at position %zu, line %d, col %d\n", lexer->i, lexer->location.line, lexer->location.column);
                exit(EXIT_FAILURE);

            case '%':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_MODULO,
                        "%"
                    )
                );

            case '^':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_EXPONENT,
                        "^"
                    )
                );
            case '?':
                if (Lexer_Peek(lexer) == '=') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_NULLADD, "?="), 2);
                }
                return Lexer_Advance_With_Token(lexer, Init_Token(TOKEN_TERNARY, "?"));
            case '=':
                if (Lexer_Peek(lexer) == '=') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_EQ, "=="), 2);
                }
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_EQUALS,
                        "="
                    )
                );

            case '!':
                if (Lexer_Peek(lexer) == '=') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_NEQ, "!="), 2);
                }
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_NOT,
                        "!"
                    )
                );
            case '>':
                if (Lexer_Peek(lexer) == '=') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_GTE, ">="), 2);
                }
                return Lexer_Advance_With_Token(lexer, Init_Token(TOKEN_GT, ">"));
            case '<':
                if (Lexer_Peek(lexer) == '=') {
                    return Lexer_Advance_With_Token_Width(lexer, Init_Token(TOKEN_LTE, "<="), 2);
                }
                return Lexer_Advance_With_Token(lexer, Init_Token(TOKEN_LT, "<"));
            case '.':
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_DOT,
                        "."
                    )
                );

            case '#' :
                return Lexer_Advance_With_Token(
                    lexer,
                    Init_Token(
                        TOKEN_HASH,
                        "#"
                    )
                );

            default:
                fprintf(
                    stderr,
                    "Lexer error: unexpected character '%c' at position %zu, line %d, col %d\n",
                    lexer->c,
                    lexer->i,
                    lexer->location.line,
                    lexer->location.column
                );
                exit(EXIT_FAILURE);
        }
    }

    Token_T* eof = Init_Token(TOKEN_EOF, "");
    eof->location = lexer->location;
    return eof;
}
