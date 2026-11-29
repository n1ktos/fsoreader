#include "parser.h"

char *tok_to_color(Tok tok){
    char *colors[] = {
        ASO_RED,
        ASO_GLOW ASO_WHITE,
        ASO_GLOW ASO_BLUE,
        ASO_GREEN ASO_GLOW,
        ASO_BLACK ASO_GLOW,
        ASO_BLACK ASO_GLOW,
        ASO_MAGENTA,
        ASO_MAGENTA,
        ASO_YELLOW ASO_GLOW,
        ASO_YELLOW ASO_GLOW,
        ASO_BLACK ASO_GLOW,
        ASO_BLACK ASO_GLOW,
        ASO_RED
    };
    return colors[tok.type];
} 
char *tok_to_string(Tok tok){
    char *s[] = {"EOF", "INDENT", "NUMBER", "STRING", "COLON", "SEMI", "LEFT_SQUARE", "RIGHT_SQUARE", "LEFT_BRACE", "RIGHT_BRACE","EQ_SIGN", "COMA", "UNDEFINED"};
    return s[tok.type];
}
void print_tokens(char *src){
    Ctx ctx = {.column = 1, .line = 1};
    Tok tok;
    unsigned int last = 1;
    putchar(' ');
    while((tok = next(&src, &ctx)).type != TOKEN_EOF){
        if(ctx.line > last){
            last = ctx.line;
            printf("\n%*s",(int)((int)ctx.column - strlen(tok.value)), " ");
        }
        printf("%s%s ", tok_to_color(tok), tok_to_string(tok));
    }
}
