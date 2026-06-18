//Series of functions and algorithms to traverse and analyse a computer network 
//and "poodle" computers
// Main features of this file are as follows:
// -- calculates probe traversal time for a total given path
// -- finds best source computer to reach most other computers using depth
// first search
// -- Uses custom Dijkstra algorithm to find shortest poodle time
// -- Uses custom Dijkstra algorithm to find shortest pooodle time now
// considering security constraints and updates.

//Author: Mietta Paipetis, z5590441
//Last Updated 08/08/2025

//References: 
//Merge sort function taken from Week 2 topDownMergeSort.c
//References for helper files are at the top of those files.

#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "poodle.h"
#include "AssGraph.h"
#include "AssStack.h"

//Task 1
static struct probePathResult pathCalculate(Graph g, transmissionTime total, 
            Vertex v, 
            int vNum, struct probePathResult res, int record, 
            bool *visited, int pathLength, struct computer computers[], 
            int path[]);

//Task 3
static struct poodleResult storePoodle(struct poodleResult res, int *distance, 
            struct computerList **neighbours, int numDfsComps, 
            int numComputers, int *vSetResCopy);
static void onlyDfsPath(int *resultComputers, int *dfsStats);
static void callMerge(int *resultComputers, int arrayLength);
static void mergeSort(int *resultComputers, int lo, int hi);
static void mergeSorted(int *resultComputers, int lo, int mid, int hi);
static struct poodleResult copyNeighbours(struct poodleResult res, 
            struct computerList *curr, int j);

//Task 4
static struct poodleResult advUpdateRes(struct poodleResult res, int path, 
            int numComputers, int *distance, int *vSet, int *vSetCopy);
static void *checkedMalloc(size_t size);

////////////////////////////////////////////////////////////////////////
// Task 1

/**
 * Creates graph of given number of computers and inputs given
 * connections. Initialises values needed to record the total time
 * taken to traverse the probe path given, initialises struct probePathResult
 * result, visited array and extracts source node from path. Passes these 
 * items into pathCalculate to calculate total time of probe path.
 * Returns struct probePathResult result returned from helper, also frees
 * visited array and graph.
  */
struct probePathResult probePath(
    struct computer computers[], int numComputers,
    struct connection connections[], int numConnections,
    int path[], int pathLength
) {
    Graph g = GraphNew(numComputers);
    for (int i = 0; i < numConnections; i++) {
        Vertex v = connections[i].computerA;
        Vertex w = connections[i].computerB;
        transmissionTime time = connections[i].transmissionTime;
        GraphInsertEdge(g, v, w, time);
    }

    transmissionTime total = 0;
    Vertex v = path[0];
    int vNum = 0;
    struct probePathResult res = {SUCCESS, total};
    int record = 0;
    bool *visited = createVisitedArray(numComputers);

    res = pathCalculate(g, total, v, vNum, res, record, visited, 
                pathLength, computers, path);

    freeVisitedArray(visited);
    GraphFree(g);
    return res;
}

/**
 * Helper function calculates total time for probe path. If given path
 * is invalid because there is no connection from one computer to the next
 * in given path, returns NO_CONNECTION + time elapsed to that point.
 * If given path is invalid because the security level from one computer not
 * high enough to access next in given path, returns NO_PERMISSION and 
 * total time elapsed to that point. Ignores if computer appears multiple 
 * times in a row in a path. If same computer appears in path not subsequently
 * does not add time taken to repoodle computer, but adds time taken to travel
 * along edge to that computer. Stores time and result status in 
 * struct probePathResult res, and returns this at end.
 */
static struct probePathResult pathCalculate(Graph g, transmissionTime total, 
            Vertex v, 
            int vNum, struct probePathResult res, int record, bool *visited, 
            int pathLength, struct computer computers[], int path[]) {
    for (int i = 0; i < pathLength; i++) {
        Vertex w = path[i];
        if (i != 0 && v == w) {
            v = w;
            vNum = i;
            continue;
        }
        //check if there is actually a connection, if not return error
        if (i != 0 && GraphIsAdjacent(g, v, w) == false) {
            res.status = NO_CONNECTION;
            res.elapsedTime = total;
            return res;
        }
        //check if current computer has security access to next, if not error
        if (!(computers[path[i]].securityLevel <= 
                    computers[path[vNum]].securityLevel + 1)) {
            res.status = NO_PERMISSION;
            res.elapsedTime = total;
            return res;
        }
        //Get edge time for v and w. If none failed connection. Else add time.
        if (i != 0) {
            record = GraphEdgeTime(g, v, w);
        }
        if (record == -1) {
            res.status = NO_CONNECTION;
            res.elapsedTime = total;
            return res;
        } else {
            total = total + record;
        }
        //If next computer not visited before, can add it's time to path time
        if (visited[w] == false) {
            total = total + computers[path[i]].poodleTime;
        }
        visited[w] = true;
        v = w;
        vNum = i;
    }

    res.elapsedTime = total;
    return res;
}


