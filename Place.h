#ifndef PLACE_H
#define PLACE_H

#include <string>
#include "Order.h"
using namespace std;

struct Place
{
    int placeID;
    string placeName;
    double latitude;
    double longitude;
    long long nodeID;
    string placeType;
    double nearestDistance;
};

// Place Management
bool loadPlaces();
void displayPlaces();
Place* findPlaceByID(int placeID);

// Integration with Order Management
bool assignPlaceToOrder(Order &order, int placeID);

#endif
