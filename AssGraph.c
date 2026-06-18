// Implementation of the Graph ADT
// Undirected, unweighted
// Vertices are given by integers between 0 and V - 1
// Has additional functions to support poodle.c, including
// custom dijkstra, dfs traversal with access permission checks, 
// neighbour tracking through predecessor lists, edge time tracking,
// priority queue usage for advanced traversal

//Reference: cs2521/25T1/lectures/code/wk4-graphs-intro/solution
// GraphAdjList.c
// Completed and adapted to suit poodle.c needs, extra functions added.

//Author: Mietta Paipetis, z5590441
//Last Updated 08/08/2025

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#include "AssGraph.h"
#include "AssStack.h"
#include "poodle.h"
#include "AssPq.h"

struct graph {
    int nV;
    int nE;
    struct adjNode **edges;
};

struct adjNode {
    Vertex v;
    transmissionTime time;
    struct adjNode *next;
};


static void ReverseStackPush(Stack *s, int *storeNeighbours, int storeArrCount);
static void minTime(Graph g, Vertex v, Vertex w, int *distance, 
            int *predecessor, struct computer computers[], 
            struct computerList **neighbours);
static void removeNeighbour(Vertex oldPred, Vertex w, struct computerList 
            **neighbours);
static void updateNeighbours(Vertex v, Vertex w, 
            struct computerList **neighbours);
static void findMinDist(int source, int minDist, Graph g, int *distance, 
            int *vSet, int *arrStore);
static void advancedDijkstraUpdate(Graph g, Vertex w, Vertex v, int *distance, 
            int *predecessor, struct computer computers[], 
            int *vSet, int *ogSecLevel, Pq pq, int *distanceSec,
            bool *secUpdate);
static bool checkDfsLegal(Graph g, Vertex v, Vertex neighbour, 
            struct computer computers[]);
static bool validVertex(Graph g, Vertex v);

/**
 * Returns a new graph with nV vertices
 */
Graph GraphNew(int nV) {
    Graph g = malloc(sizeof(struct graph));
    g->edges = calloc(nV, sizeof(struct adjNode *));
    g->nV = nV;
    g->nE = 0;
    return g;
}

/**
 * Frees all memory allocated to a graph
 */
void GraphFree(Graph g) {
    for (int i = 0; i < g->nV; i++) {
        struct adjNode *curr = g->edges[i];
        while (curr != NULL) {
            struct adjNode *temp = curr;
            curr = curr->next;
            free(temp);
        }
    }
    free(g->edges);
    free(g);
}

/**
 * Allocates and returns a 1D array of booleans with given
 * number of elements. All entries are initialised to false
 */
bool *createVisitedArray(int nElements) {
    bool *v = calloc(nElements, sizeof(bool));
    if (v == NULL) {
        fprintf(stderr, "error: out of memory");
        exit(EXIT_FAILURE);
    }
    return v;
}

 /**
 * Frees given boolean 1D array
 */
void freeVisitedArray(bool *v) {
    free(v);
}

/**
 * Allocates and returns a 1D array of ints with given
 * number of elements. All entries are initialised to -1
 */
int *predecessorArray(int nElements) {
    int *p = malloc(nElements * sizeof(int));
    if (p == NULL) {
        fprintf(stderr, "error: out of memory");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < nElements; i++) {
        p[i] = -1;
    }
    return p;
}

 /**
 * Frees given 1D array of ints
 */
void freePredecessorArray(int *p) {
    free(p);
}

/**
 * Allocates and returns a 1D array of ints with given
 * number of elements. All entries are initialised to infinity or INT_MAX
 */
 int *distanceArray(int nElements) {
    int *d = malloc(nElements * sizeof(int));
    for (int i = 0; i < nElements; i++) {
        d[i] = INT_MAX;
    }
    return d;
 }

 /**
 * Frees given 1D array of ints
 */
void freeDistanceArray(int *d) {
    free(d);
}

/**
 * Returns the number of vertices in a graph
 */
int GraphNumVertices(Graph g) {
    return g->nV;
}

/**
 * Returns the number of edges in a graph
 */
int GraphNumEdges(Graph g) {
    return g->nE;
}

/**
 * Returns true if there is an edge between v and w,
 * and false otherwise
 */