////////////////////////////////////////////////////////////////////////
// Task 2

/**
 * Calls for new graph to be created using number of computers given, and
 * updates graph with given edge values.
 * Creates dfsStats and dfsStats temporary arrays. In a loop
 * Calls GraphDfs helper function to depth first search from each node in
 * the graph, passing in dfsStatsTemp array. This helper stores the 
 * max path length traversed in index 0 of this array. If the next 
 * depth first search traverses longer path than the last, that path and length
 * is copied into dfsStats array. 
 * Once longest path is achieved, stores only path in resultComputers array 
 * Calls callMerge to order path computers in ascending order
 * Then stores source, path length and path in struct chooseSourceResult res
 * returns res.
  */
struct chooseSourceResult chooseSource(
    struct computer computers[], int numComputers,
    struct connection connections[], int numConnections
) {
    Graph g = GraphNew(numComputers);
    int *dfsStats = checkedMalloc((numComputers + 1) * sizeof(int));
    //error if out of mem
    int *dfsStatsTemp = checkedMalloc((numComputers + 1) * sizeof(int));
    //error if out of mem
    for (int i = 0; i < numComputers + 1; i++) {
        dfsStats[i] = -1;
        dfsStatsTemp[i] = -1;
    }
    for (int i = 0; i < numConnections; i++) {
        GraphInsertEdge(g, connections[i].computerA, connections[i].computerB, 
                connections[i].transmissionTime);
    }

    //depth first search from each node in the graph and store path
    //records source node and longest path achieved in dfsStats.
    for (int i = 0; i < numComputers; i++) {
        GraphDfs(g, i, dfsStatsTemp, computers);
        if (dfsStatsTemp[0] > dfsStats[0]) {
            for (int j = 0; j < numComputers + 1; j++) {
                dfsStats[j] = dfsStatsTemp[j];
            }
        }
    }

    int *resultComputers = checkedMalloc(dfsStats[0] * sizeof(int));
    onlyDfsPath(resultComputers, dfsStats);
    callMerge(resultComputers, dfsStats[0]);
    
    int sourceDFS = dfsStats[1];
    int numDFS = dfsStats[0];
    struct chooseSourceResult res = {sourceDFS, numDFS, resultComputers};

    free(dfsStats);
    free(dfsStatsTemp);
    GraphFree(g);
    return res;
}


////////////////////////////////////////////////////////////////////////
// Task 3
/**
 * Given a source computer, poodles as many computers as possible in 
 * the shortest time possible.
 * Creates graph for given number of vertices and inputs given edge times.
 * Creates dfsStats array for length 1 more than 
 * number of computers in graph so index 0 can store dfs path length.
 * Initialises all values to -1.
 * Calls GraphDfs to record longest path available from source computer given
 * in main.
 * Creates new array vSet, and calls onlyDfsPath and callMerge helpers
 * to transfer only the computers in path from dfsStats in ascending order into
 * the array vSet (so excludes index 0 which is path length).
 * Creates vSetResCopy and sets all values to -1. Then for all computers 
 * in vSet, sets value in vSetResCopy index which equals the computer in vSet to 
 * the computer's number. 
 * Then passes vSetResCopy into helper GraphDijkstra, along with a neighbours
 * and distance array created and initialised using neighboursArray and 
 * distanceArray helpers. The purpose of this is creating a set of
 * vertices that GraphDijkstra can use to check if those vertices in the graph
 * have been visited when executing Dijkstra algorithm. Some vertices (ie
 * the ones not in the dfs path) are already marked -1, meaning visited in
 * the GraphDijkstra helper, so it won't try and visit them as we 
 * already know that these will not be on the path from the shortest computer.
 * This increases efficiency of the algorithm. By using dfs functions, we 
 * have already found how MANY computers we can access from source, now
 * we call GraphDijkstra to find out the quickest path to access these.
 * Stores number of computers in path in res struct.
 * Stores computers, time poodled for each computer and which computers poodled
 * from that computer in struct poodleResult res by calling storePoodle.
 * Returns res.
 */
