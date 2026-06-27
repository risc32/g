%{
#include <stdio.h>
int yylex(void);
void yyerror(const char *s) { printf("Error: %s\n", s); }
%}

%token NUMBER
%%
program:
    | program expr '\n' { printf("=%d\n", $2); }
    ;

expr: NUMBER             { $$ = $1; }
    | expr '+' expr      { $$ = $1 + $3; }
    | expr '-' expr      { $$ = $1 - $3; }
    | expr '*' expr      { $$ = $1 * $3; }
    | expr '/' expr      { $$ = $1 / $3; }
    | '(' expr ')'       { $$ = $2; }
%%
