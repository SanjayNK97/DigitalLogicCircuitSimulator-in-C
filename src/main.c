#include <assert.h>
#include "../include/circuit.h"

/* =========================================================
 * AUTOMATED SELF-TEST SUITE (--test)
 * ========================================================= */

static int run_tests(void) {
    printf("Running automated DSA verification tests...\n");

    /* 1. Stack: Bracket Validation */
    assert(validate_brackets("((A & B) | ~C)") == 1);
    assert(validate_brackets("((A & B) | C") == 0);
    assert(validate_brackets("A & B)") == 0);

    /* 2. Stack & Expression Tree: Infix -> Postfix -> Eval */
    char postfix[MAX_EXPR];
    assert(infix_to_postfix("(A & B) | ~C", postfix) == 1);
    assert(strcmp(postfix, "AB&C~|") == 0);

    int vars[26] = {0};
    vars['A' - 'A'] = 1;
    vars['B' - 'A'] = 0;
    vars['C' - 'A'] = 0;
    assert(evaluate_postfix(postfix, vars) == 1);

    ExprTreeNode *tree = build_expr_tree(postfix);
    assert(tree != NULL);
    assert(evaluate_expr_tree(tree, vars) == 1);
    vars['C' - 'A'] = 1;
    assert(evaluate_expr_tree(tree, vars) == 0);
    free_expr_tree(tree);

    /* 3. Linked List & DAG: Half Adder BFS Evaluation */
    CircuitGraph *ha = create_circuit();
    load_half_adder(ha);
    assert(ha->gate_count == 6);
    assert(detect_cycle(ha) == 0);

    GateNode *A = find_gate(ha, 0);
    GateNode *B = find_gate(ha, 1);
    GateNode *SUM = find_gate(ha, 4);
    GateNode *CARRY = find_gate(ha, 5);

    A->value = 1; B->value = 1;
    assert(evaluate_circuit_bfs(ha) == 1);
    assert(SUM->value == 0 && CARRY->value == 1);

    A->value = 1; B->value = 0;
    assert(evaluate_circuit_bfs(ha) == 1);
    assert(SUM->value == 1 && CARRY->value == 0);
    free_circuit(ha);

    /* 4. Full Adder BFS Evaluation & Cycle Detection */
    CircuitGraph *fa = create_circuit();
    load_full_adder(fa);
    assert(fa->gate_count == 10);
    assert(detect_cycle(fa) == 0);

    GateNode *fA = find_gate(fa, 0);
    GateNode *fB = find_gate(fa, 1);
    GateNode *fCin = find_gate(fa, 2);
    GateNode *fSum = find_gate(fa, 8);
    GateNode *fCout = find_gate(fa, 9);

    fA->value = 1; fB->value = 1; fCin->value = 1;
    assert(evaluate_circuit_bfs(fa) == 1);
    assert(fSum->value == 1 && fCout->value == 1);

    /* Introduce a feedback cycle and verify DFS catches it */
    add_wire(fa, 4, 3); /* XOR2_SUM -> XOR1 */
    assert(detect_cycle(fa) == 1);
    remove_wire(fa, 4, 3);
    assert(detect_cycle(fa) == 0);

    /* Remove gate test */
    assert(remove_gate(fa, 9) == 1);
    assert(fa->gate_count == 9);
    free_circuit(fa);

    printf("All automated tests PASSED!\n");
    return 0;
}

/* =========================================================
 * INTERACTIVE CLI HELPERS
 * ========================================================= */

