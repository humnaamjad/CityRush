
#ifndef GRAPH_H
#define GRAPH_H

#include "MinHeap.h"
#include <iostream>
#include <string>
using namespace std;


struct Node{
    int vertex;
    double distanceKm;
    double travelTimeMin;
    bool blocked = false;
    Node* next = NULL;

    Node(int v, double d, double t){
        vertex = v;
        distanceKm = d;
        travelTimeMin = t;
    }
};


struct RoadNode
{
    long long id;
    double latitude;
    double longitude;
};


class Graph
{
    int V;
    Node** head;

public:

    // Constructor
    Graph(int vertices)
    {
        V = vertices;

        head = new Node*[V];

        for (int i = 0; i < V; i++)
        {
            head[i] = NULL;
        }
    }

    // Add edge
    void addDirectedEdge(int u, int v,double distance,double travelTime){
    Node* newNode = new Node(v, distance, travelTime);

    newNode->next = head[u];
    head[u] = newNode;
    }

private:
    friend class RoadBlockStack;

    bool blockRoad(int from, int to)
    {
        if(from < 0 || from >= V || to < 0 || to >= V)
            return false;
        bool changed = false;
        Node* temp = head[from];
        while(temp != NULL){
            if(temp->vertex == to && !temp->blocked){
                temp->blocked = true;
                changed = true;
            }
            temp = temp->next;
        }
        return changed;
    }

    bool unblockRoad(int from, int to)
    {
        if(from < 0 || from >= V || to < 0 || to >= V)
            return false;
        bool changed = false;
        Node* temp = head[from];
        while(temp != NULL){
            if(temp->vertex == to && temp->blocked){
                temp->blocked = false;
                changed = true;
            }
            temp = temp->next;
        }
        return changed;
    }

public:
    double getRoadDistance(int from, int to)
    {
        if(from < 0 || from >= V || to < 0 || to >= V)
            return -1;
        double distance = 1e18;
        Node* temp = head[from];
        while(temp != NULL){
            if(temp->vertex == to && !temp->blocked && temp->distanceKm < distance)
                distance = temp->distanceKm;
            temp = temp->next;
        }
        return distance == 1e18 ? -1 : distance;
    }

    // Display adjacency list
    void display(){
        for (int i = 0; i < V; i++){
            cout << i << " -> ";

            Node* temp = head[i];

            while (temp != NULL){
                cout << "(" << temp->vertex<< ", " << temp->distanceKm << " km, " << temp->travelTimeMin << " min) -> ";

                temp = temp->next;
            }

            cout << "NULL" << endl;
        }
    }

    void displayNode(int index)
    {
    if (index < 0 || index >= V)
    {
        cout << "Invalid node index!" << endl;
        return;
    }

    cout << "\nNode " << index << " -> ";

    Node* temp = head[index];

    while (temp != NULL)
    {
        cout << "(" << temp->vertex<< ", " << temp->distanceKm << " km"<< ", " << temp->travelTimeMin << " min) -> ";
        temp = temp->next;
    }

    cout << "NULL" << endl;
    }

