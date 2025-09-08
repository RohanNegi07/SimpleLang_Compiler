#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_TOKEN_LEN 100
#define MAX_VARS 100

// ---------------------- LEXER ----------------------
typedef enum {
    TOKEN_INT, TOKEN_IDENTIFIER, TOKEN_NUMBER, TOKEN_ASSIGN,
    TOKEN_PLUS, TOKEN_MINUS, TOKEN_IF, TOKEN_EQUAL, TOKEN_LBRACE,
    TOKEN_RBRACE, TOKEN_SEMICOLON, TOKEN_EOF, TOKEN_UNKNOWN
} TokenType;

typedef struct {
    TokenType type;
    char text[MAX_TOKEN_LEN];
} Token;

Token currentToken;
FILE *sourceFile;

void getNextToken() {
    int c;
    while ((c = fgetc(sourceFile)) != EOF) {
        if (isspace(c)) continue;

        // Identifier or keyword
        if (isalpha(c)) {
            int len = 0;
            currentToken.text[len++] = c;
            while (isalnum(c = fgetc(sourceFile))) {
                if (len < MAX_TOKEN_LEN - 1) currentToken.text[len++] = c;
            }
            ungetc(c, sourceFile);
            currentToken.text[len] = '\0';
            if (strcmp(currentToken.text, "int") == 0) currentToken.type = TOKEN_INT;
            else if (strcmp(currentToken.text, "if") == 0) currentToken.type = TOKEN_IF;
            else currentToken.type = TOKEN_IDENTIFIER;
            return;
        }

        // Number literal
        if (isdigit(c)) {
            int len = 0;
            currentToken.text[len++] = c;
            while (isdigit(c = fgetc(sourceFile))) {
                if (len < MAX_TOKEN_LEN - 1) len++;
            }
            ungetc(c, sourceFile);
            currentToken.text[len] = '\0';
            currentToken.type = TOKEN_NUMBER;
            return;
        }

        switch(c) {
            case '=': currentToken.type = TOKEN_ASSIGN; currentToken.text[0] = '='; currentToken.text[1] = '\0'; return;
            case '+': currentToken.type = TOKEN_PLUS; currentToken.text[0] = '+'; currentToken.text[1] = '\0'; return;
            case '-': currentToken.type = TOKEN_MINUS; currentToken.text[0] = '-'; currentToken.text[1] = '\0'; return;
            case '{': currentToken.type = TOKEN_LBRACE; currentToken.text[0] = '{'; currentToken.text[1] = '\0'; return;
            case '}': currentToken.type = TOKEN_RBRACE; currentToken.text[0] = '}'; currentToken.text[1] = '\0'; return;
            case ';': currentToken.type = TOKEN_SEMICOLON; currentToken.text[0] = ';'; currentToken.text[1] = '\0'; return;
        }
    }
    currentToken.type = TOKEN_EOF;
    currentToken.text[0] = '\0';
}

// ---------------------- AST NODES ----------------------
typedef enum { NODE_VAR_DECL, NODE_ASSIGN, NODE_BIN_OP, NODE_IF, NODE_NUMBER, NODE_VAR } NodeType;

typedef struct ASTNode {
    NodeType type;
    char varName[MAX_TOKEN_LEN];
    int value; // for numbers
    char op; // '+' or '-'
    struct ASTNode *left;
    struct ASTNode *right;
    struct ASTNode *body;
    struct ASTNode *next;
} ASTNode;

// ---------------------- PARSER ----------------------
ASTNode* parseStatement();

ASTNode* parseExpression() {
    ASTNode* node;
    if (currentToken.type == TOKEN_NUMBER) {
        node = malloc(sizeof(ASTNode));
        node->type = NODE_NUMBER;
        node->value = atoi(currentToken.text);
        node->left = node->right = node->body = node->next = NULL;
        getNextToken();
        return node;
    }
    if (currentToken.type == TOKEN_IDENTIFIER) {
        node = malloc(sizeof(ASTNode));
        node->type = NODE_VAR;
        strcpy(node->varName, currentToken.text);
        node->left = node->right = node->body = node->next = NULL;
        getNextToken();
        return node;
    }
    return NULL;
}

ASTNode* parseBinary() {
    ASTNode *left = parseExpression();
    if (currentToken.type == TOKEN_PLUS || currentToken.type == TOKEN_MINUS) {
        ASTNode *node = malloc(sizeof(ASTNode));
        node->type = NODE_BIN_OP;
        node->op = (currentToken.type == TOKEN_PLUS) ? '+' : '-';
        node->left = left;
        getNextToken();
        node->right = parseExpression();
        node->body = node->next = NULL;
        return node;
    }
    return left;
}

ASTNode* parseAssignment() {
    ASTNode* node = malloc(sizeof(ASTNode));
    node->type = NODE_ASSIGN;
    strcpy(node->varName, currentToken.text);
    getNextToken(); // consume identifier
    if (currentToken.type != TOKEN_ASSIGN) {
        printf("Syntax Error: Expected '='\n");
        exit(1);
    }
    getNextToken(); // consume '='
    node->left = parseBinary();
    node->right = node->body = node->next = NULL;
    if (currentToken.type != TOKEN_SEMICOLON) {
        printf("Syntax Error: Expected ';'\n");
        exit(1);
    }
    getNextToken(); // consume ';'
    return node;
}

