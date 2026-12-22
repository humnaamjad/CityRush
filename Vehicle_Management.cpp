#include "Vehicle.h"
#include "OrderInternal.h"
#include "DeliveryHistory.h"
#include <iostream>
#include <string>
using namespace std;

Vehicle* vehicleHead = NULL;

void AddVehicle(int vehicleID, string driverName, string vehicleType, int currentNode) //insert at start
{
    if(vehicleID <= 0){
        cout << "Vehicle ID must be positive!" << endl;
        return;
    }
    if(!SearchVehicle(vehicleID)) //check if vehicle doesnt already exist
    {
        cout << "Adding Vehicle with ID: " << vehicleID << endl;
        Vehicle* newVehicle = new Vehicle;
        newVehicle->vehicleID = vehicleID;
        newVehicle->driverName = driverName;
        newVehicle->vehicleType = vehicleType;
        newVehicle->currentNode = currentNode;

        if (vehicleHead == NULL){
            vehicleHead = newVehicle;
        }
        else{
            newVehicle->next = vehicleHead;
            vehicleHead = newVehicle;
        }
    }
    else
    {
        cout << "Vehicle with ID " << vehicleID << " already exists. Cannot add duplicate." << endl;
        return;
    }
}

bool RemoveVehicle(int vehicleID){
    Vehicle* temp = vehicleHead;
    Vehicle* previous = NULL;
    while(temp != NULL && temp->vehicleID != vehicleID){
        previous = temp;
        temp = temp->next;
    }
    if(temp == NULL || !temp->isAvailable)
        return false;
    if(previous == NULL)
        vehicleHead = temp->next;
    else
        previous->next = temp->next;
    delete[] temp->route;
    delete temp;
    return true;
}

void clearVehicles(){
    while(vehicleHead != NULL){
        Vehicle* temp = vehicleHead;
        vehicleHead = temp->next;
        delete[] temp->route;
        delete temp;
    }
}

void DisplayVehicles()
{
    Vehicle* temp = vehicleHead;

    if (temp == NULL)
    {
        cout << "No vehicles available." << endl;
        return;
    }

    cout << "Vehicle List:" << endl;
    while (temp != NULL)
    {
        cout << "Vehicle ID: " << temp->vehicleID << ", Driver Name: " << temp->driverName << ", Vehicle Type: " << temp->vehicleType << ", Current Node: " << temp->currentNode << ", Status: " << (temp->isAvailable ? "Available" : "Busy") << endl;
        temp = temp->next;
    }
}

Vehicle* SearchVehicle(int vehicleID)
{
    Vehicle* temp = vehicleHead;

    while(temp != NULL)
    {
        if(temp->vehicleID == vehicleID)
            return temp;

        temp = temp->next;
    }

    return NULL;
}

void UpdateVehicle(int vehicleID) //Upadating vehicle details (driver and type)
{
    Vehicle* temp = vehicleHead;

    while (temp != NULL)
    {
        if (temp->vehicleID == vehicleID)
        {
            cout << "Vehicle found!" << endl;
            cout << "Enter new driver name: ";
            getline(cin >> ws, temp->driverName);
            cout << "Enter new vehicle type: ";
            getline(cin >> ws, temp->vehicleType);

            cout << "Vehicle updated successfully!" << endl;
            return;
        }

        temp = temp->next;
    }

    cout << "Vehicle not found!" << endl;
}

