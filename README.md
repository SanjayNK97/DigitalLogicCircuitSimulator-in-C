# Digital Logic Circuit Simulator in C

A console-based **Digital Logic Circuit Simulator & Boolean Expression Analyzer** built in C for **Code::Blocks** (MinGW GCC), designed as a **VTU Semester 3 DSA Microproject** (`1BCS305` & `1BCSL306`).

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

### Option 1: Code::Blocks
1. Open `DigitalLogicCircuitSimulator_C.cbp` in **Code::Blocks**.
2. Click **Build and Run** (`F9`).

### Option 2: Command Line (MinGW GCC)
```bash
gcc -Wall -Wextra -std=c99 -Iinclude src/main.c src/stack_expr.c src/circuit_graph.c -o simulator.exe
./simulator.exe
```

### Run Automated Tests
```bash
./simulator.exe --test
```