ASTNode* parseVarDecl() {
    getNextToken(); // consume 'int'
    if (currentToken.type != TOKEN_IDENTIFIER) {
        printf("Syntax Error: Expected variable name\n");
        exit(1);
    }
    ASTNode* node = malloc(sizeof(ASTNode));
    node->type = NODE_VAR_DECL;
    strcpy(node->varName, currentToken.text);
    node->left = node->right = node->body = node->next = NULL;
    getNextToken();
    if (currentToken.type != TOKEN_SEMICOLON) {
        printf("Syntax Error: Expected ';'\n");
        exit(1);
    }
    getNextToken(); // consume ';'
    return node;
}

ASTNode* parseIf() {
    getNextToken(); // consume 'if'
    // Parse condition var == number
    ASTNode* condition = malloc(sizeof(ASTNode));
    condition->type = NODE_BIN_OP;
    condition->left = malloc(sizeof(ASTNode));
    condition->left->type = NODE_VAR;
    strcpy(condition->left->varName, currentToken.text);
    condition->left->left = condition->left->right = condition->left->body = condition->left->next = NULL;

    getNextToken(); // consume var
    if (currentToken.type != TOKEN_ASSIGN) { printf("Syntax Error: Expected '=='\n"); exit(1);}
    getNextToken(); // consume first '='
    if (currentToken.type != TOKEN_ASSIGN) { printf("Syntax Error: Expected '=='\n"); exit(1);}
    getNextToken(); // consume second '='
    if (currentToken.type != TOKEN_NUMBER) { printf("Syntax Error: Expected number\n"); exit(1);}
    condition->right = malloc(sizeof(ASTNode));
    condition->right->type = NODE_NUMBER;
    condition->right->value = atoi(currentToken.text);
    getNextToken(); // consume number
    if (currentToken.type != TOKEN_LBRACE) { printf("Syntax Error: Expected '{'\n"); exit(1);}
    getNextToken(); // consume '{'

    ASTNode* body = NULL;
    ASTNode* last = NULL;
    while (currentToken.type != TOKEN_RBRACE && currentToken.type != TOKEN_EOF) {
        ASTNode* stmt = parseStatement();
        if (!body) body = stmt;
        else last->next = stmt;
        last = stmt;
    }
    if (currentToken.type != TOKEN_RBRACE) { printf("Syntax Error: Expected '}'\n"); exit(1);}
    getNextToken(); // consume '}'

    ASTNode* node = malloc(sizeof(ASTNode));
    node->type = NODE_IF;
    node->left = condition;
    node->body = body;
    node->next = NULL;
    return node;
}

ASTNode* parseStatement() {
    if (currentToken.type == TOKEN_INT) return parseVarDecl();
    if (currentToken.type == TOKEN_IDENTIFIER) return parseAssignment();
    if (currentToken.type == TOKEN_IF) return parseIf();
    return NULL;
}

ASTNode* parseProgram() {
    ASTNode* head = NULL;
    ASTNode* last = NULL;
    while (currentToken.type != TOKEN_EOF) {
        ASTNode* stmt = parseStatement();
        if (!head) head = stmt;
        else last->next = stmt;
        last = stmt;
    }
    return head;
}

// ---------------------- CODE GENERATION ----------------------
int labelCount = 0;

void generate(ASTNode* node) {
    if (!node) return;
    switch(node->type) {
        case NODE_VAR_DECL:
            printf("; Declare %s\n", node->varName);
            break;
        case NODE_ASSIGN:
            if (node->left->type == NODE_BIN_OP) {
                if (node->left->left->type == NODE_VAR) printf("LOAD %s\n", node->left->left->varName);
                else printf("LOAD %d\n", node->left->left->value);
                if (node->left->right->type == NODE_VAR) printf("%s %s\n", (node->left->op=='+')?"ADD":"SUB", node->left->right->varName);
                else printf("%s %d\n", (node->left->op=='+')?"ADD":"SUB", node->left->right->value);
                printf("STORE %s\n", node->varName);
            } else if (node->left->type == NODE_NUMBER) {
                printf("LOAD %d\nSTORE %s\n", node->left->value, node->varName);
            } else if (node->left->type == NODE_VAR) {
                printf("LOAD %s\nSTORE %s\n", node->left->varName, node->varName);
            }
            break;
        case NODE_IF: {
            int currentLabel = labelCount++;
            printf("LOAD %s\n", node->left->left->varName);
            printf("CMP %d\n", node->left->right->value);
            printf("JNE skip%d\n", currentLabel);
            generate(node->body);
            printf("skip%d:\n", currentLabel);
            break;
        }
        default: break;
    }
    generate(node->next);
}

// ---------------------- MAIN ----------------------
int main() {
    sourceFile = fopen("input.txt", "r");
    if (!sourceFile) { perror("Failed to open file"); return 1; }

    getNextToken();
    ASTNode* program = parseProgram();

    printf("----- Generated Assembly -----\n");
    generate(program);

    fclose(sourceFile);
    return 0;
}
