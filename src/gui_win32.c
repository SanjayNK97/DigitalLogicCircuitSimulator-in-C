#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../include/circuit.h"

/* =========================================================
 * CONTROL IDs & CONSTANTS
 * ========================================================= */

#define IDC_BTN_INPUT       101
#define IDC_BTN_AND         102
#define IDC_BTN_OR          103
#define IDC_BTN_NOT         104
#define IDC_BTN_NAND        105
#define IDC_BTN_NOR         106
#define IDC_BTN_XOR         107
#define IDC_BTN_XNOR        108
#define IDC_BTN_OUTPUT      109

#define IDC_BTN_INTERACT    110
#define IDC_BTN_WIRE        111
#define IDC_BTN_DELETE      112
#define IDC_BTN_HALF_ADDER  113
#define IDC_BTN_FULL_ADDER  114
#define IDC_BTN_CLEAR       115
#define IDC_BTN_CIRCUIT_TT  116

#define IDC_EDIT_EXPR       120
#define IDC_BTN_EVAL_EXPR   121
#define IDC_EDIT_PANEL      122

#define GATE_W 92
#define GATE_H 46
#define CANVAS_TOP 78
#define PANEL_W 340

typedef enum {
    MODE_INTERACT = 0,
    MODE_PLACE_GATE,
    MODE_WIRE_FROM,
    MODE_WIRE_TO,
    MODE_DELETE
} UIMode;

typedef struct {
    int x;
    int y;
    int valid;
} GatePos;

/* Global UI State */
static CircuitGraph *g_cg = NULL;
static GatePos g_pos[MAX_GATES];
static UIMode g_mode = MODE_INTERACT;
static GateType g_place_type = GATE_AND;
static int g_wire_from_id = -1;
static int g_drag_gate_id = -1;
static int g_drag_off_x = 0;
static int g_drag_off_y = 0;
static int g_was_dragged = 0;

static HWND g_hwndMain = NULL;
static HWND g_hwndExpr = NULL;
static HWND g_hwndPanel = NULL;
static HWND g_hwndStatus = NULL;
static HFONT g_hFontUI = NULL;
static HFONT g_hFontMono = NULL;

/* =========================================================
 * LAYOUT & STATUS HELPERS
 * ========================================================= */

static void set_status(const char *msg) {
    if (g_hwndStatus) {
        SetWindowTextA(g_hwndStatus, msg);
    }
}

static void auto_layout_half_adder(void) {
    memset(g_pos, 0, sizeof(g_pos));
    /* IDs: 0:A, 1:B, 2:XOR_SUM, 3:AND_CARRY, 4:SUM, 5:CARRY */
    g_pos[0] = (GatePos){60,  130, 1};
    g_pos[1] = (GatePos){60,  250, 1};
    g_pos[2] = (GatePos){260, 130, 1};
    g_pos[3] = (GatePos){260, 250, 1};
    g_pos[4] = (GatePos){460, 130, 1};
    g_pos[5] = (GatePos){460, 250, 1};
}

static void auto_layout_full_adder(void) {
    memset(g_pos, 0, sizeof(g_pos));
    /* 0:A, 1:B, 2:Cin, 3:XOR1, 4:XOR2_SUM, 5:AND1, 6:AND2, 7:OR_COUT, 8:SUM, 9:COUT */
    g_pos[0] = (GatePos){50,  120, 1};
    g_pos[1] = (GatePos){50,  220, 1};
    g_pos[2] = (GatePos){50,  340, 1};
    g_pos[3] = (GatePos){210, 160, 1};
    g_pos[5] = (GatePos){210, 280, 1};
    g_pos[4] = (GatePos){390, 140, 1};
    g_pos[6] = (GatePos){390, 250, 1};
    g_pos[7] = (GatePos){550, 290, 1};
    g_pos[8] = (GatePos){690, 140, 1};
    g_pos[9] = (GatePos){690, 290, 1};
}

static int hit_test_gate(int mx, int my) {
    GateNode *curr = g_cg->head;
    int hit = -1;
    while (curr) {
        GatePos p = g_pos[curr->id];
        if (p.valid && mx >= p.x && mx <= p.x + GATE_W &&
            my >= p.y && my <= p.y + GATE_H) {
            hit = curr->id;
        }
        curr = curr->next;
    }
    return hit;
}

