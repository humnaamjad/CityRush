#ifndef ROADBLOCKSTACK_H
#define ROADBLOCKSTACK_H

#include "Graph.h"

struct BlockedRoad{  //starting and ending graph node indexes (retrieved from OSM ID)
    int from; 
    int to;   
};

class RoadBlockStack{ //Adds and pops the blocked roads from the stack
    BlockedRoad* roads; //pointer to dynamic array of blocked roads
    int top;
    int capacity; //maximum number of blocked roads that can be stored in the stack
    Graph* owner = NULL;

public:
    // Constructor
    RoadBlockStack()
    {
        capacity = 10;
        top = -1;
        roads = new BlockedRoad[capacity];
    }

private:
    // Push
    void push(int from, int to)
    {
        if (top + 1 == capacity)
        {
            int newCapacity = capacity * 2;

            BlockedRoad* newRoads = new BlockedRoad[newCapacity];

            for (int i = 0; i <= top; i++)
                newRoads[i] = roads[i];

            delete[] roads;

            roads = newRoads;
            capacity = newCapacity;
        }
        top++;
        
        roads[top].from = from;
        roads[top].to = to;
    }

    // Pop
    bool pop(int& from, int& to)
    {
        if (isEmpty())
            return false;

        from = roads[top].from;
        to = roads[top].to;

        top--;

        return true;
    }

public:
    // Peek
    bool peek(int& from, int& to)
    {
        if (isEmpty())
            return false;

        from = roads[top].from;
        to = roads[top].to;

        return true;
    }

    bool closeRoad(Graph& graph, int from, int to)
    {
        if((owner != NULL && owner != &graph) || !graph.blockRoad(from, to))
            return false;
        owner = &graph;
        push(from, to);
        return true;
    }

    bool undoRoad(Graph& graph)
    {
        int from, to;
        if(owner != &graph || !peek(from, to) || !graph.unblockRoad(from, to))
            return false;
        pop(from, to);
        if(isEmpty()) owner = NULL;
        return true;
    }

    // Check if empty
    bool isEmpty()
    {
        return top == -1;
    }

    // Destructor
    ~RoadBlockStack()
    {
        delete[] roads;
    }
};

#endif
