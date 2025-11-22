%{
#include <iostream>
#include <string>
#include <cstdlib>
#include <cstring>
#include "parser.tab.hpp" // Ми змусимо Bison створити саме .hpp

using namespace std;

void yyerror(const char *s);
%}

%option noyywrap
%option yylineno

DIGIT       [0-9]
LETTER      [a-zA-Z_]
ID          {LETTER}({LETTER}|{DIGIT})*
INT_NUM     {DIGIT}+
FLOAT_NUM   {DIGIT}+"."{DIGIT}+

%%

"//".* { /* Coments */ }
[ \t\n\r]+  { /* Whitespace */ }

"int"       { return INT; }
"float"     { return FLOAT; }
"if"        { return IF; }
"else"      { return ELSE; }
"while"     { return WHILE; }
"print"     { return PRINT; }
"scan"      { return SCAN; }

"+"         { return PLUS; }
"-"         { return MINUS; }
"*"         { return MUL; }
"/"         { return DIV; }
"="         { return ASSIGN; }
"=="        { return EQUAL; }
">"         { return GT; }
"<"         { return LT; }
"("         { return LPAREN; }
")"         { return RPAREN; }
"{"         { return LBRACE; }
"}"         { return RBRACE; }
";"         { return SEMICOLON; }

{INT_NUM}   { yylval.ival = atoi(yytext); return INT_NUM; }
{FLOAT_NUM} { yylval.fval = atof(yytext); return FLOAT_NUM; }
{ID}        { yylval.sval = strdup(yytext); return ID; }

.           { 
    cerr << "Lexical Error: Unknown character '" << yytext << "' at line " << yylineno << endl; 
    exit(1); 
}

%%
/* Тут НЕМАЄ main() */