/* =========================================================
 * TRUTH TABLE & EXPRESSION TEXT BUILDER FOR RIGHT PANEL
 * ========================================================= */

static void update_circuit_truth_table_panel(void) {
    char buf[8192];
    int pos = 0;

    if (detect_cycle(g_cg)) {
        SetWindowTextA(g_hwndPanel,
            "CYCLE DETECTED!\r\n"
            "Combinational circuits must be a DAG (no feedback loops).\r\n"
            "Remove the cyclic wire to simulate.");
        return;
    }

    GateNode *inputs[MAX_VARS];
    GateNode *outputs[MAX_VARS];
    int in_count = 0, out_count = 0;
    GateNode *curr = g_cg->head;
    while (curr) {
        if (curr->type == GATE_INPUT && in_count < MAX_VARS) {
            inputs[in_count++] = curr;
        } else if (curr->type == GATE_OUTPUT && out_count < MAX_VARS) {
            outputs[out_count++] = curr;
        }
        curr = curr->next;
    }

    if (in_count == 0 || out_count == 0) {
        SetWindowTextA(g_hwndPanel,
            "CIRCUIT TRUTH TABLE\r\n"
            "-------------------\r\n"
            "Add at least one INPUT gate and\r\n"
            "one OUTPUT gate to generate the\r\n"
            "circuit truth table.\r\n\r\n"
            "Tip: Click 'Half Adder' or\r\n"
            "'Full Adder' above to start!");
        return;
    }

    /* Save current input values */
    int saved_vals[MAX_VARS];
    for (int i = 0; i < in_count; i++) saved_vals[i] = inputs[i]->value;

    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos,
                    "CIRCUIT TRUTH TABLE (DAG + BFS)\r\n"
                    "================================\r\n");
    for (int i = 0; i < in_count; i++)
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, " %-4s|", inputs[i]->label);
    for (int i = 0; i < out_count; i++)
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, " %-5s|", outputs[i]->label);
    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "\r\n");

    for (int i = 0; i < in_count + out_count; i++)
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "------+");
    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "\r\n");

    int rows = 1 << in_count;
    for (int r = 0; r < rows && pos < (int)sizeof(buf) - 128; r++) {
        for (int c = 0; c < in_count; c++) {
            int bit = (r >> (in_count - 1 - c)) & 1;
            inputs[c]->value = bit;
            pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "  %d   |", bit);
        }
        evaluate_circuit_bfs(g_cg);
        for (int c = 0; c < out_count; c++) {
            pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "   %d   |", outputs[c]->value);
        }
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "\r\n");
    }

    /* Restore input values and re-evaluate */
    for (int i = 0; i < in_count; i++) inputs[i]->value = saved_vals[i];
    evaluate_circuit_bfs(g_cg);

    SetWindowTextA(g_hwndPanel, buf);
}

static void append_expr_preorder(const ExprTreeNode *root, char *buf, int *pos, int max_len) {
    if (!root || *pos >= max_len - 4) return;
    *pos += snprintf(buf + *pos, (size_t)(max_len - *pos), "%c ", root->token);
    append_expr_preorder(root->left, buf, pos, max_len);
    append_expr_preorder(root->right, buf, pos, max_len);
}

static void append_expr_inorder(const ExprTreeNode *root, char *buf, int *pos, int max_len) {
    if (!root || *pos >= max_len - 4) return;
    int is_op = (root->token == '~' || root->token == '&' || root->token == '|' || root->token == '^');
    if (is_op) *pos += snprintf(buf + *pos, (size_t)(max_len - *pos), "(");
    if (root->token == '~') {
        *pos += snprintf(buf + *pos, (size_t)(max_len - *pos), "~");
        append_expr_inorder(root->right, buf, pos, max_len);
    } else {
        append_expr_inorder(root->left, buf, pos, max_len);
        *pos += snprintf(buf + *pos, (size_t)(max_len - *pos), "%c", root->token);
        append_expr_inorder(root->right, buf, pos, max_len);
    }
    if (is_op) *pos += snprintf(buf + *pos, (size_t)(max_len - *pos), ")");
}