//Automatically assign the nearest available vehicle to the restaurant or pickup location.
bool AssignVehicle(const Order& order, Graph& graph, RoadNode* nodes, int totalNodes)
{
    Order* stored = findStoredOrder(order.orderID);
    if(stored == NULL || stored->status != WAITING || stored->assignedVehicleID != -1){
        cout << "This order cannot be assigned!" << endl;
        return false;
    }
    int pickupNode = findNodeIndex(nodes, totalNodes, stored->pickupLocation);
    int dropoffNode = findNodeIndex(nodes, totalNodes, stored->dropoffLocation);
    if(pickupNode == -1 || dropoffNode == -1 ||
       graph.dijkstra(pickupNode, dropoffNode, false, false) >= 1e18){
        cout << "Pickup cannot reach the customer. Order remains waiting!" << endl;
        return false;
    }

    Vehicle* temp = vehicleHead;
    Vehicle* nearestVehicle = NULL;
    double minimumDistance = 1e18;
    bool availableVehicle = false;
    while(temp != NULL){
        if(temp->isAvailable){
            availableVehicle = true;
            double distance = graph.dijkstra(temp->currentNode, pickupNode, false, false);
            if(distance < minimumDistance){
                minimumDistance = distance;
                nearestVehicle = temp;
            }
        }
        temp = temp->next;
    }
    if(nearestVehicle == NULL){
        if(!availableVehicle)
            cout << "No vehicle currently available. Order remains waiting!" << endl;
        else
            cout << "Available vehicles cannot reach this pickup. Order remains waiting!" << endl;
        return false;
    }

    removePendingOrder(stored->orderID);
    stored->assignedVehicleID = nearestVehicle->vehicleID;
    stored->status = ASSIGNED;
    nearestVehicle->distanceTravelled = 0;
    nearestVehicle->startingNode = nearestVehicle->currentNode;
    nearestVehicle->isAvailable = false;
    nearestVehicle->assignedOrderID = stored->orderID;
    syncOrderCopies(stored->orderID);
    cout << "Vehicle " << nearestVehicle->vehicleID << " assigned to Order " << stored->orderID << "." << endl;
    cout << "Distance to pickup: " << minimumDistance << " km" << endl;
    return true;
}

void dispatchOrders(Graph& graph, RoadNode* nodes, int totalNodes)
{
    Order pending[ORDER_HEAP_CAPACITY + ORDER_QUEUE_CAPACITY];
    bool tried[ORDER_HEAP_CAPACITY + ORDER_QUEUE_CAPACITY] = {false};
    int count = 0;
    while(!isHeapEmpty()){
        removeMaxHeap(pending[count++]);
    }
    int heapCount = count;
    while(!isEmpty()){
        dequeue(pending[count++]);
    }

    int assigned = -1;
    while(true){
        int best = -1;
        for(int i = 0; i < count; i++){
            if(!tried[i] && (best == -1 || hasHigherPriority(pending[i], pending[best])))
                best = i;
        }
        if(best == -1)
            break;
        tried[best] = true;
        if(AssignVehicle(pending[best], graph, nodes, totalNodes)){
            assigned = best;
            cout << "Order " << pending[best].orderID << " dispatched successfully!" << endl;
            break;
        }
        cout << "Order " << pending[best].orderID << " deferred for now." << endl;
    }

    // Keep deferred orders in their original structures and queue order.
    for(int i = 0; i < heapCount; i++)
        if(i != assigned)
            insertMaxHeap(pending[i]);
    for(int i = heapCount; i < count; i++)
        if(i != assigned)
            enqueue(pending[i]);
    if(assigned == -1)
        cout << "No orders could be dispatched. Deferred orders remain waiting." << endl;
}

//VEHICLE MOVEMENT AND ROUTE HANDLING METHODS

// HELPER METHOD to find route from current vehicle location to destination node
void setVehicleRoute(Vehicle* vehicle, Graph& graph, int destination){

    if (vehicle == NULL)
    return;
    
    // Free previous route, if any
    delete[] vehicle->route;

    //call to method in graph.h to get shortest route from current location to destination
    vehicle->route = graph.getShortestPath(vehicle->currentNode,destination,vehicle->routeLength);

    vehicle->routePosition = 0;

    if (vehicle->route == NULL)
    {
        cout << "No route available for this vehicle!" << endl;
    }
}

//HELPER METHOD to move vehicle one step along its route
bool moveVehicleOneStep(Vehicle* vehicle, Graph& graph){
    if (vehicle == NULL || vehicle->route == NULL)
    {
        return false;
    }

    // Check whether the vehicle has reached the end
    if (vehicle->routePosition >= vehicle->routeLength - 1)
    {
        return false;
    }

    double distance = graph.getRoadDistance(vehicle->currentNode, vehicle->route[vehicle->routePosition + 1]);
    if(distance < 0){
        cout << "Route connection is closed!" << endl;
        return false;
    }
    vehicle->distanceTravelled += distance;
    // Move to the next node
    vehicle->routePosition++;

    vehicle->currentNode = vehicle->route[vehicle->routePosition];

    cout << "Vehicle " << vehicle->vehicleID
         << " moved to node " << vehicle->currentNode << endl;

    return true;
}

