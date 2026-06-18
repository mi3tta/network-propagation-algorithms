// Interface to the priority queue ADT

//Author: Mietta Paipetis, z5590441
//Last Updated 08/08/2025

#ifndef PQ_H
#define PQ_H

struct pqItem {
    int item;
    int priority;
};

typedef struct pqItem pqItem;
typedef struct pq *Pq;

/**
 * Creates a new empty priority queue
 */
Pq PqNew(void);

/**
 * Frees all memory allocated to the priority queue
 */
void PqFree(Pq pq);

/**
 * Inserts an item with the given priority into the priority queue
 */
void PqInsert(Pq pq, int item, int priority);

/**
 * Deletes the item with the lowest priority from the priority queue
 * and returns it
 */
int PqDelete(Pq pq);

/**
 * Returns the item with the lowest priority from the priority queue
 */
int PqPeek(Pq pq);

/**
 * Returns true if the priority queue is empty, false if not
 */
 bool PqEmptyCheck(Pq pq);

#endif