<div align="center">

# Elevator System Simulation

**A hybrid linear data structures approach to elevator request scheduling in C**

![Language](https://img.shields.io/badge/Language-C11-00599C?style=for-the-badge&logo=c&logoColor=white)
![Data Structures](https://img.shields.io/badge/DSA-Queue%20%7C%20Stack%20%7C%20Array-6E40C9?style=for-the-badge)

[Overview](#overview) • [Problem Statement](#problem-statement) • [Data Structures](#data-structures-used) • [Flowchart](#solution-architecture--flowchart) • [Walkthrough](#step-by-step-walkthrough) • [Quick Start](#quick-start)

</div>

---

## Overview

Elevators transport passengers across multi-storey buildings where floor requests can be submitted in arbitrary order. Processing requests strictly as-is can cause excessive back-and-forth movement, while ignoring bounds or buffer limits leads to invalid state.

This project models a simplified, single-car elevator scheduler in [`elevator_simulation.c`](elevator_simulation.c) using three linear data structures:

- **Queue (FIFO)** buffers incoming valid requests in arrival order before directional filtering.
- **Array** provides fixed-size contiguous storage for the Queue and Stack buffers, paired with `validFloor()` bounds checking for `0..MAX_FLOOR`.
- **Stack (LIFO)** temporarily holds requests that require reversing the elevator's current travel direction so they can be served once the queue empties.

> **Scope:** A simplified, single-elevator direction-based scheduling simulation. It is not a complete `SCAN`/`LOOK` algorithm; deferred requests are served using LIFO ordering.

---

## Problem Statement

> *"How can an elevator manage multiple incoming floor requests in an orderly sequence while filtering invalid floors and deferring opposite-direction stops?"*

| Challenge | Naive Behavior | Implementation Strategy |
| :--- | :--- | :--- |
| **Multiple incoming requests** | Unstructured handling loses arrival context | **Queue (FIFO)** preserves arrival order prior to direction checks |
| **Out-of-range floor inputs** | Invalid floors disrupt simulation state | **`validFloor()`** rejects floors outside `0..MAX_FLOOR` |
| **Opposite-direction stops** | Reversing immediately on every out-of-order request | **Stack (LIFO)** defers opposite-direction requests until the queue drains |
| **Fixed buffer limits** | Silent data loss when buffers fill | **`enqueue()` / `push()`** return status flags and report overflow |

---

## Data Structures Used

### 1. Queue — Arrival-Order Request Buffer (`FIFO`)

Incoming valid floor numbers are added at `rear` and inspected/removed from `front` using circular-array indexing (`enqueue`, `dequeue`, `peekQueue`).

- **Role:** Maintains the arrival order of incoming requests before direction-based processing. Requests may later be reordered relative to arrival if deferred to the stack.

### 2. Array — Fixed-Size Storage and Floor Validation

The implementation uses fixed-size arrays for Queue and Stack storage and validates floor numbers using `validFloor()`.

- **Queue and Stack storage:** `int data[MAX_QUEUE]` and `int data[MAX_STACK]`.
- **Floor validation:** Checks whether the requested floor is within `0..MAX_FLOOR`.

### 3. Stack — Opposite-Direction Deferral (`LIFO`)

The stack does **not** store every stop from an upward journey. Instead, it temporarily stores only the requests that require a **direction reversal relative to the elevator's current position and direction** (for example, a request for floor `1` arriving while the elevator is at floor `3` moving upward toward `5`).

- **Role:** Once the queue becomes empty, deferred requests are popped from the stack and served in LIFO order (`5 -> 2 -> 1` in the example below).

---

## Solution Architecture & Flowchart

Execution happens in two distinct phases: `main()` collects and validates all `n` user inputs into the Queue, and then `processRequests()` drives the elevator (`current_floor` initialized to `0`, `direction` initialized to `0` = Idle, `1` = Up, `-1` = Down):

```mermaid
flowchart TD
    subgraph P1["Phase 1: Input Collection and Validation (main)"]
        A["Read n and Next Floor Input"] --> B{"Valid Floor (0 .. MAX_FLOOR)?"}
        B -- "No" --> C["Ignore Invalid Floor"]
        B -- "Yes" --> D{"enqueue() into Queue"}
        D -- "Queue Full" --> D1["Report Queue Full & Ignore"]
        D -- "Success" --> E["Enqueued in FIFO Order"]
        C --> F{"More Inputs Remaining?"}
        D1 --> F
        E --> F
        F -- "Yes" --> A
    end

    F -- "No (Call processRequests)" --> G{"Queue Empty?"}

    subgraph P2["Phase 2: Elevator Request Processing (processRequests)"]
        G -- "No" --> H["peekQueue() & dequeue()"]
        H --> I{"Matches Direction, Idle, or Same Floor?"}
        I -- "Yes" --> J["moveElevator() & Serve Floor"]
        I -- "No (Reverse Needed)" --> K{"push() onto Stack (LIFO)"}
        K -- "Stack Full" --> K1["Report Stack Full & Drop"]
        K -- "Success" --> G
        J --> G
        K1 --> G
        G -- "Yes & Stack Not Empty" --> L["pop() Stack & moveElevator()"]
        L --> M{"Stack Empty?"}
        M -- "No" --> L
        M -- "Yes" --> N["Elevator Idle"]
        G -- "Yes & Stack Empty" --> N
    end
```

---

## Step-by-Step Walkthrough

### Basic Scenario: Requests `3, 1, 5` (Starting at Floor `0`)

| Step | Queue State | Stack State | Floor | Direction | Action |
| :---: | :--- | :--- | :---: | :---: | :--- |
| **Init** | `[3, 1, 5]` | `[]` | `0` | Idle (`0`) | Enqueue all valid requests in arrival order |
| **1** | `[1, 5]` | `[]` | `0 -> 3` | Up (`1`) | Dequeue `3`, set direction Up, serve floor `3` |
| **2** | `[5]` | `[1]` | `3` | Up (`1`) | Dequeue `1` (`1 < 3`, opposite direction) -> push `1` to Stack |
| **3** | `[]` | `[1]` | `3 -> 5` | Up (`1`) | Dequeue `5` (`5 > 3`, same direction) -> serve floor `5` |
| **4** | `[]` | `[]` | `5 -> 1` | Down (`-1`) | Queue empty -> pop `1` from Stack, reverse Down, serve floor `1` |
| **Done** | `[]` | `[]` | `1` | Idle (`0`) | All requests completed |

#### Sample Execution Output (Input: `3 1 5`)

```text
Elevator Simulation (floors 0 to 10)
Enter number of requests: 3
Enter 3 floor requests (space separated). Invalid floors will be ignored.
3 1 5
Enqueued request for floor 3.
Enqueued request for floor 1.
Enqueued request for floor 5.

Starting processing of requests...

Moving elevator from floor 0 to 3 ...
Arrived at floor 3. Doors open & close.
Moved request for floor 1 to STACK (for later when direction changes).
Moving elevator from floor 3 to 5 ...
Arrived at floor 5. Doors open & close.
Queue empty. Now popping from STACK to handle reverse traversal.
Moving elevator from floor 5 to 1 ...
Arrived at floor 1. Doors open & close.
All requests completed. Elevator idle at floor 1.
```

### Invalid Input Scenario: Requests `3, 12, 1, 5, 2`

This scenario demonstrates **out-of-range rejection** (`12 > MAX_FLOOR`), **upward pass** (`0 -> 3 -> 5`), and **LIFO stack descent** (`5 -> 2 -> 1`):

#### Sample Execution Output (Input: `3 12 1 5 2`)

```text
Elevator Simulation (floors 0 to 10)
Enter number of requests: 5
Enter 5 floor requests (space separated). Invalid floors will be ignored.
3 12 1 5 2
Enqueued request for floor 3.
Ignored invalid floor 12 (valid range 0..10).
Enqueued request for floor 1.
Enqueued request for floor 5.
Enqueued request for floor 2.

Starting processing of requests...

Moving elevator from floor 0 to 3 ...
Arrived at floor 3. Doors open & close.
Moved request for floor 1 to STACK (for later when direction changes).
Moving elevator from floor 3 to 5 ...
Arrived at floor 5. Doors open & close.
Moved request for floor 2 to STACK (for later when direction changes).
Queue empty. Now popping from STACK to handle reverse traversal.
Moving elevator from floor 5 to 2 ...
Arrived at floor 2. Doors open & close.
Moving elevator from floor 2 to 1 ...
Arrived at floor 1. Doors open & close.
All requests completed. Elevator idle at floor 1.
```

---

## Code Reference

Key symbols in [`elevator_simulation.c`](elevator_simulation.c):

| Symbol | Purpose |
| :--- | :--- |
| `Queue` | Circular buffer struct (`data[MAX_QUEUE]`, `front`, `rear`, `size`) |
| `Stack` | LIFO stack struct (`data[MAX_STACK]`, `top`) |
| `enqueue`, `dequeue`, `peekQueue` | Circular queue operations (`enqueue` returns `false` on overflow) |
| `push`, `pop` | Stack operations (`push` returns `false` on overflow) |
| `validFloor(int floor)` | Bounds check returning `true` for `0 <= floor <= MAX_FLOOR` |
| `moveElevator(int *current_floor, int target)` | Updates `current_floor` and prints movement/door logs |
| `processRequests(Queue *q, Stack *s, int *current_floor)` | Main directional sweep and stack reverse-traversal loop |

**Configuration macros:** `MAX_QUEUE` (`100`), `MAX_STACK` (`100`), and `MAX_FLOOR` (`10`, valid floors `0..10`).

---

## Complexity Analysis

For $N$ valid floor requests, assuming $N \le \text{MAX\_QUEUE}$ and deferred reversals fit within $\text{MAX\_STACK}$:

| Operation / Phase | Time Complexity | Space Complexity | Notes |
| :--- | :---: | :---: | :--- |
| Floor validation (`validFloor`) | $O(1)$ | $O(1)$ | Constant-time range check |
| Queue operations (`enqueue`, `dequeue`, `peekQueue`) | $O(1)$ | $O(\text{MAX\_QUEUE})$ | Fixed-size circular buffer |
| Stack operations (`push`, `pop`) | $O(1)$ | $O(\text{MAX\_STACK})$ | Fixed-size top-indexed array |
| Full request processing (`processRequests`) | $O(N)$ | $O(N)$ | Auxiliary storage is bounded by `MAX_QUEUE + MAX_STACK` ($O(N)$ worst-case in number of accepted requests); each request is dequeued once and at most stacked once |

> **Capacity limitation:** Because buffers are statically sized (`MAX_QUEUE` and `MAX_STACK`), requests exceeding capacity are rejected with an overflow message rather than dynamically resized.

---

## Quick Start

### Prerequisites

- Any C11-compatible compiler (`gcc`, `clang`, or MSVC `cl`).

### Compile & Run

**GCC / Clang (Windows MinGW, Linux, macOS):**

```bash
gcc -Wall -Wextra -std=c11 elevator_simulation.c -o elevator_simulation
./elevator_simulation        # Linux / macOS
.\elevator_simulation.exe    # Windows
```

**MSVC (`cl` via Developer Command Prompt on Windows):**

```cmd
cl /std:c11 /W4 elevator_simulation.c /Fe:elevator_simulation.exe
elevator_simulation.exe
```

---

## Repository Structure

```text
elevator-system-simulation/
├── .gitignore              # Excludes compiled binaries (*.exe, *.o) and editor/OS files
├── elevator_simulation.c   # C11 simulation using Queue, Stack, and bounds validation
└── README.md               # Documentation, diagrams, walkthroughs, and usage
```

---

## Future Improvements

- **Sorted stop ordering (SCAN / LOOK):** Order deferred and active stops by floor direction instead of pure LIFO unwinding on reversal.
- **Dynamic capacity:** Replace fixed `MAX_QUEUE` and `MAX_STACK` arrays with dynamically resized buffers or linked lists to remove the fixed-capacity ceiling.
- **Multi-elevator dispatch:** Route incoming requests across multiple elevator cars based on proximity and current travel direction.