bool GraphIsAdjacent(Graph g, Vertex v, Vertex w) {
    assert(validVertex(g, v));
    assert(validVertex(g, w));

    struct adjNode *curr = g->edges[v];
    for (; curr != NULL && w >= curr->v; curr = curr->next) {
        if (curr->v == w) {
            return true;
        }
    }

    return false;
}

/**
 * Inserts an undirected edge between vertex v and vertex w with the
 * given transmission time.
 * Does nothing if the edge already exists.
 * Keeps sorted adjacency lists in ascending vertex order
 */
void GraphInsertEdge(Graph g, Vertex v, Vertex w, transmissionTime time) {
    assert(validVertex(g, v));
    assert(validVertex(g, w));
    
    //no insert if not adjacent
    if (GraphIsAdjacent(g, v, w) == true) {
        return;
    }

    struct adjNode *new1 = malloc(sizeof(struct adjNode));
    new1->v = w;
    new1->time = time;
    new1->next = NULL;

    struct adjNode *headV = g->edges[v];
    // to insert w into v adjacency list
    // inserts in sorted order or at head
    if (headV == NULL || headV->v > w) {
        new1->next = headV;
        g->edges[v] = new1;
    } else {
        while (headV->next != NULL && headV->next->v < w) {
            headV = headV->next;
        }
        new1->next = headV->next;
        headV->next = new1;
    }

    //repeats to insert v into w adjacency list
    struct adjNode *new2 = malloc(sizeof(struct adjNode));
    new2->v = v;
    new2->time = time;
    new2->next = NULL;
    struct adjNode *headW = g->edges[w];
    if (headW == NULL || headW->v > v) {
        new2->next = headW;
        g->edges[w] = new2;
    } else {
        while (headW->next != NULL && headW->next->v < v) {
            headW = headW->next;
        }
        new2->next = headW->next;
        headW->next = new2;
    }

    g->nE++;
}

//prints all neighbours of a node
//hard coded for error checking
void GraphCycle(Graph g) {
    for (int i = 0; i < 9; i++) {
        struct adjNode *curr = g->edges[i];
        while (curr != NULL) {
            curr = curr->next;
        }
    }
}

/**
 * Removes undirected edge between v and  w in the graph.
 * If this edge doesn't exist, function does nothing.
 */
void GraphRemoveEdge(Graph g, Vertex v, Vertex w) {
    assert(validVertex(g, v));
    assert(validVertex(g, w));

    if (GraphIsAdjacent(g, v, w) == false) {
        return;
    }
    //remove edge v to w
    struct adjNode *headV = g->edges[v];
    if (headV == NULL) {
        return;
    } else if (headV->v == w) {
        g->edges[v] = headV->next;
        free(headV);
    } else {
        struct adjNode *prevV = NULL;
        while (headV != NULL && headV->v != w) {
            prevV = headV;
            headV = headV->next;
        }
        if (headV == NULL) {
            return;
        }
        prevV->next = headV->next;
        free(headV);
    }

    //repeat for edge w to v
    struct adjNode *headW = g->edges[w];
    if (headW == NULL) {
        return;
    } else if (headW->v == v) {
        g->edges[w] = headW->next;
        free(headW);
    } else {
        struct adjNode *prevW = NULL;
        while (headW != NULL && headW->v != v) {
            prevW = headW;
            headW = headW->next;
        }
        if (headW == NULL) {
            return;
        }
        prevW->next = headW->next;
        free(headW);
    }
    g->nE--;
}

/**
 * Returns the degree of a vertex
 */
int GraphDegree(Graph g, Vertex v) {
    assert(validVertex(g, v));
    struct adjNode *curr = g->edges[v];
    int count = 0;

    if (curr == NULL) {
        return count;
    }
    else {
        while (curr != NULL) {
            count++;
            curr = curr->next;
        }
    }
    return count;
}

/**
 * returns -1 if edge doesn't exist // vertices don't exist
 * Otherwise retrieves edge time between given vertices v and w in graph g
 */
