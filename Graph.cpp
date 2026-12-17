#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
using namespace std;


struct Node{
    int vertex;
    double distanceKm;
    double travelTimeMin;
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

struct Place
{
    int placeID;
    string name;
    double latitude;
    double longitude;
    long long nodeID;
    string type;
    double nearestDistance;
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


    // Display adjacency list
    void display()
    {
        for (int i = 0; i < V; i++)
        {
            cout << i << " -> ";

            Node* temp = head[i];

            while (temp != NULL)
            {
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

    // Dijkstra's algorithm
    void dijkstra(int source, int destination, bool useTime)
    {
        //input validation
        if (source < 0 || source >= V ||
    destination < 0 || destination >= V){
    cout << "Invalid source or destination!" << endl;
    return;
    }

        const double INF = 1e18;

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

        for (int count = 0; count < V; count++)
        {
            int u = -1;
            double minimum = INF;

            // Find minimum distance vertex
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

            // Visit neighbours
            Node* temp = head[u];

            while (temp != NULL)
            {
               int v = temp->vertex;

            double weight;

            if (useTime){
                weight = temp->travelTimeMin;
            }
            else{
                weight = temp->distanceKm;
            }

                if (!visited[v] &&
                    dist[u] + weight < dist[v])
                {
                    dist[v] = dist[u] + weight;
                    parent[v] = u;
                }

                temp = temp->next;
            }
        }

        if (dist[destination] == INF)
        {
            cout << "\nNo path exists!" << endl;
        }
        else
        {
            if (useTime)
            {
            cout << "\nEstimated Travel Time: "<< dist[destination] << " minutes" << endl;
            }
            else
            {
            cout << "\nShortest Distance: "<< dist[destination] << " km" << endl;
            }

            int* path = new int[V];
            int size = 0;

            int current = destination;

            while (current != -1)
            {
                path[size++] = current;
                current = parent[current];
            }

            if (useTime)
                cout << "Fastest Route: ";
            else
            cout << "Shortest Distance Route: ";

            for (int i = size - 1; i >= 0; i--)
            {
                cout << path[i];

                if (i > 0)
                    cout << " -> ";
            }

            cout << endl;

            delete[] path;
        }

        delete[] dist;
        delete[] parent;
        delete[] visited;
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


int loadNodes(RoadNode*& nodes)
{
    ifstream file("nodes.csv");

    if (!file.is_open())
    {
        cout << "Error opening nodes.csv!" << endl;
        return 0;
    }

    string line;

    // Skip CSV header
    getline(file, line);

    // First pass: count nodes
    int count = 0;

    while (getline(file, line))
    {
        if (!line.empty())
            count++;
    }

    file.close();

    // Allocate dynamic array
    nodes = new RoadNode[count];

    // Second pass: read actual data
    ifstream input("nodes.csv");

    if (!input.is_open())
    {
        delete[] nodes;
        nodes = NULL;
        cout << "Error reopening nodes.csv!" << endl;
        return 0;
    }

    getline(input, line); // Skip header

    int index = 0;

    while (getline(input, line) && index < count)
    {
        if (line.empty())
        continue;

        stringstream ss(line);

        string id, lat, lon;

        getline(ss, id, ',');
        getline(ss, lat, ',');
        getline(ss, lon, ',');

        nodes[index].id = stoll(id);
        nodes[index].latitude = stod(lat);
        nodes[index].longitude = stod(lon);

        index++;
    }

    input.close();

    cout << "Total nodes loaded: " << index << endl;

    return index;
}


int loadPlaces(Place*& places)
{
    ifstream file("places.csv");

    if (!file.is_open())
    {
        cout << "Error opening places.csv!" << endl;
        return 0;
    }

    string line;

    // Skip header
    getline(file, line);

    int count = 0;

    // Count records
    while (getline(file, line))
    {
        if (!line.empty())
            count++;
    }

    file.close();

    places = new Place[count];

    file.open("places.csv");
    getline(file, line); // Skip header again

    int index = 0;

    while (getline(file, line))
    {
        if (line.empty())
            continue;

        stringstream ss(line);

        string placeID, name, latitude, longitude;
        string nodeID, type, nearestDistance;

        getline(ss, placeID, ',');
        getline(ss, name, ',');
        getline(ss, latitude, ',');
        getline(ss, longitude, ',');
        getline(ss, nodeID, ',');
        getline(ss, type, ',');
        getline(ss, nearestDistance, ',');

        places[index].placeID = stoi(placeID);
        places[index].name = name;
        places[index].latitude = stod(latitude);
        places[index].longitude = stod(longitude);
        places[index].nodeID = stoll(nodeID);
        places[index].type = type;
        places[index].nearestDistance = stod(nearestDistance);

        index++;
    }

    file.close();

    cout << "Total places loaded: " << index << endl;

    return index;
}

string toLowerCase(string str)
{
    for (int i = 0; i < str.length(); i++)
    {
        str[i] = tolower(str[i]);
    }

    return str;
}

int findPlace(Place* places, int totalPlaces, string searchName)
{
    searchName = toLowerCase(searchName);

    for (int i = 0; i < totalPlaces; i++)
    {
        if (toLowerCase(places[i].name) == searchName)
        {
            return i;
        }
    }

    return -1;
}


int findNodeIndex(RoadNode* nodes, int totalNodes, long long id)
{
    for (int i = 0; i < totalNodes; i++)
    {
        if (nodes[i].id == id)
        {
            return i;
        }
    }

    return -1;
}

void loadRoads(Graph& graph, RoadNode* nodes, int totalNodes)
{
    ifstream file("roads.csv");

    if (!file.is_open())
    {
        cout << "Error opening roads.csv!" << endl;
        return;
    }

    string line;

    // Skip CSV header
    getline(file, line);

    int roadsLoaded = 0;

    while (getline(file, line))
    {
        if (line.empty())
            continue;

        stringstream ss(line);

        string roadID, from, to, distance, travelTime, roadType;

        getline(ss, roadID, ',');
        getline(ss, from, ',');
        getline(ss, to, ',');
        getline(ss, distance, ',');
        getline(ss, travelTime, ',');
        getline(ss, roadType, ',');

        // Convert CSV values into correct data types
        long long fromID = stoll(from);
        long long toID = stoll(to);

        double dist = stod(distance);
        double time = stod(travelTime);

        // Find array indexes
        int u = findNodeIndex(nodes, totalNodes, fromID);
        int v = findNodeIndex(nodes, totalNodes, toID);

        // Add road to graph
        if (u != -1 && v != -1)
        {
            graph.addDirectedEdge(u, v, dist, time);
            roadsLoaded++;
        }
    }

    file.close();

    cout << "\nTotal roads loaded: " << roadsLoaded << endl;
}


int main()
{
    RoadNode* nodes = NULL;

    int totalNodes = loadNodes(nodes);

    if (totalNodes == 0)
    {
        delete[] nodes;
        return 0;
    }

    // Load places
    Place* places = NULL;
    int totalPlaces = loadPlaces(places);

    if (totalPlaces == 0)
    {
        delete[] places;
        delete[] nodes;
        return 0;
    }

    // Create graph and load roads
    Graph graph(totalNodes);
    loadRoads(graph, nodes, totalNodes);

    int choice;

    do
    {
        cout << "\n========== CITYRUSH ==========\n";
        cout << "1. Find Shortest Distance\n";
        cout << "2. Find Fastest Route\n";
        cout << "3. Exit\n";

        cout << "\nEnter your choice: ";

        if (!(cin >> choice))
        {
            cout << "\nInvalid input! Please enter a number." << endl;
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        switch (choice)
        {
            case 1:
            case 2:
            {
                string sourceName, destinationName;

                cin.ignore(10000, '\n');

                cout << "\nEnter starting place: ";
                getline(cin, sourceName);

                cout << "Enter destination place: ";
                getline(cin, destinationName);

                // Search places
                int sourcePlace = findPlace(places, totalPlaces, sourceName);
                int destinationPlace = findPlace(places, totalPlaces, destinationName);

                if (sourcePlace == -1 || destinationPlace == -1)
                {
                    cout << "\nPlace not found!" << endl;
                    break;
                }

                // Convert place IDs into graph indexes
                int source = findNodeIndex(nodes, totalNodes, places[sourcePlace].nodeID);
                int destination = findNodeIndex(nodes, totalNodes, places[destinationPlace].nodeID);

                if (source == -1 || destination == -1)
                {
                    cout << "\nCould not find corresponding road nodes!" << endl;
                    break;
                }

                if (source == destination)
                {
                    cout << "\nYou are already at your destination!" << endl;
                    break;
                }

                cout << "\n========== ROUTE DETAILS ==========" << endl;

                cout << "Starting Place: "
                    << places[sourcePlace].name << endl;

                cout << "Starting Node Index: "
                    << source << endl;

                cout << "Destination: "
                    << places[destinationPlace].name << endl;

                cout << "Destination Node Index: "
                    << destination << endl;

                // Find route
                if (choice == 1)
                    graph.dijkstra(source, destination, false);
                else
                    graph.dijkstra(source, destination, true);

                break;
            }

            case 3:
                cout << "\nThank you for using CityRush!" << endl;
                break;

            default:
                cout << "\nInvalid choice!" << endl;
        }

    } while (choice != 3);

    // Free dynamically allocated memory
    delete[] places;
    delete[] nodes;

    return 0;
}
