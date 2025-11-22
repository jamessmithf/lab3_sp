// src/tokens.h
#ifndef TOKENS_H
#define TOKENS_H

enum TokenType {
    TOKEN_EOF = 0,
    INT = 258,     // Починаємо з 258, бо ASCII символи займають 0-255
    FLOAT,
    IF,
    ELSE,
    WHILE,
    PRINT,
    SCAN,
    ID,            // Змінні (x, count, myVar)
    INT_NUM,       // Цілі числа (42)
    FLOAT_NUM,     // Дробові (3.14)
    ASSIGN,        // =
    EQUAL,         // ==
    GT,            // >
    LT,            // <
    PLUS, MINUS, MUL, DIV,
    LPAREN, RPAREN, // ( )
    LBRACE, RBRACE, // { }
    SEMICOLON      // ;
};

// Це структура, яка передає дані від Lexer до Parser
// У майбутньому вона буде частиною Bison
typedef union {
    int ival;
    float fval;
    char* sval;
} YYSTYPE;

extern YYSTYPE yylval; // Глобальна змінна для значення токена

#endif