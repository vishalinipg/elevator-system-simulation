/*
 Elevator simulation in C
 - Queue: stores incoming floor requests (FIFO)
 - Array: represents valid floors (0..MAX_FLOOR)
 - Stack: temporarily holds requests that must be handled after direction change (LIFO)

 Behavior:
 - Dequeue requests and serve those that are in the current direction.
 - If a request requires reversing direction before serving, move it to the stack.
 - When queue empties, pop stack and serve requests (simulating reverse traversal).
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#define MAX_QUEUE 100
#define MAX_STACK 100
#define MAX_FLOOR 10     // Change as per building floors (0..MAX_FLOOR)

typedef struct {
    int data[MAX_QUEUE];
    int front, rear, size;
} Queue;

typedef struct {
    int data[MAX_STACK];
    int top;
} Stack;

/* Queue functions */
void initQueue(Queue *q) { q->front = 0; q->rear = -1; q->size = 0; }
bool isQueueEmpty(Queue *q) { return q->size == 0; }
bool isQueueFull(Queue *q) { return q->size == MAX_QUEUE; }
bool enqueue(Queue *q, int val) {
    if (isQueueFull(q)) return false;
    q->rear = (q->rear + 1) % MAX_QUEUE;
    q->data[q->rear] = val;
    q->size++;
    return true;
}
int dequeue(Queue *q) {
    if (isQueueEmpty(q)) return -1;
    int val = q->data[q->front];
    q->front = (q->front + 1) % MAX_QUEUE;
    q->size--;
    return val;
}
int peekQueue(Queue *q) {
    if (isQueueEmpty(q)) return -1;
    return q->data[q->front];
}

/* Stack functions */
void initStack(Stack *s) { s->top = -1; }
bool isStackEmpty(Stack *s) { return s->top == -1; }
bool isStackFull(Stack *s) { return s->top == MAX_STACK - 1; }
bool push(Stack *s, int val) {
    if (isStackFull(s)) return false;
    s->data[++s->top] = val;
    return true;
}
int pop(Stack *s) {
    if (isStackEmpty(s)) return -1;
    return s->data[s->top--];
}

/* Utility */
bool validFloor(int floor) {
    return (floor >= 0 && floor <= MAX_FLOOR);
}

/* Simulate elevator serving a floor */
void moveElevator(int *current_floor, int target) {
    if (*current_floor == target) {
        printf("Elevator already at floor %d. Doors open & close.\n", target);
        return;
    }
    printf("Moving elevator from floor %d to %d ...\n", *current_floor, target);
    *current_floor = target;
    printf("Arrived at floor %d. Doors open & close.\n", target);
}

/* Main hybrid processing */
void processRequests(Queue *q, Stack *s, int *current_floor) {
    int direction = 0; // 1 = up, -1 = down, 0 = idle

    while (!isQueueEmpty(q) || !isStackEmpty(s)) {
        // If queue has items, try serve those that match current direction
        while (!isQueueEmpty(q)) {
            int next = peekQueue(q);
            // determine direction required to serve next
            int req_dir = (next > *current_floor) ? 1 : (next < *current_floor ? -1 : 0);

            if (direction == 0) direction = (req_dir == 0) ? 0 : req_dir;

            // if next request is in same direction (or same floor), serve it
            if (req_dir == 0 || req_dir == direction) {
                dequeue(q);
                moveElevator(current_floor, next);
            } else {
                // request requires reversing direction; move it to stack for later
                dequeue(q);
                if (push(s, next)) {
                    printf("Moved request for floor %d to STACK (for later when direction changes).\n", next);
                } else {
                    printf("Stack full. Dropped request for floor %d.\n", next);
                }
            }
        }

        // If queue empty but stack not, pop stack and serve (reverse traversal)
        if (isStackEmpty(s)) {
            direction = 0; // idle, waiting for new requests
        } else {
            printf("Queue empty. Now popping from STACK to handle reverse traversal.\n");
            // Pop all stack items and serve them; direction will adjust accordingly
            while (!isStackEmpty(s)) {
                int floor_to_serve = pop(s);
                int req_dir = (floor_to_serve > *current_floor) ? 1 : (floor_to_serve < *current_floor ? -1 : 0);
                direction = (req_dir == 0) ? direction : req_dir;
                moveElevator(current_floor, floor_to_serve);
            }
            direction = 0; // after serving stack, go idle
        }
    }

    printf("All requests completed. Elevator idle at floor %d.\n", *current_floor);
}

/* Demo runner with sample or interactive input */
int main() {
    Queue q;
    Stack s;
    initQueue(&q);
    initStack(&s);

    int current_floor = 0;
    int n;

    printf("Elevator Simulation (floors 0 to %d)\n", MAX_FLOOR);
    printf("Enter number of requests: ");
    if (scanf("%d", &n) != 1 || n <= 0) {
        printf("Invalid number. Exiting.\n");
        return 0;
    }

    printf("Enter %d floor requests (space separated). Invalid floors will be ignored.\n", n);
    for (int i = 0; i < n; i++) {
        int f;
        if (scanf("%d", &f) != 1) { printf("Input error\n"); return 0; }
        if (!validFloor(f)) {
            printf("Ignored invalid floor %d (valid range 0..%d).\n", f, MAX_FLOOR);
        } else {
            if (enqueue(&q, f)) {
                printf("Enqueued request for floor %d.\n", f);
            } else {
                printf("Queue full. Ignored request for floor %d.\n", f);
            }
        }
    }

    printf("\nStarting processing of requests...\n\n");
    processRequests(&q, &s, &current_floor);

    return 0;
}

