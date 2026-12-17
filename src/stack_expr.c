#include "../include/circuit.h"

/* =========================================================
 * STACK IMPLEMENTATIONS
 * ========================================================= */

void char_stack_init(CharStack *s) {
    s->top = -1;
}

int char_stack_empty(const CharStack *s) {
    return s->top == -1;
}

void char_stack_push(CharStack *s, char c) {
    if (s->top < MAX_EXPR - 1) {
        s->data[++(s->top)] = c;
    }
}

char char_stack_pop(CharStack *s) {
    if (s->top >= 0) {
        return s->data[(s->top)--];
    }
    return '\0';
}

char char_stack_peek(const CharStack *s) {
    if (s->top >= 0) {
        return s->data[s->top];
    }
    return '\0';
}

void int_stack_init(IntStack *s) {
    s->top = -1;
}

void int_stack_push(IntStack *s, int v) {
    if (s->top < MAX_EXPR - 1) {
        s->data[++(s->top)] = v;
    }
}

int int_stack_pop(IntStack *s) {
    if (s->top >= 0) {
        return s->data[(s->top)--];
    }
    return 0;
}

void tree_stack_init(TreeStack *s) {
    s->top = -1;
}

void tree_stack_push(TreeStack *s, ExprTreeNode *node) {
    if (s->top < MAX_EXPR - 1) {
        s->data[++(s->top)] = node;
    }
}

ExprTreeNode *tree_stack_pop(TreeStack *s) {
    if (s->top >= 0) {
        return s->data[(s->top)--];
    }
    return NULL;
}

/* =========================================================
 * BRACKET VALIDATION & INFIX -> POSTFIX CONVERSION
 * ========================================================= */

static int is_matching_pair(char open, char close) {
    return (open == '(' && close == ')') ||
           (open == '[' && close == ']') ||
           (open == '{' && close == '}');
}

int validate_brackets(const char *expr) {
    CharStack s;
    char_stack_init(&s);

    for (int i = 0; expr[i] != '\0'; i++) {
        char c = expr[i];
        if (c == '(' || c == '[' || c == '{') {
            char_stack_push(&s, c);
        } else if (c == ')' || c == ']' || c == '}') {
            if (char_stack_empty(&s) || !is_matching_pair(char_stack_pop(&s), c)) {
                return 0;
            }
        }
    }
    return char_stack_empty(&s);
}

static int precedence(char op) {
    switch (op) {
        case '~': return 4; /* Highest: NOT (unary) */
        case '&': return 3; /* AND */
        case '^': return 2; /* XOR */
        case '|': return 1; /* OR */
        default:  return 0;
    }
}

static int is_operator(char c) {
    return (c == '~' || c == '&' || c == '^' || c == '|');
}

int infix_to_postfix(const char *infix, char *postfix) {
    if (!validate_brackets(infix)) {
        return 0;
    }

    CharStack s;
    char_stack_init(&s);
    int k = 0;

    for (int i = 0; infix[i] != '\0'; i++) {
        char c = infix[i];
        if (isspace((unsigned char)c)) {
            continue;
        }

        if (isalpha((unsigned char)c)) {
            postfix[k++] = (char)toupper((unsigned char)c);
        } else if (c == '0' || c == '1') {
            postfix[k++] = c;
        } else if (c == '(' || c == '[' || c == '{') {
            char_stack_push(&s, '(');
        } else if (c == ')' || c == ']' || c == '}') {
            while (!char_stack_empty(&s) && char_stack_peek(&s) != '(') {
                postfix[k++] = char_stack_pop(&s);
            }
            if (!char_stack_empty(&s)) {
                char_stack_pop(&s); /* Discard '(' */
            }
        } else if (is_operator(c)) {
            /* Unary '~' is right-associative; binary operators are left-associative */
            while (!char_stack_empty(&s) && char_stack_peek(&s) != '(') {
                char top_op = char_stack_peek(&s);
                if (c == '~') {
                    if (precedence(top_op) > precedence(c)) {
                        postfix[k++] = char_stack_pop(&s);
                    } else {
                        break;
                    }
                } else {
                    if (precedence(top_op) >= precedence(c)) {
                        postfix[k++] = char_stack_pop(&s);
                    } else {
                        break;
                    }
                }
            }
            char_stack_push(&s, c);
        } else {
            return 0; /* Unsupported character */
        }
    }

    while (!char_stack_empty(&s)) {
        postfix[k++] = char_stack_pop(&s);
    }
    postfix[k] = '\0';
    return k > 0;
}

int evaluate_postfix(const char *postfix, const int var_values[26]) {
    IntStack s;
    int_stack_init(&s);

    for (int i = 0; postfix[i] != '\0'; i++) {
        char c = postfix[i];
        if (c == '0' || c == '1') {
            int_stack_push(&s, c - '0');
        } else if (isalpha((unsigned char)c)) {
            int idx = toupper((unsigned char)c) - 'A';
            int_stack_push(&s, var_values[idx] ? 1 : 0);
        } else if (c == '~') {
            int a = int_stack_pop(&s);
            int_stack_push(&s, !a);
        } else if (is_operator(c)) {
            int b = int_stack_pop(&s);
            int a = int_stack_pop(&s);
            if (c == '&')      int_stack_push(&s, a & b);
            else if (c == '|') int_stack_push(&s, a | b);
            else if (c == '^') int_stack_push(&s, a ^ b);
        }
    }
    return int_stack_pop(&s);
}

