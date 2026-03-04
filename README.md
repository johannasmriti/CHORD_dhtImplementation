# CSE 250A: Chord DHT Implementation

This project implements the Chord Distributed Hash Table (DHT) protocol in C++. It features an interactive shell for manual network control and an automated test suite to verify protocol correctness.

## Features

- **Node Management:** Dynamically add and remove nodes.
- **Finger Tables:** Automatic generation and updates of routing tables.
- **Key-Based Routing:** $O(\log N)$ lookup performance.
- **Key Migration:** Automatic migration of keys during node join and leave operations.
- **Interactive Shell:** Real-time control and visualization of the DHT state.

## Prerequisites

- **Compiler:** A C++17 compatible compiler (e.g., `g++` 7+ or `clang++` 5+).
- **System:** Linux, macOS, or Windows (via WSL/MinGW).

## Building and Running the Project

You can compile and run the interactive shell in a single step using the following command:

```bash
g++ -std=c++17 -o chord main.cpp node.cpp && ./chord
```

Alternatively, you can compile and run separately:

```bash
g++ -std=c++17 -o chord main.cpp node.cpp
./chord
```

---

## Reproducing Results

To automatically reproduce the project results and verify all tasks (Join, Finger Tables, Key Insertion, Migration, Lookup, and Leave), run the following command inside the shell:

```text
> run_test_cases
```

This will execute the following scenario:

1.  **Node Setup:** Creates and joins nodes `n0` (0), `n1` (30), `n2` (65), `n3` (110), `n4` (160), and `n5` (230).
2.  **Visualization:** Prints the identifier circle and all finger tables.
3.  **Key Operations:** Inserts 12 unique keys across the network.
4.  **Key Migration:** Adds node `n6` (100) and displays the resulting key migrations.
5.  **Batch Lookup:** Performs lookups for all keys from nodes `n0`, `n2`, and `n6`.
6.  **Node Leave:** Makes node `n2` leave and displays the repaired ring state.

---

## Interactive Command Reference

| Command                   | Description                   | Example            |
| :------------------------ | :---------------------------- | :----------------- |
| `add <name> <id>`         | Create a node object          | `add n0 0`         |
| `join <name> [<boot>]`    | Join the node to the ring     | `join n1 n0`       |
| `leave <name>`            | Remove a node from the ring   | `leave n2`         |
| `insert <name> <k> [<v>]` | Insert key/value via node     | `insert n0 3 3`    |
| `find <name> [<k>]`       | Lookup key OR print node keys | `find n0 3`        |
| `lookup_all <n1> <n2>..`  | Batch lookup all keys         | `lookup_all n0 n2` |
| `circle`                  | Show the identifier ring      | `circle`           |
| `print_all`               | Show all finger tables        | `print_all`        |
| `help`                    | Show command menu             | `help`             |
| `exit`                    | Quit the program              | `exit`             |