int GraphEdgeTime(Graph g, Vertex v, Vertex w) {
    assert(validVertex(g, v));
    assert(validVertex(g, w));

    if (GraphIsAdjacent(g, v, w) == false) {
        return -1;
    }

    struct adjNode *headV = g->edges[v];
    if (headV == NULL) {
        return -1;
    } else {
        while (headV != NULL && headV->v != w) {
            headV = headV->next;
        }
        if (headV == NULL) {
            return -1;
        } else {
            return headV->time;
        }
    }
}

/**
 * Completes an interative depth first search of the given graph from source
 * vertex v given. Records the dfs path in the array dfsStats, recording
 * the vertex length of the path in index 0 of the array.
 * Only traverses to neighbours of v if checkDfsLegal returns true.
 */
void GraphDfs(Graph g, Vertex v, int *dfsStatsTemp, 
            struct computer computers[]) {
    bool *visited = createVisitedArray(g->nV);
    int *predecessor = predecessorArray(g->nV);
    Stack *s = StackNew(g->nV);

    StackPush(s, v);
    int count = 1;
    while (StackIsEmpty(s) == false) {
        v = StackPop(s);
        if (visited[v] == true) {
            continue;
        }
        visited[v] = true;
        dfsStatsTemp[count] = v;
        count++;
        
        struct adjNode *curr = g->edges[v];
        int *storeNeighbours = calloc(g->nV, sizeof(Vertex));
        int storeArrCount = 0;
        storeNeighbours[0] = -1; //mark as empty by default

        //collect legal and unvisited neighbours
        while (curr != NULL) {
            Vertex neighbour = curr->v;
            if (visited[neighbour] == false && checkDfsLegal(g, v, 
                        neighbour, computers) == true) {
                predecessor[neighbour] = v;
                storeNeighbours[storeArrCount] = neighbour;
                storeArrCount++;
            }
            curr = curr->next;
        }

        if (storeNeighbours[0] != -1) {
            ReverseStackPush(s, storeNeighbours, storeArrCount);
        }
        free(storeNeighbours);
    }
    StackFree(s);

    count--;
    dfsStatsTemp[0] = count;
    freeVisitedArray(visited);
    freePredecessorArray(predecessor);
 }

 /**
  * Pushes neighbours in reverse order onto the stack so that
  * when popped, the original order is preserved in DFS.
  */
static void ReverseStackPush(Stack *s, int *storeNeighbours, 
            int storeArrCount) {
    storeArrCount--;
    while (storeArrCount != -1) {
        StackPush(s, storeNeighbours[storeArrCount]);
        storeArrCount--;
    }
}

/**
 * Runs modified version of Dijkstra's algorithm from vertex v,
 * restricted to only visit vertices in vSet. The algorithm uses each
 * computer's poodleTime and edge transmission time to compute the
 * fastest time to poodle each reachable computer.
 */
void GraphDijkstra(Graph g, Vertex v, int *vSet, 
            struct connection connections[], int numDfsComps, 
            struct computerList **neighbours, struct computer computers[],
            int *distance) {
    int *predecessor = predecessorArray(g->nV);
    //int *distance = distanceArray(g->nV);
    int verticesLeft = numDfsComps;
    distance[v] = 0;
    bool firstPass = true;
    while (verticesLeft != 0) {
        int minDist = INT_MAX;
        int source = 0;
        int arrStore[2] = {source, minDist};

        //if first pass through loop, use source vertex directly
        if (firstPass == true) {
            source = v;
            distance[source] = computers[v].poodleTime;
            firstPass = false;
        } else {
            //find vertex in vSet with minimum distance
            findMinDist(source, minDist, g, distance, vSet, arrStore);
            source = arrStore[0];
            minDist = arrStore[1];
        }
        vSet[source] = -1;
        verticesLeft--;

        //Go through all neighbours w of v and attempt to relax edges.
        struct adjNode *curr = g->edges[source];
        while (curr != NULL) {
            Vertex w = curr->v;
            minTime(g, source, w, distance, predecessor, computers, neighbours);
            curr = curr->next;
        }
    }
    freePredecessorArray(predecessor);
}

//Finds minimum distance in distance array, and stores which computer
//has this distance and value of the distance in array arrStore, which it 
//returns.
static void findMinDist(int source, int minDist, Graph g, int *distance, 
            int *vSet, int *arrStore) {
    for (int i = 0; i < g->nV; i++) {
        if (vSet[i] != -1 && distance[i] < minDist) {
            source = i;
            minDist = distance[i];
        }
    }
    arrStore[0] = source;
    arrStore[1] = minDist;
}

