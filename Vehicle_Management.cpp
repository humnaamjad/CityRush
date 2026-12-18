#include "Vehicle.h"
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

        if (vehicleHead == NULL)
        {
            vehicleHead = newVehicle;
        }
        else
        {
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

bool SearchVehicle(int vehicleID)
{
    Vehicle* temp = vehicleHead;

    while (temp != NULL)
    {
        if (temp->vehicleID == vehicleID){
           cout << "Vehicle Found: " << endl;
            cout << "Vehicle ID: " << temp->vehicleID << ", Driver Name: " << temp->driverName << ", Vehicle Type: " << temp->vehicleType << ", Current Node: " << temp->currentNode << ", Status: " << (temp->isAvailable ? "Available" : "Busy") << endl;
            return true;
        }
        temp = temp->next;
    }

    cout << "Vehicle with ID " << vehicleID << " not found." << endl;
    return false;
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
void AssignVehicle(Order& order,Graph& graph,RoadNode* nodes,int totalNodes)
{
    // 1. Check whether order is already assigned
    if (order.assignedVehicleID != -1 || order.status == "Completed")
    {
        cout << "This order cannot be assigned!" << endl;
        return;
    }

    // 2. Convert pickup OSM ID to graph index
    int pickupNode = findNodeIndex(nodes,totalNodes,order.pickupLocation);

    if (pickupNode == -1)
    {
        cout << "Pickup location not found!" << endl;
        return;
    }

    Vehicle* temp = vehicleHead;
    Vehicle* nearestVehicle = NULL;

    double minimumDistance = 1e18;

    // 3. Find nearest available vehicle
    while (temp != NULL)
    {
        if (temp->isAvailable)
        {
            double distance = graph.dijkstra(temp->currentNode,pickupNode,false,false);

            if (distance < minimumDistance)
            {
                minimumDistance = distance;
                nearestVehicle = temp;
            }
        }

        temp = temp->next;
    }

    // 4. Check if a suitable vehicle exists
    if (nearestVehicle == NULL)
    {
        cout << "No available vehicle can reach this pickup location!" << endl;
        return;
    }

    // 5. Assign vehicle
    nearestVehicle->isAvailable = false;
    nearestVehicle->assignedOrderID = order.orderID;

    order.assignedVehicleID = nearestVehicle->vehicleID;
    order.status = "Assigned";

    cout << "\nVehicle assigned successfully!" << endl;
    cout << "Order ID: " << order.orderID << endl;
    cout << "Vehicle ID: " << nearestVehicle->vehicleID << endl;
    cout << "Driver: " << nearestVehicle->driverName << endl;
    cout << "Distance to pickup: " << minimumDistance << " km" << endl;
}

//Update vehicle location and make it available again
void CompleteDelivery(Order& order, RoadNode* nodes, int totalNodes)
{
    // 1. Check order status
    if (order.status != "Assigned" || order.assignedVehicleID == -1)
    {
        cout << "This order has no active vehicle assignment!" << endl;
        return;
    }

    // 2. Find assigned vehicle
    Vehicle* temp = vehicleHead;

    while (temp != NULL)
    {
        if (temp->vehicleID == order.assignedVehicleID)
            break;

        temp = temp->next;
    }

    if (temp == NULL)
    {
        cout << "Assigned vehicle not found!" << endl;
        return;
    }

    // 3. Verify vehicle is assigned to this order
    if (temp->assignedOrderID != order.orderID)
    {
        cout << "Vehicle assignment does not match this order!" << endl;
        return;
    }

    // 4. Convert dropoff OSM ID to graph index
    int destinationNode = findNodeIndex(nodes,totalNodes,order.dropoffLocation);

    if (destinationNode == -1)
    {
        cout << "Drop-off location not found!" << endl;
        return;
    }

    // 5. Update vehicle location
    temp->currentNode = destinationNode;

    // 6. Make vehicle available again
    temp->isAvailable = true;
    temp->assignedOrderID = -1;

    // 7. Update order
    order.status = "Completed";
    order.assignedVehicleID = -1;

    cout << "\nDelivery completed successfully!" << endl;
    cout << "Order ID: " << order.orderID << endl;
    cout << "Vehicle ID: " << temp->vehicleID << endl;
    cout << "New vehicle location: " << destinationNode << endl;
    cout << "Vehicle is now available!" << endl;
}