static void evaluate_expression_to_panel(void) {
    char infix[MAX_EXPR];
    char postfix[MAX_EXPR];
    GetWindowTextA(g_hwndExpr, infix, sizeof(infix));

    if (!validate_brackets(infix)) {
        SetWindowTextA(g_hwndPanel, "Error: Mismatched brackets in expression!");
        return;
    }
    if (!infix_to_postfix(infix, postfix)) {
        SetWindowTextA(g_hwndPanel, "Error: Invalid Boolean expression.\r\nUse A-Z, ~, &, |, ^, ()");
        return;
    }

    ExprTreeNode *root = build_expr_tree(postfix);
    if (!root) return;

    char buf[8192];
    int pos = 0;
    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos,
                    "BOOLEAN EXPRESSION ANALYZER\r\n"
                    "===========================\r\n"
                    "Infix   : %s\r\n"
                    "Postfix : %s\r\n"
                    "Preorder: ", infix, postfix);
    append_expr_preorder(root, buf, &pos, sizeof(buf));
    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "\r\nInorder : ");
    append_expr_inorder(root, buf, &pos, sizeof(buf));
    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "\r\n\r\n");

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

    for (int c = 0; c < var_count; c++)
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, " %c |", vars[c]);
    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, " OUT\r\n");
    for (int c = 0; c < var_count; c++)
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "---+");
    pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "-----\r\n");

    int rows = 1 << var_count;
    int var_values[26] = {0};
    for (int r = 0; r < rows && pos < (int)sizeof(buf) - 64; r++) {
        for (int c = 0; c < var_count; c++) {
            int bit = (r >> (var_count - 1 - c)) & 1;
            var_values[vars[c] - 'A'] = bit;
            pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, " %d |", bit);
        }
        int out = evaluate_expr_tree(root, var_values);
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "  %d\r\n", out);
    }

    free_expr_tree(root);
    SetWindowTextA(g_hwndPanel, buf);
}

/* =========================================================
 * GDI CANVAS RENDERING
 * ========================================================= */

static void draw_arrow_wire(HDC hdc, int x1, int y1, int x2, int y2, int signal) {
    COLORREF col = signal ? RGB(34, 197, 94) : RGB(100, 116, 139);
    HPEN pen = CreatePen(PS_SOLID, signal ? 3 : 2, col);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);

    int midX = (x1 + x2) / 2;
    MoveToEx(hdc, x1, y1, NULL);
    LineTo(hdc, midX, y1);
    LineTo(hdc, midX, y2);
    LineTo(hdc, x2, y2);

    /* Arrowhead at (x2, y2) */
    HBRUSH br = CreateSolidBrush(col);
    HBRUSH oldBr = (HBRUSH)SelectObject(hdc, br);
    POINT pts[3] = {
        {x2, y2},
        {x2 - 8, y2 - 5},
        {x2 - 8, y2 + 5}
    };
    Polygon(hdc, pts, 3);

    SelectObject(hdc, oldBr);
    DeleteObject(br);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
}

static void draw_gate_node(HDC hdc, const GateNode *g, GatePos p, int is_selected) {
    COLORREF fill, border, textCol = RGB(248, 250, 252);

    if (g->type == GATE_INPUT) {
        fill   = g->value ? RGB(22, 163, 74) : RGB(51, 65, 85);
        border = g->value ? RGB(134, 239, 172) : RGB(148, 163, 184);
    } else if (g->type == GATE_OUTPUT) {
        fill   = g->value ? RGB(234, 179, 8) : RGB(30, 41, 59);
        border = g->value ? RGB(254, 240, 138) : RGB(148, 163, 184);
        if (g->value) textCol = RGB(15, 23, 42);
    } else {
        fill   = RGB(30, 58, 138);
        border = g->value ? RGB(56, 189, 248) : RGB(96, 165, 250);
    }

    if (is_selected) {
        border = RGB(244, 63, 94);
    }

    HPEN pen = CreatePen(PS_SOLID, is_selected ? 3 : 2, border);
    HBRUSH br = CreateSolidBrush(fill);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    HBRUSH oldBr = (HBRUSH)SelectObject(hdc, br);

    RoundRect(hdc, p.x, p.y, p.x + GATE_W, p.y + GATE_H, 12, 12);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textCol);
    SelectObject(hdc, g_hFontUI);

    char topLine[32];
    char botLine[32];
    snprintf(topLine, sizeof(topLine), "G%d: %s", g->id, gate_type_name(g->type));
    snprintf(botLine, sizeof(botLine), "%s [%d]", g->label, g->value);

    RECT rTop = {p.x + 4, p.y + 4, p.x + GATE_W - 4, p.y + GATE_H / 2};
    RECT rBot = {p.x + 4, p.y + GATE_H / 2, p.x + GATE_W - 4, p.y + GATE_H - 4};
    DrawTextA(hdc, topLine, -1, &rTop, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    DrawTextA(hdc, botLine, -1, &rBot, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);
}