    double dijkstra(int source, int destination, bool useTime, bool showRoute = true)
    {
        const double INF = 1e18;

        // Validate source and destination
        if (source < 0 || source >= V ||destination < 0 || destination >= V)
        {
            if (showRoute)
                cout << "Invalid source or destination!" << endl;

            return INF;
        }

        double* dist = new double[V];
        int* parent = new int[V];
        bool* visited = new bool[V];

        // Initialize arrays
        for (int i = 0; i < V; i++)
        {
            dist[i] = INF;
            parent[i] = -1;
            visited[i] = false;
        }

        dist[source] = 0;
        MinHeap heap;
        heap.insert(source, 0);

        // Dijkstra's Algorithm
        while (!heap.isEmpty()){
            HeapNode current;

            if (!heap.removeMin(current))
                break;

            int u = current.vertex;

            // Skip outdated or already visited entries
            if (visited[u] || current.distance > dist[u])
                continue;

            visited[u] = true;

            if (u == destination)
                break;

            Node* temp = head[u];

            while (temp != NULL)
            {
                int v = temp->vertex;

                double weight;

                if (useTime)
                    weight = temp->travelTimeMin;
                else
                    weight = temp->distanceKm;

                if (!temp->blocked && !visited[v] && dist[u] + weight < dist[v]){ //RELAXATION
                    dist[v] = dist[u] + weight;
                    parent[v] = u;

                    heap.insert(v, dist[v]);
                }

                temp = temp->next;
            }
        }

        double answer = dist[destination];

        // Check if destination is unreachable
        if (answer == INF)
        {
            if (showRoute)
                cout << "No path exists!" << endl;
        }
        else if (showRoute)
        {
            // Display result
            if (useTime)
                cout << "Estimated Travel Time: " << answer << " minutes" << endl;
            else
                cout << "Shortest Distance: " << answer << " km" << endl;

            // Reconstruct route
            int* path = new int[V];
            int pathSize = 0;

            int current = destination;

            while (current != -1)
            {
                path[pathSize++] = current;
                current = parent[current];
            }

            cout << "Route: ";

            for (int i = pathSize - 1; i >= 0; i--)
            {
                cout << path[i];

                if (i > 0)
                    cout << " -> ";
            }

            cout << endl;

            delete[] path;
        }

        // Free memory
        delete[] dist;
        delete[] parent;
        delete[] visited;

        return answer;
    }

//dijkstra logic but returns the shortest path's route
int* getShortestPath(int source, int destination, int& pathLength)  //exposes the route calculated for vehicle movement
{
    const double INF = 1e18;

    pathLength = 0;

    if (source < 0 || source >= V ||
        destination < 0 || destination >= V)
        return NULL;

    double* dist = new double[V];
    int* parent = new int[V];
    bool* visited = new bool[V];

    for (int i = 0; i < V; i++)
    {
        dist[i] = INF;
        parent[i] = -1;
        visited[i] = false;
    }

    dist[source] = 0;

    // Same Dijkstra logic, using distance
    for (int count = 0; count < V; count++)
    {
        int u = -1;
        double minimum = INF;

        for (int i = 0; i < V; i++)
        {
            if (!visited[i] && dist[i] < minimum)
            {
                minimum = dist[i];
                u = i;
            }
        }

        if (u == -1)
            break;

        visited[u] = true;

        if (u == destination)
            break;

        Node* temp = head[u];

        while (temp != NULL)
        {
            int v = temp->vertex;

            if (!temp->blocked &&!visited[v] && dist[u] + temp->distanceKm < dist[v]){
                dist[v] = dist[u] + temp->distanceKm;
                parent[v] = u;
            }

            temp = temp->next;
        }
    }

    // Check if destination is unreachable
    if (dist[destination] == INF)
    {
        delete[] dist;
        delete[] parent;
        delete[] visited;

        return NULL;
    }

    // Reconstruct path
    int* tempPath = new int[V];
    int current = destination;

    while (current != -1)
    {
        tempPath[pathLength++] = current;
        current = parent[current];
    }

    int* path = new int[pathLength];

    for (int i = 0; i < pathLength; i++)
    {
        path[i] = tempPath[pathLength - 1 - i];
    }

    delete[] tempPath;
    delete[] dist;
    delete[] parent;
    delete[] visited;

    return path;
}
    

    // Destructor
    ~Graph()
    {
        for (int i = 0; i < V; i++)
        {
            Node* temp = head[i];

            while (temp != NULL)
            {
                Node* del = temp;
                temp = temp->next;
                delete del;
            }
        }

        delete[] head;
    }
};


// Function declarations
int loadNodes(RoadNode*& nodes);
int findNodeIndex(RoadNode* nodes, int totalNodes, long long id);
bool loadRoads(Graph& graph, RoadNode* nodes, int totalNodes);

#endif
