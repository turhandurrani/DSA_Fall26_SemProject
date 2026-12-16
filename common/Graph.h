//Graph.h - directed graph of league results, stored as adjacency lists
//an edge A -> B means "A beat B", so a path A -> B -> C is a chain of wins
#pragma once
#include "IntQueue.h"
#include "Models.h"


struct EdgeNode{
    int to;
    EdgeNode* next;
};


class H2HGraph{
    EdgeNode* adj[MAX_TEAMS];

public:
    H2HGraph(){
        for (int i = 0; i < MAX_TEAMS; i++)
            adj[i] = nullptr;
    }

    ~H2HGraph(){
        for (int i = 0; i < MAX_TEAMS; i++){
            while (adj[i] != nullptr){
                EdgeNode* old = adj[i];
                adj[i] = adj[i]->next;
                delete old;
            }
        }
    }

    H2HGraph(const H2HGraph&) = delete;
    H2HGraph& operator=(const H2HGraph&) = delete;

    //O(1), inserts at the head of from's list
    void addEdge(int from, int to){
        adj[from] = new EdgeNode{to, adj[from]};
    }

    /*
    Input: from, to: team indexes, path: array to fill
    Output: length of the shortest chain of wins (stored in path), 0 if none
    Breadth-first search explores in rings of 1 win, 2 wins, ...
    so the first time it reaches "to" the chain is the shortest
    O(V + E), every team and every result is visited at most once
    */
    int findPath(int from, int to, int path[]) const{
        bool visited[MAX_TEAMS] = {false};
        int parent[MAX_TEAMS];  //parent[x] = team that beat x on the route
        IntQueue queue;         //array based queue, each team enters once

        visited[from] = true;
        parent[from] = -1;
        queue.enqueue(from);
        while (!queue.isEmpty()){
            int cur = queue.dequeue();
            if (cur == to)
                break;
            for (EdgeNode* e = adj[cur]; e != nullptr; e = e->next){
                if (!visited[e->to]){
                    visited[e->to] = true;
                    parent[e->to] = cur;
                    queue.enqueue(e->to);
                }
            }
        }
        if (!visited[to])
            return 0;

        //walk back from "to" through the parents, then reverse
        int len = 0;
        for (int x = to; x != -1; x = parent[x])
            path[len++] = x;
        for (int i = 0; i < len / 2; i++){
            int temp = path[i];
            path[i] = path[len - 1 - i];
            path[len - 1 - i] = temp;
        }
        return len;
    }
};
