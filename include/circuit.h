#ifndef CIRCUIT_H
#define CIRCUIT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_GATES 64
#define MAX_EXPR  256
#define MAX_VARS  8

/* =========================================================
 * 1. STRUCTURES & ENUMS (Module 1: Structures & DMA)
 * ========================================================= */

typedef enum {
    GATE_INPUT = 0,
    GATE_AND,
    GATE_OR,
    GATE_NOT,
    GATE_NAND,
    GATE_NOR,
    GATE_XOR,
    GATE_XNOR,
    GATE_OUTPUT
} GateType;

/* Adjacency list node for outgoing wires (Module 3: Linked List) */
typedef struct WireEdge {
    int to_gate_id;
    struct WireEdge *next;
} WireEdge;

/* Self-referential Gate node in a Singly Linked List (Module 3) */
typedef struct GateNode {
    int id;
    char label[16];
    GateType type;
    int value;               /* Current logic state: 0 or 1 */
    WireEdge *out_wires;     /* Linked list of outgoing connections */
    struct GateNode *next;   /* Next gate in circuit linked list */
} GateNode;

/* Circuit Graph (DAG: Gates = Vertices, Wires = Directed Edges) */
typedef struct {
    GateNode *head;          /* Head of Gate Linked List */
    int gate_count;
    int next_id;
    int adj_matrix[MAX_GATES][MAX_GATES]; /* 2D Array representation */
} CircuitGraph;

/* =========================================================
 * 2. BINARY EXPRESSION TREE (Module 4: Trees)
 * ========================================================= */

typedef struct ExprTreeNode {
    char token; /* Operator (&, |, ~, ^) or Variable (A-Z) or Constant (0/1) */
    struct ExprTreeNode *left;
    struct ExprTreeNode *right;
} ExprTreeNode;

/* =========================================================
 * 3. STACKS & QUEUES (Module 2: Stacks & Queues)
 * ========================================================= */

typedef struct {
    char data[MAX_EXPR];
    int top;
} CharStack;

typedef struct {
    int data[MAX_EXPR];
    int top;
} IntStack;

typedef struct {
    ExprTreeNode *data[MAX_EXPR];
    int top;
} TreeStack;

typedef struct {
    int data[MAX_GATES];
    int front;
    int rear;
    int count;
} IntQueue;

/* =========================================================
 * FUNCTION PROTOTYPES — stack_expr.c
 * ========================================================= */

void char_stack_init(CharStack *s);
int  char_stack_empty(const CharStack *s);
void char_stack_push(CharStack *s, char c);
char char_stack_pop(CharStack *s);
char char_stack_peek(const CharStack *s);

void int_stack_init(IntStack *s);
void int_stack_push(IntStack *s, int v);
int  int_stack_pop(IntStack *s);

void tree_stack_init(TreeStack *s);
void tree_stack_push(TreeStack *s, ExprTreeNode *node);
ExprTreeNode *tree_stack_pop(TreeStack *s);

int  validate_brackets(const char *expr);
int  infix_to_postfix(const char *infix, char *postfix);
int  evaluate_postfix(const char *postfix, const int var_values[26]);

ExprTreeNode *build_expr_tree(const char *postfix);
void preorder_expr_tree(const ExprTreeNode *root);
void inorder_expr_tree(const ExprTreeNode *root);
void postorder_expr_tree(const ExprTreeNode *root);
int  evaluate_expr_tree(const ExprTreeNode *root, const int var_values[26]);
void free_expr_tree(ExprTreeNode *root);

void generate_expr_truth_table(const char *infix);

/* =========================================================
 * FUNCTION PROTOTYPES — circuit_graph.c
 * ========================================================= */

void queue_init(IntQueue *q);
int  queue_empty(const IntQueue *q);
void enqueue(IntQueue *q, int val);
int  dequeue(IntQueue *q);

const char *gate_type_name(GateType type);
CircuitGraph *create_circuit(void);
void free_circuit(CircuitGraph *cg);

GateNode *find_gate(const CircuitGraph *cg, int id);
GateNode *add_gate(CircuitGraph *cg, GateType type, const char *label);
int  remove_gate(CircuitGraph *cg, int id);
void display_gates(const CircuitGraph *cg);

int  add_wire(CircuitGraph *cg, int from_id, int to_id);
int  remove_wire(CircuitGraph *cg, int from_id, int to_id);
void display_adjacency_matrix(const CircuitGraph *cg);

int  detect_cycle(const CircuitGraph *cg);
void check_reachability_bfs(const CircuitGraph *cg, int start_id);
int  evaluate_circuit_bfs(CircuitGraph *cg);
void generate_circuit_truth_table(CircuitGraph *cg);

void load_half_adder(CircuitGraph *cg);
void load_full_adder(CircuitGraph *cg);

#endif /* CIRCUIT_H */
