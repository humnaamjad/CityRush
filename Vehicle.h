#ifndef VEHICLE_H
#define VEHICLE_H

#include "Graph.h"
#include "Order.h"
#include <string>
using namespace std;

struct Vehicle //singly LL
{
    int vehicleID;
    string driverName;
    string vehicleType;

    int currentNode; //for storing graph index of the vehicle's current location
    bool isAvailable = true; //for delivery

    int assignedOrderID = -1;

    Vehicle* next = NULL;
    
};

//declaration of head pointer
extern Vehicle* vehicleHead; 

//ALL METHOD DECLARATIONS
void AddVehicle(
    int vehicleID,
    string driverName,
    string vehicleType,
    int currentNode
);

void DisplayVehicles();

bool SearchVehicle(int vehicleID);

void UpdateVehicle(int vehicleID);

void AssignVehicle(
    Order& order,
    Graph& graph,
    RoadNode* nodes,
    int totalNodes
);

void CompleteDelivery(
    Order& order,
    RoadNode* nodes,
    int totalNodes
);

#endif