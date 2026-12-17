#include "../include/circuit.h"

/* =========================================================
 * QUEUE IMPLEMENTATION (Module 2: FIFO Queue)
 * ========================================================= */

void queue_init(IntQueue *q) {
    q->front = 0;
    q->rear  = -1;
    q->count = 0;
}

int queue_empty(const IntQueue *q) {
    return q->count == 0;
}

void enqueue(IntQueue *q, int val) {
    if (q->count < MAX_GATES) {
        q->rear = (q->rear + 1) % MAX_GATES;
        q->data[q->rear] = val;
        q->count++;
    }
}

int dequeue(IntQueue *q) {
    if (q->count > 0) {
        int val = q->data[q->front];
        q->front = (q->front + 1) % MAX_GATES;
        q->count--;
        return val;
    }
    return -1;
}

/* =========================================================
 * CIRCUIT & LINKED LIST GATE MANAGEMENT (Module 1 & 3)
 * ========================================================= */

const char *gate_type_name(GateType type) {
    switch (type) {
        case GATE_INPUT:  return "INPUT";
        case GATE_AND:    return "AND";
        case GATE_OR:     return "OR";
        case GATE_NOT:    return "NOT";
        case GATE_NAND:   return "NAND";
        case GATE_NOR:    return "NOR";
        case GATE_XOR:    return "XOR";
        case GATE_XNOR:   return "XNOR";
        case GATE_OUTPUT: return "OUTPUT";
        default:          return "UNKNOWN";
    }
}

CircuitGraph *create_circuit(void) {
    CircuitGraph *cg = (CircuitGraph *)calloc(1, sizeof(CircuitGraph));
    if (!cg) {
        fprintf(stderr, "Memory allocation failed for CircuitGraph.\n");
        exit(EXIT_FAILURE);
    }
    cg->head = NULL;
    cg->gate_count = 0;
    cg->next_id = 0;
    return cg;
}

void free_circuit(CircuitGraph *cg) {
    if (!cg) return;
    GateNode *curr = cg->head;
    while (curr) {
        WireEdge *w = curr->out_wires;
        while (w) {
            WireEdge *tmp_w = w;
            w = w->next;
            free(tmp_w);
        }
        GateNode *tmp_g = curr;
        curr = curr->next;
        free(tmp_g);
    }
    free(cg);
}

GateNode *find_gate(const CircuitGraph *cg, int id) {
    GateNode *curr = cg->head;
    while (curr) {
        if (curr->id == id) return curr;
        curr = curr->next;
    }
    return NULL;
}

