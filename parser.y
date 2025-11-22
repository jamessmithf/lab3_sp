%{
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include "ast.h"
#include "vm.h"

#define register 

using namespace std;

// Оголошення зовнішніх функцій та змінних
extern int yylex();
extern int yylineno;
extern char* yytext;
void yyerror(const char *s);

// Глобальна змінна для кореня нашого дерева
Block* programBlock = nullptr;

%}

%code requires {
    #include "ast.h"
}

/* --- Оголошення типів даних (Union) --- */
%union {
    int ival;
    float fval;
    char* sval;
    Expression* exprVal;  // Вказівник на вираз
    Statement* stmtVal;   // Вказівник на інструкцію
    Block* blockVal;      // Вказівник на блок коду
}

/* --- Токени --- */
%token <ival> INT_NUM
%token <fval> FLOAT_NUM
%token <sval> ID
%token INT FLOAT IF WHILE PRINT SCAN
%token ASSIGN PLUS MINUS MUL DIV
%token LPAREN RPAREN LBRACE RBRACE SEMICOLON
%token EQUAL GT LT

/* --- Типізація нетерміналів --- */
/* Тепер правила повертають вузли дерева, а не числа */
%type <blockVal> program statement_list block_stmt
%type <stmtVal> statement if_stmt while_stmt print_stmt scan_stmt assignment declaration
%type <exprVal> expression

/* --- Пріоритети --- */
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE
%left EQUAL GT LT
%left PLUS MINUS
%left MUL DIV

%%

/* --- ГРАМАТИКА --- */

program:
    statement_list { 
        programBlock = $1; // Зберігаємо результат розбору в глобальну змінну
    }
    ;

statement_list:
    statement { 
        $$ = new Block(); 
        $$->addStatement($1); 
    }
    | statement_list statement { 
        $1->addStatement($2); 
        $$ = $1; 
    }
    ;

statement:
      declaration SEMICOLON { $$ = $1; }
    | assignment SEMICOLON { $$ = $1; }
    | print_stmt SEMICOLON { $$ = $1; }
    | scan_stmt SEMICOLON { $$ = $1; }
    | if_stmt { $$ = $1; }
    | while_stmt { $$ = $1; }
    | block_stmt { $$ = $1; }
    ;

declaration:
      INT ID { 
          $$ = new Declaration("int", $2); 
          free($2); 
      }
    | FLOAT ID { 
          $$ = new Declaration("float", $2); 
          free($2); 
      }
    | INT ID ASSIGN expression { 
          $$ = new Declaration("int", $2, $4); 
          free($2); 
      }
    | FLOAT ID ASSIGN expression { 
          $$ = new Declaration("float", $2, $4); 
          free($2); 
      }
    ;

assignment:
    ID ASSIGN expression { 
        $$ = new Assignment($1, $3); 
        free($1); 
    }
    ;

if_stmt:
      IF LPAREN expression RPAREN statement %prec LOWER_THAN_ELSE {
          $$ = new IfStatement($3, $5);
      }
    | IF LPAREN expression RPAREN statement ELSE statement {
          $$ = new IfStatement($3, $5, $7);
      }
    ;

while_stmt:
    WHILE LPAREN expression RPAREN statement {
        $$ = new WhileStatement($3, $5);
    }
    ;

print_stmt:
    PRINT LPAREN expression RPAREN {
        $$ = new PrintStatement($3);
    }
    ;

scan_stmt:
    SCAN LPAREN ID RPAREN {
        $$ = new ScanStatement($3);
        free($3);
    }
    ;

block_stmt:
    LBRACE statement_list RBRACE {
        $$ = $2; // statement_list вже повертає Block*
    }
    ;

expression:
      expression PLUS expression   { $$ = new BinaryExpr($1, "+", $3); }
    | expression MINUS expression  { $$ = new BinaryExpr($1, "-", $3); }
    | expression MUL expression    { $$ = new BinaryExpr($1, "*", $3); }
    | expression DIV expression    { $$ = new BinaryExpr($1, "/", $3); }
    | expression GT expression     { $$ = new BinaryExpr($1, ">", $3); }
    | expression LT expression     { $$ = new BinaryExpr($1, "<", $3); }
    | expression EQUAL expression  { $$ = new BinaryExpr($1, "==", $3); }
    | LPAREN expression RPAREN     { $$ = $2; }
    | INT_NUM                      { $$ = new NumberExpr((float)$1); }
    | FLOAT_NUM                    { $$ = new NumberExpr($1); }
    | ID                           { $$ = new VarExpr($1); free($1); }
    ;

%%

/* --- C++ Код внизу файлу src/parser.y --- */

void yyerror(const char *s) {
    cerr << "Syntax Error at line " << yylineno << ": " << s << " near '" << yytext << "'" << endl;
}

typedef struct yy_buffer_state *YY_BUFFER_STATE;
extern int yylex();
extern YY_BUFFER_STATE yy_create_buffer(FILE*, int);
extern void yy_switch_to_buffer(YY_BUFFER_STATE);
extern FILE* yyin;

int main(int argc, char** argv) {
    bool printJSON = false;
    bool printBytecode = false; // Новий прапорець
    char* filename = nullptr;

    // 1. Парсинг аргументів
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--json") {
            printJSON = true;
        } else if (arg == "--bytecode" || arg == "--asm") {
            printBytecode = true; // Вмикаємо показ байт-коду
        } else {
            filename = argv[i];
        }
    }

    // 2. Налаштування вводу
    if (filename) {
        FILE* file = fopen(filename, "r");
        if (!file) {
            cerr << "Error: Could not open file " << filename << endl;
            return 1;
        }
        YY_BUFFER_STATE handle = yy_create_buffer(file, 16384);
        yy_switch_to_buffer(handle);
    }

    // 3. Запуск
    if (yyparse() == 0) {
        if (programBlock) {
            if (printJSON) {
                // Режим JSON
                cout << programBlock->toJSON() << endl;
            } else {
                // Режим виконання
                programBlock->codegen();
                
                // Якщо попросили показати байт-код — показуємо
                if (printBytecode) {
                    cout << "\n--- Generated Bytecode ---\n";
                    for (const auto& line : program) {
                        cout << line << endl;
                    }
                    cout << "--------------------------\n";
                }

                // Запускаємо VM
                VirtualMachine vm;
                vm.run(program);
            }
        }
    }
    
    return 0;
}