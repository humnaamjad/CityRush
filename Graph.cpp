//Graph + Dijkstra + Data Loader
#include "Graph.h"
#include <fstream>
#include <sstream>
#include "CsvValues.h"
#include <algorithm>
#include <stdexcept>
#include <cmath>
using namespace std;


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
    int row = 1;

    while (getline(input, line) && index < count)
    {
        row++;
        if (line.empty())
        continue;

        try{
            if(std::count(line.begin(), line.end(), ',') < 2)
                throw invalid_argument("Missing fields");
            stringstream ss(line);

            string id, lat, lon;

            getline(ss, id, ',');
            getline(ss, lat, ',');
            getline(ss, lon, ',');

            nodes[index].id = readID(id);
            nodes[index].latitude = readNumber(lat);
            nodes[index].longitude = readNumber(lon);
            if(nodes[index].id <= 0)
                throw invalid_argument("Invalid node ID");
            for(int i = 0; i < index; i++)
                if(nodes[i].id == nodes[index].id)
                    throw invalid_argument("Duplicate node ID");

            index++;
        }catch(const exception&){
            cout << "Invalid nodes.csv row " << row << endl;
            delete[] nodes;
            nodes = NULL;
            return 0;
        }
    }

    input.close();

    cout << "Total nodes loaded: " << index << endl;

    return index;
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

bool loadRoads(Graph& graph, RoadNode* nodes, int totalNodes)
{
    ifstream file("roads.csv");

    if (!file.is_open())
    {
        cout << "Error opening roads.csv!" << endl;
        return false;
    }

    string line;

    // Skip CSV header
    getline(file, line);

    int roadCount = 0;
    while(getline(file, line))
        if(!line.empty()) roadCount++;
    file.clear();
    file.seekg(0);
    getline(file, line);
    long long* roadIDs = new long long[roadCount];
    int roadsLoaded = 0;
    int row = 1;

    while (getline(file, line))
    {
        row++;
        if (line.empty())
            continue;

        try{
            if(count(line.begin(), line.end(), ',') < 5)
                throw invalid_argument("Missing fields");
            stringstream ss(line);

            string roadID, from, to, distance, travelTime, roadType;

            getline(ss, roadID, ',');
            getline(ss, from, ',');
            getline(ss, to, ',');
            getline(ss, distance, ',');
            getline(ss, travelTime, ',');
            getline(ss, roadType, ',');

            // Convert CSV values into correct data types
            long long id = readID(roadID);
            if(id <= 0)
                throw invalid_argument("Invalid road ID");
            for(int i = 0; i < roadsLoaded; i++)
                if(roadIDs[i] == id)
                    throw invalid_argument("Duplicate road ID");
            long long fromID = readID(from);
            long long toID = readID(to);

            double dist = readNumber(distance);
            double time = readNumber(travelTime);
            if(!isfinite(dist) || !isfinite(time) || dist <= 0 || time <= 0)
                throw invalid_argument("Invalid road weights");

            // Find array indexes
            int u = findNodeIndex(nodes, totalNodes, fromID);
            int v = findNodeIndex(nodes, totalNodes, toID);

            // Add road to graph
            if (u != -1 && v != -1)
            {
                graph.addDirectedEdge(u, v, dist, time);
                roadIDs[roadsLoaded++] = id;
            }else{
                cout << "Invalid road endpoint at roads.csv row " << row << endl;
                delete[] roadIDs;
                return false;
            }
        }catch(const exception&){
            cout << "Invalid roads.csv row " << row << endl;
            delete[] roadIDs;
            return false;
        }
    }

    file.close();

    delete[] roadIDs;
    cout << "\nTotal roads loaded: " << roadsLoaded << endl;
    if(roadsLoaded == 0){
        cout << "No usable roads found in roads.csv!" << endl;
        return false;
    }
    return true;
}


/*int main()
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
}*/
