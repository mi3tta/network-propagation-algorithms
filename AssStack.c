//reference https://www.digitalocean.com/community/tutorials/stack-in-c

//implements fixed size stack for storing values of 'computer'

//Author: Mietta Paipetis, z5590441
//Last Updated 08/08/2025

#include <stdio.h>
#include <stdlib.h> 
#include <limits.h> 

#include "AssStack.h"

Stack *StackNew(int stackSize) {
    Stack *s = malloc(sizeof(Stack));
    //check
    if (s == NULL) {
        fprintf(stderr, "error: out of memory");
        exit(EXIT_FAILURE);
    }
    s->top = -1;
    s->capacity = stackSize;
    s->stackMemory = malloc(stackSize * sizeof(Computer));
    if (s->stackMemory == NULL) {
        fprintf(stderr, "error: out of memory");
        exit(EXIT_FAILURE);
    }
    return s;
}

void StackFree(Stack *s) {
    free(s->stackMemory);
    free(s);
}

bool StackPush(Stack *s, Computer c) {
    if (s->top == s->capacity - 1) {
        return false;
    }
    s->stackMemory[s->top + 1] = c;
    s->top++;
    return true;
}

Computer StackPop(struct stack *s) {
    if (s->top == -1) {
        return STACK_EMPTY;
    }
    Computer ret = s->stackMemory[s->top];
    s->top--;
    return(ret);
}

bool StackIsEmpty(Stack *s) {
    if (s->top == -1) {
        return true;
    }
    return false;
}