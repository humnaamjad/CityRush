#include "Vehicle.h"
#include "DeliveryHistory.h"
#include <iostream>
#include <string>
using namespace std;

Vehicle* vehicleHead = NULL;

void AddVehicle(int vehicleID, string driverName, string vehicleType, int currentNode) //insert at start
{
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
bool AssignVehicle(Order& order,Graph& graph,RoadNode* nodes,int totalNodes)
{
    // 1. Check whether order is already assigned
    if (order.assignedVehicleID != -1 || order.status != WAITING)
    {
        cout << "This order cannot be assigned!" << endl;
        return false;
    }

    // 2. Convert pickup OSM ID to graph index
    int pickupNode = findNodeIndex(nodes,totalNodes,order.pickupLocation);

    if (pickupNode == -1)
    {
        cout << "Pickup location not found!" << endl;
        return false;
    }

    Vehicle* temp = vehicleHead;
    Vehicle* nearestVehicle = NULL;

    double minimumDistance = 1e18;

    // 3. Find nearest available vehicle
    while (temp != NULL)
    {
        if (temp->isAvailable){
            double distance = graph.dijkstra(temp->currentNode,pickupNode,false,false);

            if (distance < minimumDistance){
                minimumDistance = distance;
                nearestVehicle = temp;
            }
        }

        temp = temp->next;
    }

    // 4. Check if a suitable vehicle exists
    if (nearestVehicle == NULL || minimumDistance >= 1e18)
    {
        cout << "No available vehicle can reach this pickup location!" << endl;
        return false;
    }

    // 5. Assign vehicle
    if(!assignVehicleToOrder(order.orderID, nearestVehicle->vehicleID)){
        return false;
    }

    nearestVehicle->startingNode = nearestVehicle->currentNode;
    nearestVehicle->isAvailable = false;
    nearestVehicle->assignedOrderID = order.orderID;

    cout << "\nVehicle assigned successfully!" << endl;
    cout << "Order ID: " << order.orderID << endl;
    cout << "Vehicle ID: " << nearestVehicle->vehicleID << endl;
    cout << "Driver: " << nearestVehicle->driverName << endl;
    cout << "Distance to pickup: " << minimumDistance << " km" << endl;
    return true;
}

void dispatchOrders(Graph& graph, RoadNode* nodes, int totalNodes)
{
    Order topOrder;

    if(!peekMax(topOrder))
    {
        cout << "No orders waiting for assignment!" << endl;
        return;
    }

    if(AssignVehicle(topOrder, graph, nodes, totalNodes))
    {
        Order removedOrder;
        removeMaxHeap(removedOrder);

        cout << "Order " << removedOrder.orderID
             << " dispatched successfully!" << endl;
    }
    else
    {
        cout << "Could not dispatch the highest-priority order." << endl;
    }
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
bool moveVehicleOneStep(Vehicle* vehicle){
    if (vehicle == NULL || vehicle->route == NULL)
    {
        return false;
    }

    // Check whether the vehicle has reached the end
    if (vehicle->routePosition >= vehicle->routeLength - 1)
    {
        return false;
    }

    // Move to the next node
    vehicle->routePosition++;

    vehicle->currentNode = vehicle->route[vehicle->routePosition];

    cout << "Vehicle " << vehicle->vehicleID
         << " moved to node " << vehicle->currentNode << endl;

    return true;
}

void moveVehicleToPickup(Vehicle* vehicle,Order& order,Graph& graph,RoadNode* nodes,int totalNodes){
    if (vehicle == NULL || order.status != ASSIGNED ||vehicle->assignedOrderID != order.orderID ||order.assignedVehicleID != vehicle->vehicleID){
        cout << "Invalid vehicle or order!" << endl;
        return;
    }

    // Convert pickup OSM ID into graph index
    int pickupNode = findNodeIndex(nodes,totalNodes,order.pickupLocation);

    if (pickupNode == -1){
        cout << "Pickup location not found!" << endl;
        return;
    }

    // Generate route to pickup
    setVehicleRoute(vehicle, graph, pickupNode);

    if (vehicle->route == NULL)
        return;

    cout << "\nVehicle is moving towards pickup location..." << endl;

    // Move until pickup is reached
    while (vehicle->currentNode != pickupNode){
        if (!moveVehicleOneStep(vehicle))
        {
            cout << "Vehicle could not reach pickup location!" << endl;
            return;
        }
    }

    // Update order status

    updateOrderStatus(order.orderID, PICKED_UP);
    order.status = PICKED_UP;

    cout << "\nPickup location reached!" << endl;
    cout << "Order ID: " << order.orderID << endl;
}

void moveVehicleToDropoff(Vehicle* vehicle, Order& order, Graph& graph,RoadNode* nodes, int totalNodes){
    if (vehicle == NULL)
    {
        cout << "Vehicle not found.\n";
        return;
    }

    if (order.status != PICKED_UP ||vehicle->assignedOrderID != order.orderID ||order.assignedVehicleID != vehicle->vehicleID){
        cout << "Order has not been picked up yet.\n";
        return;
    }

    int dropoffNode = findNodeIndex(nodes, totalNodes, order.dropoffLocation);

    if (dropoffNode == -1)
    {
        cout << "Drop-off location not found.\n";
        return;
    }

    // Calculate route from current location to drop-off
    setVehicleRoute(vehicle, graph, dropoffNode);

    if (vehicle->route == NULL)
        return;

    // Move vehicle towards drop-off
    while (vehicle->currentNode != dropoffNode)
    {
        if (!moveVehicleOneStep(vehicle))
            return;
    }

    cout << "Vehicle reached the drop-off location.\n";

    CompleteDelivery(order, graph, nodes, totalNodes);
}

//Update vehicle location and make it available again
// Update vehicle location, calculate distance and complete delivery
void CompleteDelivery(Order& order, Graph& graph, RoadNode* nodes, int totalNodes)
{
    // 1. Check order status
    if (order.status != PICKED_UP || order.assignedVehicleID == -1){
        cout << "This order has no active vehicle assignment!" << endl;
        return;
    }

    // 2. Find assigned vehicle
    Vehicle* temp = vehicleHead;

    while (temp != NULL){
        if (temp->vehicleID == order.assignedVehicleID)
            break;

        temp = temp->next;
    }

    if (temp == NULL){
        cout << "Assigned vehicle not found!" << endl;
        return;
    }

    // 3. Verify vehicle assignment
    if (temp->assignedOrderID != order.orderID)
    {
        cout << "Vehicle assignment does not match this order!" << endl;
        return;
    }

    // 4. Convert pickup and drop-off OSM IDs to graph indexes
    int pickupNode = findNodeIndex(nodes, totalNodes, order.pickupLocation);
    int destinationNode = findNodeIndex(nodes, totalNodes, order.dropoffLocation);

    if (pickupNode == -1 || destinationNode == -1)
    {
        cout << "Pickup or drop-off location not found!" << endl;
        return;
    }

    // 5. Verify vehicle has reached the drop-off location
    if (temp->currentNode != destinationNode)
    {
        cout << "Vehicle has not reached the drop-off location yet!" << endl;
        return;
    }

    // 6. Check whether history already exists
    if (searchHistory(order.orderID) != NULL)
    {
        cout << "This order already exists in delivery history!" << endl;
        return;
    }

    // 7. Calculate distance from original vehicle location to pickup
    double distanceToPickup = graph.dijkstra(temp->startingNode, pickupNode, false, false);

    // 8. Calculate distance from pickup to drop-off
    double deliveryDistance = graph.dijkstra(pickupNode, destinationNode, false, false);

    // 9. Check whether both routes exist
    if (distanceToPickup >= 1e18 || deliveryDistance >= 1e18)
    {
        cout << "No valid delivery route exists!" << endl;
        return;
    }

    // 10. Calculate total distance
    double totalDistance = distanceToPickup + deliveryDistance;

    // Save vehicle ID before resetting assignment
    int completedVehicleID = temp->vehicleID;

    // 11. Add delivery history first
    bool added = addHistory(order.orderID, completedVehicleID, totalDistance, "Completed" );

    if (!added){
        cout << "Failed to save delivery history!" << endl;
        return;
    }

    // 12. Make vehicle available again
    temp->isAvailable = true;
    temp->assignedOrderID = -1;
    temp->startingNode = -1;

    // 13. Update order status
    order.status = COMPLETED;
    order.assignedVehicleID = -1;

    updateOrderCopies(order);

        cout << "\nDelivery completed successfully!" << endl;
        cout << "Order ID: " << order.orderID << endl;
        cout << "Vehicle ID: " << completedVehicleID << endl;
        cout << "Total Distance: " << totalDistance << " km" << endl;
        cout << "New vehicle location: " << temp->currentNode << endl;
        cout << "Vehicle is now available!" << endl;
}
