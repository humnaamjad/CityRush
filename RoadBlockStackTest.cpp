
#include "Graph.h"
#include "RoadBlockStack.h"
#include <iostream>
using namespace std;


// Block road and push it into Stack
void blockRoadWithStack(Graph& graph, RoadBlockStack& stack, int from, int to)
{
    if (graph.blockRoad(from, to))
    {
        stack.push(from, to);

        cout << "Road " << from << " -> " << to
             << " blocked successfully!\n";
    }
    else
    {
        cout << "Could not block road!\n";
    }
}


// Undo most recent road closure
void undoLastRoadClosure(Graph& graph, RoadBlockStack& stack)
{
    int from, to;

    if (!stack.peek(from, to))
    {
        cout << "No road closures to undo!\n";
        return;
    }

    if (graph.unblockRoad(from, to))
    {
        stack.pop(from, to);

        cout << "Road " << from << " -> " << to<< " reopened successfully!\n";
    }
    else
    {
        cout << "Could not reopen road!\n";
    }
}


int main()
{
    Graph graph(4);
    RoadBlockStack stack;

    // Add roads
    graph.addDirectedEdge(0, 1, 2, 4);
    graph.addDirectedEdge(1, 2, 3, 5);
    graph.addDirectedEdge(2, 3, 4, 6);
    graph.addDirectedEdge(0, 3, 15, 20);

    cout << "\n========== ORIGINAL ROUTE ==========\n";
    graph.dijkstra(0, 3, false);


    cout << "\n========== BLOCK ROADS ==========\n";

    blockRoadWithStack(graph, stack, 0, 1);
    blockRoadWithStack(graph, stack, 1, 2);


    cout << "\n========== ROUTE AFTER BLOCKING ==========\n";
    graph.dijkstra(0, 3, false);


    cout << "\n========== UNDO FIRST TIME ==========\n";

    undoLastRoadClosure(graph, stack);
    graph.dijkstra(0, 3, false);


    cout << "\n========== UNDO SECOND TIME ==========\n";

    undoLastRoadClosure(graph, stack);
    graph.dijkstra(0, 3, false);


    cout << "\n========== CHECK STACK ==========\n";

    if (stack.isEmpty())
        cout << "Stack is empty!\n";
    else
        cout << "Stack is not empty!\n";


    cout << "\n========== UNDO EMPTY STACK ==========\n";

    undoLastRoadClosure(graph, stack);

    return 0;
}
