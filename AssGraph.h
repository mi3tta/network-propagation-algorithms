// Interface to the Graph ADT
// Undirected, unweighted
// Vertices are given by integers between 0 and V - 1

//Reference: cs2521/25T1/lectures/code/wk4-graphs-intro/solution
// Graph.h
// Completed and adapted to suit poodle.c needs, extra functions added.

//Author: Mietta Paipetis, z5590441
//Last Updated 08/08/2025


#ifndef ASSGRAPH_H
#define ASSGRAPH_H

#include <stdbool.h>

#include "poodle.h"
#include "AssPq.h"

typedef struct graph *Graph;
typedef int Vertex;
typedef int transmissionTime;

/**
 * Returns a new graph with nV vertices
 */
Graph GraphNew(int nV);

/**
 * Frees all memory allocated to a graph
 */
void GraphFree(Graph g);

/**
 * Allocates and returns a 1D array of booleans with given
 * number of elements. All entries are initialised to false
 */
bool *createVisitedArray(int nElements);


 /**
 * Frees given boolean 1D array
 */
void freeVisitedArray(bool *v);

/**
 * Allocates and returns a 1D array of ints with given
 * number of elements. All entries are initialised to -1
 */
int *predecessorArray(int nElements);

 /**
 * Frees given 1D array of ints
 */
void freePredecessorArray(int *p);

/**
 * Allocates and returns a 1D array of ints with given
 * number of elements. All entries are initialised to infinity or INT_MAX
 */
 int *distanceArray(int nElements);

 /**
 * Frees given 1D array of ints
 */
void freeDistanceArray(int *d);

/**
 * Returns the number of vertices in a graph
 */
int GraphNumVertices(Graph g);

/**
 * Returns the number of edges in a graph
 */
int GraphNumEdges(Graph g);

/**
 * Returns true if there is an edge between v and w,
 * and false otherwise
 */
bool GraphIsAdjacent(Graph g, Vertex v, Vertex w);

/**
 * Adds an edge between v and w
 */
void GraphInsertEdge(Graph g, Vertex v, Vertex w, transmissionTime time);

//prints all neighbours of a node
//hard coded for error checking
void GraphCycle(Graph g);

/**
 * Removes an edge between v and w
 */
void GraphRemoveEdge(Graph g, Vertex v, Vertex w);

/**
 * Returns the degree of a vertex
 */
int GraphDegree(Graph g, Vertex v);

/**
 * Returns the transmission time of an edge between v and w
 */
int GraphEdgeTime(Graph g, Vertex v, Vertex w);

/**
 * Completes an iterative depth first search of the given graph
 * and record the dfs path in the array dfsStats, recording
 * the vertex length of the path in index 0 of the array. 
 */
void GraphDfs(Graph g, Vertex v, int *dfsStatsTemp, struct computer 
            computers[]);

/**
 * Completes Dijkstra's algorithm on supplied graph finding the shortest
 * path in the weighted graph with edge times, starting from source vertex
 * passed as v. Records a distance array
 * of shortest time to each vertex, a predecessor array of vertex on shortest
 * path, and an array of linked lists which record the neighbour vertices of
 * the vertice number corresponding to index of the array in the shortest
 * path constructed using the algorithm. Neighbour vertices stored in ascending
 * order in linked lists.
 */
 void GraphDijkstra(Graph g, Vertex v, int *vSet, 
            struct connection connections[], int numDfsComps, 
            struct computerList **neighbours, struct computer computers[], 
            int *distance);

/**
 * Creates a pointer to an array of pointers to struct neighbour nodes. 
 */
struct computerList **neighboursArray(Graph g);

/**
 * Frees the array of linked lists of struct neighbour nodes.
 */
void freeNeighboursArray(struct computerList **n, Graph g);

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
            int *distanceSec);

/**
 * Displays a graph
 */
void GraphShow(Graph g);

#endif