/* =========================================================
 * BINARY EXPRESSION TREE & TRAVERSALS
 * ========================================================= */

static ExprTreeNode *create_tree_node(char token) {
    ExprTreeNode *node = (ExprTreeNode *)malloc(sizeof(ExprTreeNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed for ExprTreeNode.\n");
        exit(EXIT_FAILURE);
    }
    node->token = token;
    node->left = NULL;
    node->right = NULL;
    return node;
}

ExprTreeNode *build_expr_tree(const char *postfix) {
    TreeStack s;
    tree_stack_init(&s);

    for (int i = 0; postfix[i] != '\0'; i++) {
        char c = postfix[i];
        if (isalpha((unsigned char)c) || c == '0' || c == '1') {
            tree_stack_push(&s, create_tree_node(c));
        } else if (c == '~') {
            ExprTreeNode *node = create_tree_node(c);
            node->right = tree_stack_pop(&s);
            tree_stack_push(&s, node);
        } else if (is_operator(c)) {
            ExprTreeNode *node = create_tree_node(c);
            node->right = tree_stack_pop(&s);
            node->left = tree_stack_pop(&s);
            tree_stack_push(&s, node);
        }
    }
    return tree_stack_pop(&s);
}

void preorder_expr_tree(const ExprTreeNode *root) {
    if (!root) return;
    printf("%c ", root->token);
    preorder_expr_tree(root->left);
    preorder_expr_tree(root->right);
}

void inorder_expr_tree(const ExprTreeNode *root) {
    if (!root) return;
    if (is_operator(root->token)) printf("(");
    if (root->token == '~') {
        printf("~");
        inorder_expr_tree(root->right);
    } else {
        inorder_expr_tree(root->left);
        printf("%c", root->token);
        inorder_expr_tree(root->right);
    }
    if (is_operator(root->token)) printf(")");
}

void postorder_expr_tree(const ExprTreeNode *root) {
    if (!root) return;
    postorder_expr_tree(root->left);
    postorder_expr_tree(root->right);
    printf("%c ", root->token);
}

int evaluate_expr_tree(const ExprTreeNode *root, const int var_values[26]) {
    if (!root) return 0;
    if (root->token == '0' || root->token == '1') {
        return root->token - '0';
    }
    if (isalpha((unsigned char)root->token)) {
        return var_values[toupper((unsigned char)root->token) - 'A'] ? 1 : 0;
    }
    if (root->token == '~') {
        return !evaluate_expr_tree(root->right, var_values);
    }
    int left_val  = evaluate_expr_tree(root->left, var_values);
    int right_val = evaluate_expr_tree(root->right, var_values);

    switch (root->token) {
        case '&': return left_val & right_val;
        case '|': return left_val | right_val;
        case '^': return left_val ^ right_val;
        default:  return 0;
    }
}

void free_expr_tree(ExprTreeNode *root) {
    if (!root) return;
    free_expr_tree(root->left);
    free_expr_tree(root->right);
    free(root);
}

/* =========================================================
 * DYNAMIC 2D ARRAY TRUTH TABLE FOR BOOLEAN EXPRESSIONS
 * ========================================================= */

void generate_expr_truth_table(const char *infix) {
    char postfix[MAX_EXPR];
    if (!infix_to_postfix(infix, postfix)) {
        printf("Invalid Boolean expression or mismatched brackets!\n");
        return;
    }

    ExprTreeNode *root = build_expr_tree(postfix);
    if (!root) {
        printf("Could not build expression tree.\n");
        return;
    }

    /* Collect unique variables A-Z */
    int seen[26] = {0};
    char vars[MAX_VARS];
    int var_count = 0;

    for (int i = 0; postfix[i] != '\0'; i++) {
        if (isalpha((unsigned char)postfix[i])) {
            int idx = toupper((unsigned char)postfix[i]) - 'A';
            if (!seen[idx] && var_count < MAX_VARS) {
                seen[idx] = 1;
                vars[var_count++] = (char)('A' + idx);
            }
        }
    }

    int rows = 1 << var_count;
    int cols = var_count + 1;

    /* Dynamically allocate 2D truth table */
    int **table = (int **)malloc((size_t)rows * sizeof(int *));
    for (int r = 0; r < rows; r++) {
        table[r] = (int *)calloc((size_t)cols, sizeof(int));
    }

    int var_values[26] = {0};
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < var_count; c++) {
            int bit = (r >> (var_count - 1 - c)) & 1;
            table[r][c] = bit;
            var_values[vars[c] - 'A'] = bit;
        }
        table[r][var_count] = evaluate_expr_tree(root, var_values);
    }

    printf("\n--- Truth Table for: %s ---\n", infix);
    printf("Postfix : %s\n", postfix);
    printf("Preorder: "); preorder_expr_tree(root); printf("\n");
    printf("Inorder : "); inorder_expr_tree(root);  printf("\n\n");

    for (int c = 0; c < var_count; c++) {
        printf(" %c |", vars[c]);
    }
    printf(" OUT\n");
    for (int c = 0; c < var_count; c++) {
        printf("---+");
    }
    printf("-----\n");

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < var_count; c++) {
            printf(" %d |", table[r][c]);
        }
        printf("  %d\n", table[r][var_count]);
    }

    for (int r = 0; r < rows; r++) {
        free(table[r]);
    }
    free(table);
    free_expr_tree(root);
}