void moveVehicleToPickup(Vehicle* vehicle, const Order& request, Graph& graph, RoadNode* nodes, int totalNodes)
{
    Order* order = findStoredOrder(request.orderID);
    if(order == NULL || vehicle == NULL || SearchVehicle(vehicle->vehicleID) != vehicle ||
       vehicle->isAvailable || order->status != ASSIGNED ||
       vehicle->assignedOrderID != order->orderID || order->assignedVehicleID != vehicle->vehicleID){
        cout << "Invalid vehicle or order!" << endl;
        return;
    }
    int pickupNode = findNodeIndex(nodes, totalNodes, order->pickupLocation);
    if(pickupNode == -1){
        cout << "Pickup location not found!" << endl;
        return;
    }
    setVehicleRoute(vehicle, graph, pickupNode);
    if(vehicle->route == NULL)
        return;
    while(vehicle->currentNode != pickupNode){
        if(!moveVehicleOneStep(vehicle, graph))
            return;
    }
    order->status = PICKED_UP;
    syncOrderCopies(order->orderID);
    cout << "Pickup location reached! Order ID: " << order->orderID << endl;
}

void moveVehicleToDropoff(Vehicle* vehicle, const Order& request, Graph& graph, RoadNode* nodes, int totalNodes)
{
    Order* order = findStoredOrder(request.orderID);
    if(order == NULL || vehicle == NULL || SearchVehicle(vehicle->vehicleID) != vehicle ||
       vehicle->isAvailable || order->status != PICKED_UP ||
       vehicle->assignedOrderID != order->orderID || order->assignedVehicleID != vehicle->vehicleID){
        cout << "Invalid vehicle or order!" << endl;
        return;
    }
    int dropoffNode = findNodeIndex(nodes, totalNodes, order->dropoffLocation);
    if(dropoffNode == -1){
        cout << "Drop-off location not found!" << endl;
        return;
    }
    setVehicleRoute(vehicle, graph, dropoffNode);
    if(vehicle->route == NULL)
        return;
    while(vehicle->currentNode != dropoffNode){
        if(!moveVehicleOneStep(vehicle, graph))
            return;
    }
    CompleteDelivery(*order, graph, nodes, totalNodes);
}

// Update vehicle location and make it available again
void CompleteDelivery(const Order& request, Graph& graph, RoadNode* nodes, int totalNodes)
{
    Order* order = findStoredOrder(request.orderID);
    if(order == NULL || order->status != PICKED_UP || order->assignedVehicleID == -1){
        cout << "This order has no active pickup!" << endl;
        return;
    }
    Vehicle* vehicle = SearchVehicle(order->assignedVehicleID);
    if(vehicle == NULL || vehicle->isAvailable || vehicle->assignedOrderID != order->orderID){
        cout << "Vehicle assignment does not match this order!" << endl;
        return;
    }
    int destination = findNodeIndex(nodes, totalNodes, order->dropoffLocation);
    if(destination == -1 || vehicle->currentNode != destination){
        cout << "Vehicle has not reached the drop-off location!" << endl;
        return;
    }
    int orderID = order->orderID;
    if(hasPendingOrder(orderID) || searchHistory(orderID) != NULL){
        cout << "Order cannot be completed!" << endl;
        return;
    }
    double distance = vehicle->distanceTravelled;
    int vehicleID = vehicle->vehicleID;
    if(!addHistory(orderID, vehicleID, distance, "Completed"))
        return;

    order->status = COMPLETED;
    order->assignedVehicleID = -1;
    deleteHashTable(orderID);
    vehicle->isAvailable = true;
    vehicle->assignedOrderID = -1;
    vehicle->startingNode = -1;
    delete[] vehicle->route;
    vehicle->route = NULL;
    vehicle->routeLength = 0;
    vehicle->routePosition = 0;

    cout << "Delivery completed successfully!" << endl;
    cout << "Order ID: " << orderID << endl;
    cout << "Vehicle ID: " << vehicleID << endl;
    cout << "Total Distance: " << distance << " km" << endl;
}