/**
 * Attempts to relax the edge from vertex v to vertex w in a modified 
 * Dijkstra's algorithm. Only updates distance and predecessor if 
 * w is legally reachable from v (security level and connection check) 
 * and if  new path is faster.
 */
static void minTime(Graph g, Vertex v, Vertex w, int *distance, 
            int *predecessor, struct computer computers[], 
            struct computerList **neighbours) {
    //Find minimum time and if legal to access w from v
    transmissionTime wCompTime = computers[w].poodleTime;
    if (checkDfsLegal(g, v, w, computers) == false) {
        return;
    } 
    transmissionTime wEdgeTime = GraphEdgeTime(g, v, w);
    
    //only update if new distance is shorter
    //updates neighbour with new predecessor and removes old one from list
    if (distance[w] <= distance[v] + wEdgeTime + wCompTime) {
        return;
    } else {
        if (predecessor[w] != -1) {
            removeNeighbour(predecessor[w], w, neighbours);
        }
        distance[w] = distance[v] + wEdgeTime + wCompTime;
        predecessor[w] = v;
        //need to update neighbours:
        updateNeighbours(v, w, neighbours);
    }
}

//Removes struct computerList node containing 
//computer number of w in list from head neighbours[v]
static void removeNeighbour(Vertex oldPred, Vertex w, 
            struct computerList **neighbours) {
    struct computerList *curr = neighbours[oldPred];
    struct computerList *prev = NULL;
    
    if (curr == NULL) {
        return;
    } 
    while (curr != NULL) {
        if (curr->computer == w) {
            if (prev == NULL) {
                neighbours[oldPred] = curr->next;
                free(curr);
                return;
            }
            else {
                prev->next = curr->next;
                free(curr);
                return;
            }
        }
        prev = curr;
        curr = curr->next;
    }
}

//Updates neighbours[v] with new struct computerList node containing 
//computer number of w. Inserts into the list in ascending order of computer
//number
static void updateNeighbours(Vertex v, Vertex w, 
            struct computerList **neighbours) {
    struct computerList *curr = neighbours[v];
    struct computerList *new = malloc(sizeof(struct computerList));
    new->computer = w;
    new->next = NULL;

    if (curr == NULL || curr->computer > w) {
        new->next = curr;
        neighbours[v] = new;
    } else {
        while (curr->next != NULL && curr->next->computer < w) {
            curr = curr->next;
        }
        new->next = curr->next;
        curr->next = new;
    }
}

// Allocates and initializes an array of computerList pointers,
// representing the adjacency list (neighbour list) for each vertex
// in the graph. Each entry set to null.
struct computerList **neighboursArray(Graph g) {
    struct computerList **n = malloc(g->nV * sizeof(struct computerList));
    for (int i = 0; i < g->nV; i++) {
        n[i] = NULL;
    }
    return n;
}

//Frees neighbour array
void freeNeighboursArray(struct computerList **n, Graph g) {
    for (int i = 0; i < g->nV; i++) {
        struct computerList *curr = n[i];
        while (curr != NULL) {
            struct computerList *temp = curr;
            curr = curr->next;
            free(temp);
        }
    }
    free(n);
}

/**
 * Creates predecessor array and secUpdate which records if a nodes security
 * level has been updated.
 * Pushes source computer minimum distance (time to poodle
 * source computer) onto priority queue.
 * In loop, retrieves vertex with lowest time to get to it + poodle.
 * Changes vSet index source computer value to -1 to record as visited.
 * For all adjacent nodes to computer, calls advancedDijkstraUpdate
 * Repeats until pq empty.
 */