struct poodleResult poodle(struct computer computers[], int numComputers, 
            struct connection connections[], int numConnections, 
            int sourceComputer) {
    Graph g = GraphNew(numComputers);
    for (int i = 0; i < numConnections; i++) {
        Vertex v = connections[i].computerA;
        Vertex w = connections[i].computerB;
        transmissionTime t = connections[i].transmissionTime;
        GraphInsertEdge(g, v, w, t);
    }

    int *dfsStats = checkedMalloc((numComputers + 1) * sizeof(int));
    for (int i = 0; i < numComputers + 1; i++) {
        dfsStats[i] = -1;
    }
    GraphDfs(g, sourceComputer, dfsStats, computers);

    //Set vSetResCopy array with computers in dfs = index, otherwise -1
    int *vSet = checkedMalloc((dfsStats[0]) * sizeof(int));
    onlyDfsPath(vSet, dfsStats);
    callMerge(vSet, dfsStats[0]);
    int *vSetResCopy = checkedMalloc(numComputers * sizeof(int));
    for (int i = 0; i < numComputers; i++) {
        vSetResCopy[i] = -1;
    }
    int numDfsComps = dfsStats[0];
    for (int i = 0; i < numDfsComps; i++) {
        int compInPath = vSet[i];
        vSetResCopy[compInPath] = compInPath;
    }
    free(dfsStats);

    struct computerList **neighbours = neighboursArray(g);
    int *distance = distanceArray(numComputers);
    GraphDijkstra(g, sourceComputer, vSetResCopy, connections, numDfsComps, 
                neighbours, computers, distance);
    
    struct poodleResult res = {0, NULL};
    res.numSteps = numDfsComps;
    res = storePoodle(res, distance, neighbours, numDfsComps, 
                numComputers, vSetResCopy);
    
    free(vSet);
    free(vSetResCopy);
    freeDistanceArray(distance);
    freeNeighboursArray(neighbours, g);
    GraphFree(g);
    return res;
}

/**
 * Stores longest depth first search path as a copy into resultComputers array
 * from passed in dfsStats array.
 */
static void onlyDfsPath(int *resultComputers, int *dfsStats) {
    for (int i = 0; i <= dfsStats[0] - 1; i++) {
        resultComputers[i] = dfsStats[i + 1];
    }
}

/**
 * Calls helper mergeSort to mergesort array passed in, for lenght passed in.
 */
static void callMerge(int *resultComputers, int arrayLength) {
    mergeSort(resultComputers, 0, arrayLength - 1);
}

/**
 * Recursively sorts integers in given array in ascending order by using
 * merge sort algorithm
 */
static void mergeSort(int *resultComputers, int lo, int hi) {
    if (lo >= hi) {
        return;
    }
    int mid = (lo + hi) / 2;
    mergeSort(resultComputers, lo, mid);
    mergeSort(resultComputers, mid + 1, hi);
    mergeSorted(resultComputers, lo, mid, hi);
}

/**
 * Merges two sorted subarrays into single sorted segment within the
 * original array given.
 * 
 */ 
static void mergeSorted(int *resultComputers, int lo, int mid, int hi) {
    int *temp = checkedMalloc((hi - lo + 1) * sizeof(int));
    int i = lo;
    int k = mid + 1;
    int count = 0;

    while (i <= mid && k <= hi) {
        if (resultComputers[i] <= resultComputers[k]) {
            temp[count] = resultComputers[i];
            i++;
        } else {
            temp[count] = resultComputers[k];
            k++;
        }
        count++;
    }

    while (i <= mid) {
        temp[count] = resultComputers[i];
        i++;
        count++;
    }
    while (k <= hi) {
        temp[count] = resultComputers[k];
        k++;
        count++;
    }

    for (int m = lo, count = 0; m <= hi; m++, count++) {
        resultComputers[m] = temp[count];
    }
    free(temp);
}

