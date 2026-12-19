#include "Place.h"
#include <iostream>
#include <fstream>
#include <sstream>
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

    string line;

    // Skip header
    getline(file, line);

    while (getline(file, line) && placeCount < SIZE){
        stringstream ss(line);
        string value;

        Place p;

        getline(ss, value, ',');
        p.placeID = stoi(value);

        getline(ss, p.placeName, ',');

        getline(ss, value, ',');
        p.latitude = stod(value);

        getline(ss, value, ',');
        p.longitude = stod(value);

        getline(ss, value, ',');
        p.nodeID = stoll(value);

        getline(ss, p.placeType, ',');

        getline(ss, value, ',');
        p.nearestDistance = stod(value);

        places[placeCount] = p;
        placeCount++;
    }

    file.close();

    cout << placeCount << " places loaded successfully!" << endl;

    return true;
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