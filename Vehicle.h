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
    int* route = NULL;
    int routeLength = 0;     //for vehicle route handling
    int routePosition = 0;

    int startingNode = -1;  // stores vehicle's location before assignment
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

Vehicle* SearchVehicle(int vehicleID);

void UpdateVehicle(int vehicleID);

bool AssignVehicle(Order& order,Graph& graph,RoadNode* nodes,int totalNodes);

void dispatchOrders(Graph& graph, RoadNode* nodes, int totalNodes);

//Methods for vehicle movement and route handling
void setVehicleRoute(Vehicle* vehicle, Graph& graph, int destination); //from current location to destination node
bool moveVehicleOneStep(Vehicle* vehicle);
void moveVehicleToPickup(Vehicle* vehicle,Order& order,Graph& graph,RoadNode* nodes,int totalNodes);
void moveVehicleToDropoff(Vehicle* vehicle, Order& order, Graph& graph, RoadNode* nodes, int totalNodes);

void CompleteDelivery(Order& order,Graph& graph,RoadNode* nodes,int totalNodes);

#endif