static void paint_canvas(HDC hdc, RECT rcClient) {
    RECT rcCanvas = {0, CANVAS_TOP, rcClient.right - PANEL_W - 10, rcClient.bottom - 26};
    HBRUSH bg = CreateSolidBrush(RGB(15, 23, 42));
    FillRect(hdc, &rcCanvas, bg);
    DeleteObject(bg);

    /* Subtle grid */
    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(30, 41, 59));
    HPEN oldPen = (HPEN)SelectObject(hdc, gridPen);
    for (int x = 20; x < rcCanvas.right; x += 25) {
        MoveToEx(hdc, x, rcCanvas.top, NULL);
        LineTo(hdc, x, rcCanvas.bottom);
    }
    for (int y = rcCanvas.top; y < rcCanvas.bottom; y += 25) {
        MoveToEx(hdc, 0, y, NULL);
        LineTo(hdc, rcCanvas.right, y);
    }
    SelectObject(hdc, oldPen);
    DeleteObject(gridPen);

    /* Draw Wires */
    GateNode *curr = g_cg->head;
    while (curr) {
        GatePos pFrom = g_pos[curr->id];
        if (pFrom.valid) {
            WireEdge *w = curr->out_wires;
            while (w) {
                GatePos pTo = g_pos[w->to_gate_id];
                if (pTo.valid) {
                    draw_arrow_wire(hdc,
                        pFrom.x + GATE_W, pFrom.y + GATE_H / 2,
                        pTo.x, pTo.y + GATE_H / 2,
                        curr->value);
                }
                w = w->next;
            }
        }
        curr = curr->next;
    }

    /* Draw Gates */
    curr = g_cg->head;
    while (curr) {
        if (g_pos[curr->id].valid) {
            draw_gate_node(hdc, curr, g_pos[curr->id], curr->id == g_wire_from_id);
        }
        curr = curr->next;
    }
}

/* =========================================================
 * WIN32 WINDOW PROCEDURE
 * ========================================================= */

