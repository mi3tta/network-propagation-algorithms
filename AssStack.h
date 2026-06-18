   // Interface to the Stack ADT
    //Reference: Used 
    // https://www.digitalocean.com/community/tutorials/stack-in-c
    // to help me write this stack.c and stack.h

//Author: Mietta Paipetis, z5590441
//Last Updated 08/08/2025

#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include <stdio.h>

#define STACK_FULL -1
#define STACK_EMPTY -2

typedef int Computer;

typedef struct stack {
    int top;
    unsigned capacity;
    Computer *stackMemory;
} Stack;

/**
 * Creates a new empty stack
 * Time complexity: O(1)
 */
Stack *StackNew(int stackSize);

/**
 * Frees all memory allocated to the given stack
 * Time complexity: O(n)
 */
void StackFree(Stack *s);

/**
 * Adds an item to the top of the stack
 * If the stack is full, returns false
 * Otherwise returns true if successfully pushed onto stack
 * Time complexity: O(1)
 */
bool StackPush(Stack *s, Computer c);

/**
 * Removes an item from the top of the stack and returns it
 * If the stack is empty returns -1 (as computers are always positive
 * integers).
 * Time complexity: O(1)
 */
Computer StackPop(Stack *s);

/**
 * Returns true if the stack is empty, and false otherwise
 * Time complexity: O(1)
 */
bool StackIsEmpty(Stack *s);


#endif