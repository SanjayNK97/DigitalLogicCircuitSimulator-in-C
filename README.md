# Digital Logic Circuit Simulator in C

A **Digital Logic Circuit Simulator & Boolean Expression Analyzer** built in **pure C** (with both a **Win32 GDI Desktop GUI** and a **Console CLI**) for **Code::Blocks** (MinGW GCC), designed as a **VTU Semester 3 DSA Microproject** (`1BCS305` & `1BCSL306`).

## Features
- **Interactive Win32 Desktop GUI (`src/gui_win32.c`):**
  - Place `INPUT`, `AND`, `OR`, `NOT`, `NAND`, `NOR`, `XOR`, `XNOR`, and `OUTPUT` gates on a grid canvas.
  - Connect directed wires, drag gates to rearrange, click `INPUT` gates to toggle `0`/`1`, and view live green/gray signal propagation.
  - Load **Half Adder** and **Full Adder** presets with one click.
  - Analyze Boolean expressions (e.g., `(A & B) | ~C`) and view live **Truth Tables** in the side panel.
- **Console CLI & Automated Tests (`src/main.c`):**
  - Full menu-driven console interface + `--test` automated assertion suite.

## DSA Concepts Implemented

| DSA Concept | Syllabus Mapping | Implementation in Project |
|---|---|---|
| **Structures & Dynamic Memory (`malloc`/`calloc`/`free`)** | Module 1 | `GateNode`, `WireEdge`, `CircuitGraph`, `ExprTreeNode`, dynamic truth tables |
| **1D & 2D Arrays** | Module 1 | Circuit adjacency matrix (`adj_matrix[MAX_GATES][MAX_GATES]`), 2D truth table |
| **Stacks** | Module 2 | Bracket validation, Infix-to-Postfix conversion, Postfix evaluation |
| **Queues (FIFO)** | Module 2 | Topological BFS circuit evaluation & BFS reachability |
| **Singly Linked Lists** | Module 3 | Dynamic gate list & outgoing wire adjacency lists |
| **Binary Expression Trees** | Module 4 / Lab | Build from postfix; Preorder, Inorder, Postorder traversals & evaluation |
| **Graphs (DAG)** | Lab / Module 4 | Gates = vertices, wires = directed edges; DFS cycle detection & BFS |

## How to Build & Run

### Option 1: Code::Blocks (Recommended)
1. Open `DigitalLogicCircuitSimulator_C.cbp` in **Code::Blocks**.
2. Select target **`GUI_Debug`** (or **`GUI_Release`**) for the desktop UI, or **`CLI_Console`** for the terminal version.
3. Click **Build and Run** (`F9`).

### Option 2: Command Line (MinGW GCC)
**Win32 GUI:**
```bash
gcc -Wall -Wextra -std=c99 -Iinclude src/gui_win32.c src/stack_expr.c src/circuit_graph.c -o simulator_gui.exe -mwindows -lgdi32 -luser32
./simulator_gui.exe
```

**Console CLI & Automated Tests:**
```bash
gcc -Wall -Wextra -std=c99 -Iinclude src/main.c src/stack_expr.c src/circuit_graph.c -o simulator.exe
./simulator.exe --test
```