static void create_toolbar_controls(HWND hwnd) {
    struct { int id; const char *text; int x; int y; int w; } btns[] = {
        {IDC_BTN_INPUT,      "INPUT",       10,  8, 55},
        {IDC_BTN_AND,        "AND",         70,  8, 46},
        {IDC_BTN_OR,         "OR",         121,  8, 42},
        {IDC_BTN_NOT,        "NOT",        168,  8, 46},
        {IDC_BTN_NAND,       "NAND",       219,  8, 52},
        {IDC_BTN_NOR,        "NOR",        276,  8, 46},
        {IDC_BTN_XOR,        "XOR",        327,  8, 46},
        {IDC_BTN_XNOR,       "XNOR",       378,  8, 52},
        {IDC_BTN_OUTPUT,     "OUTPUT",     435,  8, 62},

        {IDC_BTN_INTERACT,   "Interact",   510,  8, 68},
        {IDC_BTN_WIRE,       "Wire",       583,  8, 52},
        {IDC_BTN_DELETE,     "Delete",     640,  8, 58},
        {IDC_BTN_HALF_ADDER, "Half Adder", 710,  8, 82},
        {IDC_BTN_FULL_ADDER, "Full Adder", 797,  8, 80},
        {IDC_BTN_CIRCUIT_TT, "Truth Table",882,  8, 84},
        {IDC_BTN_CLEAR,      "Clear",      971,  8, 54}
    };

    for (size_t i = 0; i < sizeof(btns) / sizeof(btns[0]); i++) {
        HWND h = CreateWindowA("BUTTON", btns[i].text,
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            btns[i].x, btns[i].y, btns[i].w, 28,
            hwnd, (HMENU)(INT_PTR)btns[i].id, NULL, NULL);
        SendMessageA(h, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    }

    HWND lbl = CreateWindowA("STATIC", "Boolean Expr:",
        WS_VISIBLE | WS_CHILD, 10, 46, 86, 22, hwnd, NULL, NULL, NULL);
    SendMessageA(lbl, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);

    g_hwndExpr = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "(A & B) | ~C",
        WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        100, 43, 280, 24, hwnd, (HMENU)IDC_EDIT_EXPR, NULL, NULL);
    SendMessageA(g_hwndExpr, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);

    HWND hEval = CreateWindowA("BUTTON", "Analyze & Truth Table",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        388, 42, 150, 26, hwnd, (HMENU)IDC_BTN_EVAL_EXPR, NULL, NULL);
    SendMessageA(hEval, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);

    g_hwndPanel = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
        WS_VISIBLE | WS_CHILD | ES_MULTILINE | ES_READONLY | WS_VSCROLL | WS_HSCROLL,
        700, CANVAS_TOP, PANEL_W, 500, hwnd, (HMENU)IDC_EDIT_PANEL, NULL, NULL);
    SendMessageA(g_hwndPanel, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);

    g_hwndStatus = CreateWindowA("STATIC",
        "Mode: Interact | Click INPUT gates to toggle 0/1, or drag gates to move.",
        WS_VISIBLE | WS_CHILD, 10, 600, 800, 22, hwnd, NULL, NULL, NULL);
    SendMessageA(g_hwndStatus, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            g_hFontUI = CreateFontA(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            g_hFontMono = CreateFontA(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");
            create_toolbar_controls(hwnd);
            g_cg = create_circuit();
            load_half_adder(g_cg);
            auto_layout_half_adder();
            evaluate_circuit_bfs(g_cg);
            update_circuit_truth_table_panel();
            return 0;

        case WM_SIZE: {
            int w = LOWORD(lParam);
            int h = HIWORD(lParam);
            if (g_hwndPanel) {
                MoveWindow(g_hwndPanel, w - PANEL_W - 6, CANVAS_TOP, PANEL_W, h - CANVAS_TOP - 28, TRUE);
            }
            if (g_hwndStatus) {
                MoveWindow(g_hwndStatus, 8, h - 22, w - 16, 20, TRUE);
            }
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id >= IDC_BTN_INPUT && id <= IDC_BTN_OUTPUT) {
                g_place_type = (GateType)(id - IDC_BTN_INPUT);
                g_mode = MODE_PLACE_GATE;
                g_wire_from_id = -1;
                char msgBuf[128];
                snprintf(msgBuf, sizeof(msgBuf), "Mode: Place %s gate — click on the dark canvas.",
                         gate_type_name(g_place_type));
                set_status(msgBuf);
            } else if (id == IDC_BTN_INTERACT) {
                g_mode = MODE_INTERACT;
                g_wire_from_id = -1;
                set_status("Mode: Interact | Click INPUT gates to toggle 0/1, or drag gates.");
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (id == IDC_BTN_WIRE) {
                g_mode = MODE_WIRE_FROM;
                g_wire_from_id = -1;
                set_status("Mode: Wire | Click source gate, then destination gate.");
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (id == IDC_BTN_DELETE) {
                g_mode = MODE_DELETE;
                g_wire_from_id = -1;
                set_status("Mode: Delete | Click any gate to remove it.");
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (id == IDC_BTN_HALF_ADDER) {
                free_circuit(g_cg);
                g_cg = create_circuit();
                load_half_adder(g_cg);
                auto_layout_half_adder();
                evaluate_circuit_bfs(g_cg);
                update_circuit_truth_table_panel();
                g_mode = MODE_INTERACT;
                set_status("Loaded Half Adder preset. Click INPUT A or B to toggle 0/1.");
                InvalidateRect(hwnd, NULL, TRUE);
            } else if (id == IDC_BTN_FULL_ADDER) {
                free_circuit(g_cg);
                g_cg = create_circuit();
                load_full_adder(g_cg);
                auto_layout_full_adder();
                evaluate_circuit_bfs(g_cg);
                update_circuit_truth_table_panel();
                g_mode = MODE_INTERACT;
                set_status("Loaded Full Adder preset. Click INPUT A, B, or Cin to toggle 0/1.");
                InvalidateRect(hwnd, NULL, TRUE);
            } else if (id == IDC_BTN_CLEAR) {
                free_circuit(g_cg);
                g_cg = create_circuit();
                memset(g_pos, 0, sizeof(g_pos));
                g_wire_from_id = -1;
                update_circuit_truth_table_panel();
                set_status("Circuit cleared.");
                InvalidateRect(hwnd, NULL, TRUE);
            } else if (id == IDC_BTN_CIRCUIT_TT) {
                update_circuit_truth_table_panel();
            } else if (id == IDC_BTN_EVAL_EXPR) {
                evaluate_expression_to_panel();
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            int mx = (short)LOWORD(lParam);
            int my = (short)HIWORD(lParam);
            RECT rc;
            GetClientRect(hwnd, &rc);
            if (my < CANVAS_TOP || mx > rc.right - PANEL_W - 10) break;

            int hit = hit_test_gate(mx, my);

            if (g_mode == MODE_PLACE_GATE) {
                char lbl[16];
                snprintf(lbl, sizeof(lbl), "%s%d", gate_type_name(g_place_type), g_cg->next_id);
                if (g_place_type == GATE_INPUT) snprintf(lbl, sizeof(lbl), "IN%d", g_cg->next_id);
                if (g_place_type == GATE_OUTPUT) snprintf(lbl, sizeof(lbl), "OUT%d", g_cg->next_id);
                GateNode *g = add_gate(g_cg, g_place_type, lbl);
                if (g) {
                    g_pos[g->id] = (GatePos){mx - GATE_W / 2, my - GATE_H / 2, 1};
                    evaluate_circuit_bfs(g_cg);
                    update_circuit_truth_table_panel();
                }
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (g_mode == MODE_WIRE_FROM && hit != -1) {
                g_wire_from_id = hit;
                g_mode = MODE_WIRE_TO;
                set_status("Mode: Wire | Now click the destination gate.");
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (g_mode == MODE_WIRE_TO && hit != -1) {
                if (add_wire(g_cg, g_wire_from_id, hit)) {
                    if (detect_cycle(g_cg)) {
                        set_status("Warning: Cycle detected! Remove cyclic wire.");
                    } else {
                        evaluate_circuit_bfs(g_cg);
                        set_status("Wire connected & circuit simulated.");
                    }
                    update_circuit_truth_table_panel();
                }
                g_wire_from_id = -1;
                g_mode = MODE_WIRE_FROM;
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (g_mode == MODE_DELETE && hit != -1) {
                remove_gate(g_cg, hit);
                g_pos[hit].valid = 0;
                evaluate_circuit_bfs(g_cg);
                update_circuit_truth_table_panel();
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (g_mode == MODE_INTERACT && hit != -1) {
                g_drag_gate_id = hit;
                g_drag_off_x = mx - g_pos[hit].x;
                g_drag_off_y = my - g_pos[hit].y;
                g_was_dragged = 0;
                SetCapture(hwnd);
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (g_drag_gate_id != -1 && (wParam & MK_LBUTTON)) {
                int mx = (short)LOWORD(lParam);
                int my = (short)HIWORD(lParam);
                int nx = mx - g_drag_off_x;
                int ny = my - g_drag_off_y;
                if (ny < CANVAS_TOP + 4) ny = CANVAS_TOP + 4;
                if (nx < 4) nx = 4;
                g_pos[g_drag_gate_id].x = nx;
                g_pos[g_drag_gate_id].y = ny;
                g_was_dragged = 1;
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            if (g_drag_gate_id != -1) {
                ReleaseCapture();
                if (!g_was_dragged) {
                    GateNode *g = find_gate(g_cg, g_drag_gate_id);
                    if (g && g->type == GATE_INPUT) {
                        g->value = !g->value;
                        evaluate_circuit_bfs(g_cg);
                        update_circuit_truth_table_panel();
                        InvalidateRect(hwnd, NULL, FALSE);
                    }
                }
                g_drag_gate_id = -1;
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            paint_canvas(hdc, rc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            free_circuit(g_cg);
            DeleteObject(g_hFontUI);
            DeleteObject(g_hFontMono);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;

    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "DigitalLogicSimWin32";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassA(&wc);

    g_hwndMain = CreateWindowA(
        "DigitalLogicSimWin32",
        "Digital Logic Circuit Simulator in C (VTU DSA - Win32 GUI)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1180, 680,
        NULL, NULL, hInstance, NULL);

    ShowWindow(g_hwndMain, nCmdShow);
    UpdateWindow(g_hwndMain);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
