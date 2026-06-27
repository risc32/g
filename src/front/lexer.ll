%{
#include <stdio.h>
#include "parser.hpp"
%}

%%
[0-9]+      { yylval = atoi(yytext); return NUMBER; }
[ \t\n]     ;   // игнорируем пробелы
.           { return yytext[0]; }
%%