GateNode *add_gate(CircuitGraph *cg, GateType type, const char *label) {
    if (cg->next_id >= MAX_GATES) {
        printf("Maximum gate limit (%d) reached.\n", MAX_GATES);
        return NULL;
    }

    GateNode *node = (GateNode *)malloc(sizeof(GateNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed for GateNode.\n");
        exit(EXIT_FAILURE);
    }

    node->id = cg->next_id++;
    strncpy(node->label, label, sizeof(node->label) - 1);
    node->label[sizeof(node->label) - 1] = '\0';
    node->type = type;
    node->value = 0;
    node->out_wires = NULL;
    node->next = NULL;

    /* Append to singly linked list */
    if (!cg->head) {
        cg->head = node;
    } else {
        GateNode *curr = cg->head;
        while (curr->next) {
            curr = curr->next;
        }
        curr->next = node;
    }
    cg->gate_count++;
    return node;
}

int remove_gate(CircuitGraph *cg, int id) {
    GateNode *target = find_gate(cg, id);
    if (!target) return 0;

    /* Remove all incoming wires to 'id' from other gates */
    GateNode *curr = cg->head;
    while (curr) {
        if (curr->id != id) {
            remove_wire(cg, curr->id, id);
        }
        curr = curr->next;
    }

    /* Clear outgoing matrix entries and free outgoing wires */
    WireEdge *w = target->out_wires;
    while (w) {
        cg->adj_matrix[id][w->to_gate_id] = 0;
        WireEdge *tmp = w;
        w = w->next;
        free(tmp);
    }

    /* Unlink from gate linked list */
    if (cg->head == target) {
        cg->head = target->next;
    } else {
        GateNode *prev = cg->head;
        while (prev && prev->next != target) {
            prev = prev->next;
        }
        if (prev) prev->next = target->next;
    }

    free(target);
    cg->gate_count--;
    return 1;
}

void display_gates(const CircuitGraph *cg) {
    if (!cg->head) {
        printf("\n[Circuit is empty]\n");
        return;
    }
    printf("\n=== Circuit Gates (Linked List) ===\n");
    printf(" ID | Label          | Type   | Val | Outgoing Wires\n");
    printf("----+----------------+--------+-----+----------------\n");
    GateNode *curr = cg->head;
    while (curr) {
        printf(" %2d | %-14s | %-6s |  %d  | ",
               curr->id, curr->label, gate_type_name(curr->type), curr->value);
        WireEdge *w = curr->out_wires;
        if (!w) {
            printf("None");
        }
        while (w) {
            printf("G%d ", w->to_gate_id);
            w = w->next;
        }
        printf("\n");
        curr = curr->next;
    }
}

/* =========================================================
 * WIRE MANAGEMENT & ADJACENCY MATRIX (Module 1 & 4: Graph)
 * ========================================================= */

int add_wire(CircuitGraph *cg, int from_id, int to_id) {
    GateNode *from = find_gate(cg, from_id);
    GateNode *to   = find_gate(cg, to_id);
    if (!from || !to || from_id == to_id) {
        return 0;
    }

    if (cg->adj_matrix[from_id][to_id]) {
        return 1; /* Wire already exists */
    }

    WireEdge *edge = (WireEdge *)malloc(sizeof(WireEdge));
    if (!edge) {
        fprintf(stderr, "Memory allocation failed for WireEdge.\n");
        exit(EXIT_FAILURE);
    }
    edge->to_gate_id = to_id;
    edge->next = from->out_wires;
    from->out_wires = edge;

    cg->adj_matrix[from_id][to_id] = 1;
    return 1;
}

int remove_wire(CircuitGraph *cg, int from_id, int to_id) {
    GateNode *from = find_gate(cg, from_id);
    if (!from) return 0;

    WireEdge *curr = from->out_wires;
    WireEdge *prev = NULL;
    while (curr) {
        if (curr->to_gate_id == to_id) {
            if (prev) prev->next = curr->next;
            else      from->out_wires = curr->next;
            free(curr);
            cg->adj_matrix[from_id][to_id] = 0;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

void display_adjacency_matrix(const CircuitGraph *cg) {
    printf("\n=== Circuit Adjacency Matrix (2D Array) ===\n    ");
    for (int i = 0; i < cg->next_id; i++) {
        if (find_gate(cg, i)) printf("G%-2d ", i);
    }
    printf("\n");

    for (int i = 0; i < cg->next_id; i++) {
        if (!find_gate(cg, i)) continue;
        printf("G%-2d ", i);
        for (int j = 0; j < cg->next_id; j++) {
            if (find_gate(cg, j)) {
                printf(" %d  ", cg->adj_matrix[i][j]);
            }
        }
        printf("\n");
    }
}

/* =========================================================
 * GRAPH ALGORITHMS: CYCLE DETECTION (DFS) & BFS
 * ========================================================= */

static int dfs_cycle_util(const CircuitGraph *cg, int u, int state[MAX_GATES]) {
    state[u] = 1; /* Visiting */
    GateNode *g = find_gate(cg, u);
    if (g) {
        WireEdge *w = g->out_wires;
        while (w) {
            int v = w->to_gate_id;
            if (state[v] == 1) return 1; /* Back-edge -> Cycle! */
            if (state[v] == 0 && dfs_cycle_util(cg, v, state)) return 1;
            w = w->next;
        }
    }
    state[u] = 2; /* Visited */
    return 0;
}

int detect_cycle(const CircuitGraph *cg) {
    int state[MAX_GATES] = {0};
    GateNode *curr = cg->head;
    while (curr) {
        if (state[curr->id] == 0) {
            if (dfs_cycle_util(cg, curr->id, state)) {
                return 1;
            }
        }
        curr = curr->next;
    }
    return 0;
}

void check_reachability_bfs(const CircuitGraph *cg, int start_id) {
    if (!find_gate(cg, start_id)) {
        printf("Gate G%d not found.\n", start_id);
        return;
    }

    int visited[MAX_GATES] = {0};
    IntQueue q;
    queue_init(&q);

    visited[start_id] = 1;
    enqueue(&q, start_id);

    printf("Reachable gates from G%d (BFS): ", start_id);
    while (!queue_empty(&q)) {
        int u = dequeue(&q);
        GateNode *g = find_gate(cg, u);
        if (g) {
            printf("G%d(%s) ", g->id, g->label);
            WireEdge *w = g->out_wires;
            while (w) {
                if (!visited[w->to_gate_id]) {
                    visited[w->to_gate_id] = 1;
                    enqueue(&q, w->to_gate_id);
                }
                w = w->next;
            }
        }
    }
    printf("\n");
}

/* =========================================================
 * TOPOLOGICAL BFS CIRCUIT EVALUATION
 * ========================================================= */

static int compute_gate_output(GateType type, const int inputs[], int count) {
    if (count == 0) return 0;
    switch (type) {
        case GATE_NOT:
            return !inputs[0];
        case GATE_OUTPUT:
            return inputs[0];
        case GATE_AND: {
            int res = 1;
            for (int i = 0; i < count; i++) res &= inputs[i];
            return res;
        }
        case GATE_OR: {
            int res = 0;
            for (int i = 0; i < count; i++) res |= inputs[i];
            return res;
        }
        case GATE_NAND: {
            int res = 1;
            for (int i = 0; i < count; i++) res &= inputs[i];
            return !res;
        }
        case GATE_NOR: {
            int res = 0;
            for (int i = 0; i < count; i++) res |= inputs[i];
            return !res;
        }
        case GATE_XOR: {
            int res = 0;
            for (int i = 0; i < count; i++) res ^= inputs[i];
            return res;
        }
        case GATE_XNOR: {
            int res = 0;
            for (int i = 0; i < count; i++) res ^= inputs[i];
            return !res;
        }
        default:
            return 0;
    }
}

int evaluate_circuit_bfs(CircuitGraph *cg) {
    if (detect_cycle(cg)) {
        printf("Error: Feedback cycle detected! Combinational circuit must be a DAG.\n");
        return 0;
    }

    int indegree[MAX_GATES] = {0};
    int gate_inputs[MAX_GATES][MAX_GATES];
    int gate_in_count[MAX_GATES] = {0};

    /* Compute in-degrees using adjacency matrix */
    for (int i = 0; i < cg->next_id; i++) {
        if (!find_gate(cg, i)) continue;
        for (int j = 0; j < cg->next_id; j++) {
            if (cg->adj_matrix[i][j]) {
                indegree[j]++;
            }
        }
    }

    IntQueue q;
    queue_init(&q);

    GateNode *curr = cg->head;
    while (curr) {
        if (indegree[curr->id] == 0) {
            enqueue(&q, curr->id);
        }
        curr = curr->next;
    }

    int processed = 0;
    while (!queue_empty(&q)) {
        int u = dequeue(&q);
        GateNode *g = find_gate(cg, u);
        if (!g) continue;

        if (g->type != GATE_INPUT) {
            g->value = compute_gate_output(g->type, gate_inputs[u], gate_in_count[u]);
        }
        processed++;

        WireEdge *w = g->out_wires;
        while (w) {
            int v = w->to_gate_id;
            gate_inputs[v][gate_in_count[v]++] = g->value;
            indegree[v]--;
            if (indegree[v] == 0) {
                enqueue(&q, v);
            }
            w = w->next;
        }
    }

    return processed == cg->gate_count;
}

void generate_circuit_truth_table(CircuitGraph *cg) {
    if (detect_cycle(cg)) {
        printf("Error: Cannot generate truth table for cyclic circuit.\n");
        return;
    }

    GateNode *inputs[MAX_VARS];
    GateNode *outputs[MAX_VARS];
    int in_count = 0, out_count = 0;

    GateNode *curr = cg->head;
    while (curr) {
        if (curr->type == GATE_INPUT && in_count < MAX_VARS) {
            inputs[in_count++] = curr;
        } else if (curr->type == GATE_OUTPUT && out_count < MAX_VARS) {
            outputs[out_count++] = curr;
        }
        curr = curr->next;
    }

    if (in_count == 0 || out_count == 0) {
        printf("Circuit must have at least one INPUT and one OUTPUT gate.\n");
        return;
    }

    int rows = 1 << in_count;
    int cols = in_count + out_count;

    int **table = (int **)malloc((size_t)rows * sizeof(int *));
    for (int r = 0; r < rows; r++) {
        table[r] = (int *)calloc((size_t)cols, sizeof(int));
    }

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < in_count; c++) {
            int bit = (r >> (in_count - 1 - c)) & 1;
            inputs[c]->value = bit;
            table[r][c] = bit;
        }
        evaluate_circuit_bfs(cg);
        for (int c = 0; c < out_count; c++) {
            table[r][in_count + c] = outputs[c]->value;
        }
    }

    printf("\n=== Circuit Truth Table ===\n");
    for (int c = 0; c < in_count; c++)  printf(" %-4s |", inputs[c]->label);
    for (int c = 0; c < out_count; c++) printf(" %-4s |", outputs[c]->label);
    printf("\n");
    for (int c = 0; c < cols; c++)      printf("------+");
    printf("\n");

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            printf("  %d   |", table[r][c]);
        }
        printf("\n");
    }

    for (int r = 0; r < rows; r++) {
        free(table[r]);
    }
    free(table);
}