/**
 * Starting from first index in res.steps array
 * Traverses vSetResCopy and distance array to find minimum distance.
 * Gets corresponding computer for that distance.
 * Stores these values in step struct. 
 * Calls copyNeighbours to copy linked list of neighbours for that computer
 * (i.e. computers that are accessed from that computer in the Dijkstra path)
 * into recipients linked list in res struct.
 * Returns updated res struct.
 */
static struct poodleResult storePoodle(struct poodleResult res, int *distance, 
            struct computerList **neighbours, int numDfsComps, 
            int numComputers, int *vSetResCopy) {
    res.steps = calloc(numDfsComps, sizeof(struct step));
    for (int i = 0; i < numDfsComps; i++) {
        res.steps[i].recipients = NULL;
    }

    for (int j = 0; j < numDfsComps; j++) {
        int minTime = INT_MAX;
        int compIndex = 0;
        for (int i = 0; i < numComputers; i++) {
            if (distance[i] < minTime && vSetResCopy[i] == -1) {
                minTime = distance[i];
                compIndex = i;
            }
        }
        vSetResCopy[compIndex] = compIndex;
        res.steps[j].computer = compIndex;
        res.steps[j].time = minTime;

        struct computerList *curr = neighbours[compIndex];
        res = copyNeighbours(res, curr, j);
    }

    return res;
}

/**
 * Creates copy of ordered linked list of neighbours pointed to by curr into
 * res.steps[j].recipients. Returns updated res.
 */
static struct poodleResult copyNeighbours(struct poodleResult res, 
            struct computerList *curr, int j) {
    if (curr == NULL) {
        return res;
    }
    struct computerList *head = NULL;
    struct computerList *traverse = NULL;

    while (curr != NULL) {
        struct computerList *new = checkedMalloc(sizeof(struct computerList));
        new->computer = curr->computer;
        new->next = NULL;

        //attach to new list
        if (head == NULL) {
            head = new;
            traverse = new;
        } else {
            traverse->next = new;
            traverse = new;
        }
        curr = curr->next;
    }

    //Assign new copied list to jth step in results struct
    res.steps[j].recipients = head;
    return res; 
}


////////////////////////////////////////////////////////////////////////
// Task 4

/**
 * Describe your solution in detail here:
 *
 * TODO
 */

 /**
  * Initialises graph. Creates 2 distance arrays, one for recording
  * initial minimum distances that a normal Dijkstra algorithm would find for
  * the graph (i.e. if can now access a node in shorter time
  * due to security update and this node had been accessed before
  * normally, would not update with this time -- this follows constraint
  * "the quickest time that it can be poodled (for the first time)"
  * for which time you store in struct poodleResult. So only times from
  * distance array are stored in this array). The other array, 
  * distanceSec is used to store minimum times like the case mentioned above.
  * However, this array also gets added with any extra time it took to 
  * traverse a path and then get to the node to update its security level,
  * so it could then access the new node. 
  * So distanceSec records times for nodes when those times are a result of
  * security levels being changed. E.g. records any shorter times due to 
  * security levels changing.
  * Because, if you access a node you haven't accessed before as a result
  * of security change, you would record that nodes time in distance array
  * as it's computer poodle time + edge time + time from distanceSec, as you
  * need to also add all the time it took to upate previous node security level
  * to then access this new node.
  * Creates two arrays and stores all computers in graph at their corresponding
  * indexes, vSet and vSetCopy. vSetCopy used to appropriately update res
  * as explained in advUpdateRes header. Creates ogSecLevel array
  * and initialises it with original sec level of each computer, with
  * index of array corresponding to the number fo the computer in the graph.
  * These are all passed to helper advancedDijkstra which has algorithm
  * to Dijkstra alogirthm traverse through graph in normal way using minimum
  * heap priority queue. advancedDijkstra calls helper advancedDijkstraUpdate
  * to update minimum time, which is where my algorithm differs from 
  * original dijkstra and is explained below for how distance and distanceSec
  * arrays are updated. V is the node we're on in the graph//node
  * retrieved from pq, and w is the adjacent node to v we are potentially
  * updating minimum distance of
  * If new minimum time to access neighbour node w of v passed in
  * and you would have been able to access this computer using original
  * security levels, then update minimum distance of w in distance.
  * If distanceSec hasn't been updated yet, update it with this minimum
  * distance. If it has been, and the value for w in distanceSec is larger
  * than this new minimum distance, then update it. If it is smaller,
  * then don't update distanceSec. 
  * Then push the minimum distance of w onto the 
  * priority queue.
  * if this is a new minimum distance but you wouldn't have been able to
  * access this computer through security levels originally,
  * then the new minimum distance for this computer needs to take into
  * account the amount of time it took to upgrade the previous nodes 
  * security level, so update distance[w] with minimum distance
  * of previous node v from distanceSec, + w computer poodle time +
  * edge time between w and v. Then push this minimum distance of w
  * onto the priority queue.
  * When between w and v is not a new minimum distance, but v has a higher
  * security level, then update the security level of w to v. Record
  * secUpdate[w] = true to show it has been updated. If v was never
  * updated with higher security, then update distanceSec[w] 
  * with minimum distance to v in distance array, + w poodle time +
  *  w to v edge time.
  * If v has been security updated before, then the time taken to update
  * security of w must also include the time taken to update the security
  * of v, so distanceSec[w] = distanceSec[v] + wCompTime + wEdgeTime;
  * the minimum distance to w which is in distance[w] is pushed onto 
  * priotity queue.
 * distance and distanceSec now updated. Updates struct poodleResult res.
 * by calling advUpdateRes
  */