static void clear_stdin(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static void handle_boolean_expression(void) {
    char expr[MAX_EXPR];
    char postfix[MAX_EXPR];

    printf("\nSupported Operators: ~ (NOT), & (AND), ^ (XOR), | (OR), ()\n");
    printf("Variables: Single letters A-Z (e.g., (A & B) | ~C)\n");
    printf("Enter Boolean Expression: ");
    if (!fgets(expr, sizeof(expr), stdin)) return;
    expr[strcspn(expr, "\r\n")] = '\0';

    if (!validate_brackets(expr)) {
        printf("Error: Mismatched brackets in expression!\n");
        return;
    }
    if (!infix_to_postfix(expr, postfix)) {
        printf("Error: Could not parse expression.\n");
        return;
    }

    ExprTreeNode *root = build_expr_tree(postfix);
    printf("\nPostfix   : %s\n", postfix);
    printf("Preorder  : "); preorder_expr_tree(root);  printf("\n");
    printf("Inorder   : "); inorder_expr_tree(root);   printf("\n");
    printf("Postorder : "); postorder_expr_tree(root); printf("\n");
    free_expr_tree(root);

    generate_expr_truth_table(expr);
}

static GateType prompt_gate_type(void) {
    int choice;
    printf("\nSelect Gate Type:\n");
    printf(" 0. INPUT   1. AND   2. OR    3. NOT\n");
    printf(" 4. NAND    5. NOR   6. XOR   7. XNOR   8. OUTPUT\n");
    printf("Choice: ");
    if (scanf("%d", &choice) != 1) {
        clear_stdin();
        return GATE_AND;
    }
    clear_stdin();
    if (choice < 0 || choice > 8) return GATE_AND;
    return (GateType)choice;
}

static void set_input_values_cli(CircuitGraph *cg) {
    GateNode *curr = cg->head;
    int any = 0;
    while (curr) {
        if (curr->type == GATE_INPUT) {
            int val = 0;
            printf("Enter value (0 or 1) for INPUT G%d (%s): ", curr->id, curr->label);
            if (scanf("%d", &val) == 1) {
                curr->value = (val != 0) ? 1 : 0;
            }
            clear_stdin();
            any = 1;
        }
        curr = curr->next;
    }
    if (!any) {
        printf("No INPUT gates found in the circuit.\n");
    }
}

/* =========================================================
 * MAIN ENTRY POINT
 * ========================================================= */

int main(int argc, char *argv[]) {
    if (argc > 1 && strcmp(argv[1], "--test") == 0) {
        return run_tests();
    }

    CircuitGraph *cg = create_circuit();
    int choice;

    printf("====================================================\n");
    printf("   DIGITAL LOGIC CIRCUIT SIMULATOR IN C (VTU DSA)   \n");
    printf("====================================================\n");

    while (1) {
        printf("\n--- MAIN MENU ---\n");
        printf(" 1. Boolean Expression Analyzer (Stack + Expr Tree + Truth Table)\n");
        printf(" 2. Add Gate (Linked List)\n");
        printf(" 3. Remove Gate\n");
        printf(" 4. Add Wire (Graph Directed Edge)\n");
        printf(" 5. Remove Wire\n");
        printf(" 6. Display Gates & Wires\n");
        printf(" 7. Display Adjacency Matrix (2D Array)\n");
        printf(" 8. Check Cycle (DFS) & Reachability (BFS)\n");
        printf(" 9. Set Inputs & Simulate Circuit (Queue BFS)\n");
        printf("10. Generate Circuit Truth Table\n");
        printf("11. Load Preset: Half Adder\n");
        printf("12. Load Preset: Full Adder\n");
        printf("13. Reset Circuit\n");
        printf(" 0. Exit\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            clear_stdin();
            printf("Invalid input. Please enter a number.\n");
            continue;
        }
        clear_stdin();

        switch (choice) {
            case 1:
                handle_boolean_expression();
                break;
            case 2: {
                GateType t = prompt_gate_type();
                char label[16];
                printf("Enter gate label (e.g., A, G1, SUM): ");
                if (fgets(label, sizeof(label), stdin)) {
                    label[strcspn(label, "\r\n")] = '\0';
                    GateNode *g = add_gate(cg, t, label[0] ? label : gate_type_name(t));
                    if (g) printf("Added Gate G%d (%s - %s).\n", g->id, g->label, gate_type_name(g->type));
                }
                break;
            }
            case 3: {
                int id;
                printf("Enter Gate ID to remove: ");
                if (scanf("%d", &id) == 1) {
                    clear_stdin();
                    if (remove_gate(cg, id)) printf("Gate G%d removed.\n", id);
                    else printf("Gate G%d not found.\n", id);
                } else {
                    clear_stdin();
                }
                break;
            }
            case 4: {
                int from_id, to_id;
                printf("Enter source Gate ID and destination Gate ID (from to): ");
                if (scanf("%d %d", &from_id, &to_id) == 2) {
                    clear_stdin();
                    if (add_wire(cg, from_id, to_id)) printf("Wire G%d -> G%d added.\n", from_id, to_id);
                    else printf("Failed to add wire (invalid IDs or self-loop).\n");
                } else {
                    clear_stdin();
                }
                break;
            }
            case 5: {
                int from_id, to_id;
                printf("Enter source Gate ID and destination Gate ID to remove: ");
                if (scanf("%d %d", &from_id, &to_id) == 2) {
                    clear_stdin();
                    if (remove_wire(cg, from_id, to_id)) printf("Wire G%d -> G%d removed.\n", from_id, to_id);
                    else printf("Wire not found.\n");
                } else {
                    clear_stdin();
                }
                break;
            }
            case 6:
                display_gates(cg);
                break;
            case 7:
                display_adjacency_matrix(cg);
                break;
            case 8: {
                if (detect_cycle(cg)) {
                    printf("Cycle Detected: YES (Invalid combinational feedback loop!)\n");
                } else {
                    printf("Cycle Detected: NO (Valid DAG)\n");
                }
                int start_id;
                printf("Enter starting Gate ID for BFS reachability: ");
                if (scanf("%d", &start_id) == 1) {
                    clear_stdin();
                    check_reachability_bfs(cg, start_id);
                } else {
                    clear_stdin();
                }
                break;
            }
            case 9:
                set_input_values_cli(cg);
                if (evaluate_circuit_bfs(cg)) {
                    printf("\nSimulation complete!\n");
                    display_gates(cg);
                }
                break;
            case 10:
                generate_circuit_truth_table(cg);
                break;
            case 11:
                free_circuit(cg);
                cg = create_circuit();
                load_half_adder(cg);
                printf("Loaded Half Adder preset circuit.\n");
                display_gates(cg);
                break;
            case 12:
                free_circuit(cg);
                cg = create_circuit();
                load_full_adder(cg);
                printf("Loaded Full Adder preset circuit.\n");
                display_gates(cg);
                break;
            case 13:
                free_circuit(cg);
                cg = create_circuit();
                printf("Circuit reset.\n");
                break;
            case 0:
                free_circuit(cg);
                printf("Goodbye!\n");
                return 0;
            default:
                printf("Invalid choice. Try again.\n");
        }
    }
}
