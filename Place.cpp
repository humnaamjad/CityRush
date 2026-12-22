#include "Place.h"
#include "Graph.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include "CsvValues.h"
#include <algorithm>
#include <stdexcept>
using namespace std;

const int SIZE = 300;

Place places[SIZE];
int placeCount = 0;

// Load places from CSV
bool loadPlaces(){
    ifstream file("places.csv");

    if (!file.is_open()){
        cout << "Could not open places.csv!" << endl;
        return false;
    }

    placeCount = 0;
    string line;

    // Skip header
    getline(file, line);

    int row = 1;
    while (getline(file, line)){
        if(placeCount >= SIZE){
            cout << "Too many places in places.csv!" << endl;
            placeCount = 0;
            return false;
        }
        row++;
        try{
            if(count(line.begin(), line.end(), ',') < 6)
                throw invalid_argument("Missing fields");
            stringstream ss(line);
            string value;

            Place p;

            getline(ss, value, ',');
            p.placeID = readInt(value);
            if(p.placeID <= 0)
                throw invalid_argument("Invalid place ID");
            for(int i = 0; i < placeCount; i++)
                if(places[i].placeID == p.placeID)
                    throw invalid_argument("Duplicate place ID");

            getline(ss, p.placeName, ',');

            getline(ss, value, ',');
            p.latitude = readNumber(value);

            getline(ss, value, ',');
            p.longitude = readNumber(value);

            getline(ss, value, ',');
            p.nodeID = readID(value);

            getline(ss, p.placeType, ',');

            getline(ss, value, ',');
            p.nearestDistance = readNumber(value);

            places[placeCount] = p;
            placeCount++;
        }catch(const exception&){
            cout << "Invalid places.csv row " << row << endl;
            placeCount = 0;
            return false;
        }
    }

    file.close();

    if(placeCount == 0){
        cout << "No places loaded!" << endl;
        return false;
    }
    cout << placeCount << " places loaded successfully!" << endl;

    return true;
}

bool validatePlaceNodes(RoadNode* nodes, int totalNodes){
    for(int i = 0; i < placeCount; i++){
        bool found = false;
        for(int j = 0; j < totalNodes; j++){
            if(nodes[j].id == places[i].nodeID){
                found = true;
                break;
            }
        }
        if(!found){
            cout << "Invalid node for place " << places[i].placeID << endl;
            return false;
        }
    }
    return placeCount > 0;
}

// Display all places
void displayPlaces(){
    for (int i = 0; i < placeCount; i++){
        cout << "\nPlace ID: " << places[i].placeID;
        cout << "\nName: " << places[i].placeName;
        cout << "\nType: " << places[i].placeType;
        cout << "\nNode ID: " << places[i].nodeID;
        cout << "\n";
    }
}

// Find place using ID
Place* findPlaceByID(int placeID){
    for (int i = 0; i < placeCount; i++){
        if (places[i].placeID == placeID){
            return &places[i];
        }
    }
    return NULL;
}

// Assign place to order
bool assignPlaceToOrder(Order &order, int placeID){
    Place* place = findPlaceByID(placeID);

    if (place == nullptr){
        cout << "Place not found!" << endl;
        return false;
    }

    if (place->placeType != "restaurant" && place->placeType != "cafe" && place->placeType != "fast_food" && place->placeType != "bakery"){
        cout << "This place is not eligible for delivery pickup!" << endl;
        return false;
    }

    order.pickupPlaceID = place->placeID;
    order.pickupLocation = place->nodeID;

    return true;
}