struct poodleResult advancedPoodle(
    struct computer computers[], int numComputers,
    struct connection connections[], int numConnections,
    int sourceComputer
) {
    Graph g = GraphNew(numComputers);
    for (int i = 0; i < numConnections; i++) {
        Vertex v = connections[i].computerA;
        Vertex w = connections[i].computerB;
        transmissionTime t = connections[i].transmissionTime;
        GraphInsertEdge(g, v, w, t);
    }

    int *distance = distanceArray(numComputers);
    int *distanceSec = distanceArray(numComputers);
    int *vSet = checkedMalloc(numComputers * sizeof(int));
    int *vSetCopy = checkedMalloc(numComputers * sizeof(int));
    for (int i = 0; i < numComputers; i++) {
        vSet[i] = i;
        vSetCopy[i] = i;
    }
    int *ogSecLevel = checkedMalloc(numComputers * sizeof(int));
    for (int i = 0; i < numComputers; i++) {
        ogSecLevel[i] = computers[i].securityLevel;
    }
    advancedDijkstra(g, distance, computers, numComputers, sourceComputer, 
                vSet, ogSecLevel, distanceSec);
    
    //Find the path length by checking how many nodes have been visited (-1)
    int path = 0;
    for (int i = 0; i < numComputers; i++) {
        if (vSet[i] == -1) {
            path++;
        }
    }
    struct poodleResult res = {0, NULL};
    res.numSteps = path;
    res = advUpdateRes(res, path, numComputers, distance, vSet, vSetCopy);

    freeDistanceArray(distance);
    freeDistanceArray(distanceSec);
    free(vSet);
    free(vSetCopy);
    free(ogSecLevel);
    GraphFree(g);
    return res;
}

/**
 * Initialises steps array in res, creates steps array to be length of 
 * path poodled in main function. Uses vSet to check if it was a computer
 * on the Dijkstra path, uses vSetCopy to check if computer has been
 * added to rest struct yet. Updates res accordingly then returns.
 */
static struct poodleResult advUpdateRes(struct poodleResult res, int path, 
            int numComputers, int *distance, int *vSet, int *vSetCopy) {
    res.steps = calloc(path, sizeof(struct step));
    for (int i = 0; i < path; i++) {
        res.steps[i].recipients = NULL;
    }
    for (int j = 0; j < path; j++) {
        int minTime = INT_MAX;
        int compIndex = 0;
        for (int i = 0; i < numComputers; i++) {
            if (distance[i] < minTime && vSet[i] == -1 && vSetCopy[i] != -1) {
                minTime = distance[i];
                compIndex = i;
            }
        }
        res.steps[j].computer = compIndex;
        res.steps[j].time = minTime;
        vSetCopy[compIndex] = -1;
    }
    return res;
}

static void *checkedMalloc(size_t size) {
    void *ptr = malloc(size);
    if (ptr == NULL) {
        fprintf(stderr, "Error: malloc failed\n");
        exit(EXIT_FAILURE);
    }
    return ptr;
}