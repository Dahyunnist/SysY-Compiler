%option noinput
%option nounput
%option noyywrap
%option yylineno

%{
#include "ast/tree.hpp"
#include "parser/parser.tab.hh"
#include <iostream>
#include <string>
#include <cstdlib>
extern FILE *input;
void yyerror(const char *s);

static int hex_to_int(char c){
    if(c >= '0' && c <= '9'){
        return c - '0';
    }
    if(c >= 'a' && c <= 'f'){
        return c - 'a' + 10;
    }
    if(c >= 'A' && c <= 'F'){
        return c - 'A' + 10;
    }
    return 0;
}
%}

digit [0-9]
octdigit [0-7]
hexdigit [0-9a-fA-F]
blank [ \t\n\r]
letter [_a-zA-Z]
linecomment \/\/[^\n]*
comment \/\*([^*]|\*[^/])*\*\/
identifier {letter}({letter}|{digit})*

%%

"0"             { yylval.int_val = 0; return INTCONST; }
[1-9]{digit}*   { yylval.int_val = atoi(yytext); return INTCONST; }
0{octdigit}+    {
                    char *p = yytext + 1;
                    int value = 0;
                    while(*p){
                        value = value * 8 + (*p - '0');
                        p++;
                    }
                    yylval.int_val = value;
                    return INTCONST;
                }
0[xX]{hexdigit}+    {
                    char *p = yytext + 2;
                    int value = 0;
                    while(*p){
                        value = value * 16 + hex_to_int(*p);
                        p++;
                    }
                    yylval.int_val = value;
                    return INTCONST;
                }
"&&"            { return LAND; }
"||"            { return LOR; }
"=="            { return EQ; }
"!="            { return NE; }
"<="            { return LE; }
">="            { return GE; }
"*"             { return MUL; }
"/"             { return DIV; }
"%"             { return MOD; }
"<"             { return LT; }
">"             { return GT; }
"!"             { return NOT; }
"["             { return LBRACKET; }
"]"             { return RBRACKET; }
"+"             { return ADD; }
"-"             { return SUB; }
"("             { return LPAREN; }
")"             { return RPAREN; }
"{"             { return LBRACE; }
"}"             { return RBRACE; }
"="             { return ASSIGN; }
","             { return COMMA; }
";"             { return SEMICOLON; }
"return"        { return RETURN; }
"int"           { return INT; }
"void"          { return VOID; }
"if"            { return IF; }
"else"          { return ELSE; }
"while"         { return WHILE; }
{identifier}    { yylval.str_val = strdup(yytext); return IDENT; }
{linecomment}   { }
{comment}       { }
{blank}         { }
.               { std::string msg = "unknown character '" + std::string(yytext) + "'"; yyerror(msg.c_str()); exit(1); }

%%