/* =========================================================
 * PRESET CIRCUITS (HALF ADDER & FULL ADDER)
 * ========================================================= */

void load_half_adder(CircuitGraph *cg) {
    GateNode *A     = add_gate(cg, GATE_INPUT,  "A");
    GateNode *B     = add_gate(cg, GATE_INPUT,  "B");
    GateNode *xor1  = add_gate(cg, GATE_XOR,    "XOR_SUM");
    GateNode *and1  = add_gate(cg, GATE_AND,    "AND_CARRY");
    GateNode *SUM   = add_gate(cg, GATE_OUTPUT, "SUM");
    GateNode *CARRY = add_gate(cg, GATE_OUTPUT, "CARRY");

    add_wire(cg, A->id, xor1->id);
    add_wire(cg, B->id, xor1->id);
    add_wire(cg, A->id, and1->id);
    add_wire(cg, B->id, and1->id);
    add_wire(cg, xor1->id, SUM->id);
    add_wire(cg, and1->id, CARRY->id);
}

void load_full_adder(CircuitGraph *cg) {
    GateNode *A     = add_gate(cg, GATE_INPUT,  "A");
    GateNode *B     = add_gate(cg, GATE_INPUT,  "B");
    GateNode *Cin   = add_gate(cg, GATE_INPUT,  "Cin");
    GateNode *xor1  = add_gate(cg, GATE_XOR,    "XOR1");
    GateNode *xor2  = add_gate(cg, GATE_XOR,    "XOR2_SUM");
    GateNode *and1  = add_gate(cg, GATE_AND,    "AND1");
    GateNode *and2  = add_gate(cg, GATE_AND,    "AND2");
    GateNode *or1   = add_gate(cg, GATE_OR,     "OR_COUT");
    GateNode *SUM   = add_gate(cg, GATE_OUTPUT, "SUM");
    GateNode *COUT  = add_gate(cg, GATE_OUTPUT, "COUT");

    add_wire(cg, A->id, xor1->id);
    add_wire(cg, B->id, xor1->id);
    add_wire(cg, xor1->id, xor2->id);
    add_wire(cg, Cin->id, xor2->id);
    add_wire(cg, xor2->id, SUM->id);

    add_wire(cg, A->id, and1->id);
    add_wire(cg, B->id, and1->id);
    add_wire(cg, xor1->id, and2->id);
    add_wire(cg, Cin->id, and2->id);
    add_wire(cg, and1->id, or1->id);
    add_wire(cg, and2->id, or1->id);
    add_wire(cg, or1->id, COUT->id);
}