void advancedDijkstra(Graph g, int *distance, struct computer computers[], 
            int numComputers, Vertex sourceComputer, int *vSet, int *ogSecLevel, 
            int *distanceSec) {
    int *predecessor = predecessorArray(numComputers);
    bool *secUpdate = createVisitedArray(numComputers);

    distance[sourceComputer] = computers[sourceComputer].poodleTime;
    Pq pq = PqNew();
    PqInsert(pq, sourceComputer, distance[sourceComputer]);

    while (PqEmptyCheck(pq) == false) {
        Vertex source = PqDelete(pq);
        vSet[source] = -1;
        struct adjNode *curr = g->edges[source];
        while (curr != NULL) {
            Vertex w = curr->v;
            advancedDijkstraUpdate(g, w, source, distance, predecessor, 
                        computers, vSet, ogSecLevel, pq, distanceSec, 
                        secUpdate);
            curr = curr->next;
        }
    }

    free(predecessor);
    freeVisitedArray(secUpdate);
    PqFree(pq);
}

/**
 * Works out how to update distance with initial minimum time
 * and distanceSec array with minimum time which includes any time taken 
 * to update security level of a node in order to access w from v
 */
static void advancedDijkstraUpdate(Graph g, Vertex w, Vertex v, int *distance, 
            int *predecessor, struct computer computers[], 
            int *vSet, int *ogSecLevel, Pq pq, int *distanceSec,
            bool *secUpdate) {
    transmissionTime wCompTime = computers[w].poodleTime;
    if (checkDfsLegal(g, v, w, computers) == false) {
        return;
    } 
    transmissionTime wEdgeTime = GraphEdgeTime(g, v, w);

    //can access w from v with original security levels
    if (distance[w] > distance[v] + wCompTime + wEdgeTime 
                && (ogSecLevel[v] >= ogSecLevel[w] - 1)) {
        distance[w] = distance[v] + wCompTime + wEdgeTime;
        if (distanceSec[w] == INT_MAX) {
            distanceSec[w] = distance[w];
        } else if (distanceSec[w] > distance[w]) {
            distanceSec[w] = distance[w];
        }
        predecessor[w] = v;
        PqInsert(pq, w, distance[w]);
    }

    bool max = false;
    if (distanceSec[v] == INT_MAX) {
        max = true;
    }
    //cannot access from original security level
    if (max == false && distance[w] > distanceSec[v] + wCompTime + wEdgeTime 
                && (ogSecLevel[v] < ogSecLevel[w] - 1)) {
        distance[w] = distanceSec[v] + wCompTime + wEdgeTime;
        PqInsert(pq, w, distance[w]);
    } else if (max == true && distance[w] > distanceSec[v] 
                && (ogSecLevel[v] < ogSecLevel[w] - 1)) {
        distance[w] = distanceSec[v];
        PqInsert(pq, w, distance[w]);
    }
    //update security level and thus distanceSec
    if (computers[v].securityLevel > computers[w].securityLevel) {
        computers[w].securityLevel = computers[v].securityLevel;
        secUpdate[w] = true;
        max = false;
        if (distanceSec[v] == INT_MAX) {
            max = true;
        }
        if (secUpdate[v] == false) {
            distanceSec[w] = distance[v] + wCompTime + wEdgeTime;
        } else if (max == true) {
            distanceSec[w] = distanceSec[v];
        } else if (max == false) {
            distanceSec[w] = distanceSec[v] + wCompTime + wEdgeTime;
        }
        PqInsert(pq, w, distance[w]);
    }
}

// Checks that v and neighbour are adjacent nodes, and that
// secuity level of v is valid to access neighbour.
// If yes returns true, else false.
bool checkDfsLegal(Graph g, Vertex v, Vertex neighbour, 
            struct computer computers[]) {
    if (GraphIsAdjacent(g, v, neighbour) == false) {
        return false;
    }
    if (!(computers[v].securityLevel >= 
                computers[neighbour].securityLevel - 1)) {
        return false;
    }
    return true;
}

/**
 * Displays a graph
 */
void GraphShow(Graph g) {
    printf("Number of vertices: %d\n", g->nV);
    printf("Number of edges: %d\n", g->nE);
    printf("Edges:\n");
    for (int i = 0; i < g->nV; i++) {
        printf("%2d:", i);
        for (struct adjNode *curr = g->edges[i]; curr != NULL; 
                    curr = curr->next) {
            printf(" %d", curr->v);
        }
        printf("\n");
    }
    printf("\n");
}

//Checks if given Vertex is a valid vertex in the graph
static bool validVertex(Graph g, Vertex v) {
    return (v >= 0 && v < g->nV);
}