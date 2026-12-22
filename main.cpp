
#include "Graph.h"
#include "RoadBlockStack.h"
#include "Order.h"
#include "Vehicle.h"
#include "Place.h"
#include "Customer.h"
#include "DeliveryHistory.h"

#include <iostream>
#include <string>
using namespace std;

int main()
{
    // =====================================
    // 1. LOAD CITY DATA
    // =====================================

    RoadNode* nodes = NULL;

    int totalNodes = loadNodes(nodes);

    if (totalNodes == 0)
    {
        cout << "Could not load road nodes!" << endl;
        delete[] nodes;
        return 1;
    }

    Graph graph(totalNodes);

    if(!loadRoads(graph, nodes, totalNodes)){
        cout << "Could not load road network!" << endl;
        delete[] nodes;
        return 1;
    }

    if (!loadPlaces() || !validatePlaceNodes(nodes, totalNodes))
    {
        cout << "Could not load places!" << endl;
        delete[] nodes;
        return 1;
    }

    if (!loadCustomers() || !validateCustomerNodes(nodes, totalNodes))
    {
        cout << "Could not load customers!" << endl;
        delete[] nodes;
        return 1;
    }

    cout << "\nCityRush data loaded successfully!\n";

    // =====================================
    // 2. MAIN MENU
    // =====================================

    int choice;

    do
    {
        cout << "\n========== CITYRUSH ==========\n";
        cout << "1. Add Vehicle\n";
        cout << "2. Display Vehicles\n";
        cout << "3. Create Order\n";
        cout << "4. Display Orders\n";
        cout << "5. Process Orders into MaxHeap\n";
        cout << "6. Dispatch Highest Priority Order\n";
        cout << "7. Display Order Hash Table\n";
        cout << "8. Display Places\n";
        cout << "9. Display Customers\n";
        cout << "10. Move Vehicle to Pickup\n";
        cout << "11. Move Vehicle to Customer\n";
        cout << "12. Display Delivery History\n";
        cout << "14. Test Road Blocking\n";
        cout << "15. Exit\n";

        cout << "\nEnter choice: ";

        if (!(cin >> choice))
        {
            if(cin.eof()) break;
            cout << "Invalid input! Enter a number.\n";
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        switch (choice)
        {
            // =====================================
            // ADD VEHICLE
            // =====================================

            case 1:
            {
                int vehicleID;
                int currentNode;
                string driverName, vehicleType;

                cout << "\nEnter Vehicle ID: ";
                if(!(cin >> vehicleID)){
                    cout << "Invalid vehicle ID!\n";
                    if(!cin.eof()){ cin.clear(); cin.ignore(10000, '\n'); }
                    break;
                }

                cout << "Enter Driver Name: ";
                cin.ignore(10000, '\n');
                getline(cin, driverName);

                cout << "Enter Vehicle Type: ";
                getline(cin, vehicleType);

                cout << "Enter Current Graph Node Index: ";
                if(!(cin >> currentNode)){
                    cout << "Invalid node index!\n";
                    if(!cin.eof()){ cin.clear(); cin.ignore(10000, '\n'); }
                    break;
                }

                if (currentNode < 0 || currentNode >= totalNodes)
                {
                    cout << "Invalid graph node index!\n";
                    break;
                }

                AddVehicle(vehicleID, driverName, vehicleType, currentNode);

                break;
            }

            // =====================================
            // DISPLAY VEHICLES
            // =====================================

            case 2:
            {
                DisplayVehicles();
                break;
            }

            // =====================================
            // CREATE ORDER
            // =====================================

            case 3:
            {
                Order newOrder;

                int placeID, customerID;

                cout << "\nEnter Order ID: ";
                if(!(cin >> newOrder.orderID) || newOrder.orderID <= 0){
                    cout << "Invalid order ID!\n";
                    if(cin.eof()) break;
                    cin.clear();
                    cin.ignore(10000, '\n');
                    break;
                }

                cout << "Enter Pickup Place ID: ";
                if(!(cin >> placeID)){
                    cout << "Invalid place ID!\n";
                    if(cin.eof()) break;
                    cin.clear();
                    cin.ignore(10000, '\n');
                    break;
                }

                cout << "Enter Customer ID: ";
                if(!(cin >> customerID)){
                    cout << "Invalid customer ID!\n";
                    if(cin.eof()) break;
                    cin.clear();
                    cin.ignore(10000, '\n');
                    break;
                }

                cout << "Enter Order Priority: ";
                if(!(cin >> newOrder.priority)){
                    cout << "Invalid priority!\n";
                    if(cin.eof()) break;
                    cin.clear();
                    cin.ignore(10000, '\n');
                    break;
                }

                cout << "Enter Order Deadline: ";
                if(!(cin >> newOrder.deadline)){
                    cout << "Invalid deadline!\n";
                    if(cin.eof()) break;
                    cin.clear();
                    cin.ignore(10000, '\n');
                    break;
                }

                newOrder.status = WAITING;
                newOrder.assignedVehicleID = -1;

                if (!assignPlaceToOrder(newOrder, placeID))
                {
                    cout << "Invalid pickup place!\n";
                    break;
                }

                if (!assignCustomerToOrder(newOrder, customerID))
                {
                    cout << "Invalid customer!\n";
                    break;
                }

                if (isFull())
                {
                    cout << "Order queue is full!\n";
                    break;
                }

                if(!insertHashTable(newOrder))
                    break;
                enqueue(newOrder);

                cout << "\nOrder created successfully!\n";
                cout << "Order ID: " << newOrder.orderID << endl;
                cout << "Pickup Place ID: " << newOrder.pickupPlaceID << endl;
                cout << "Customer ID: " << newOrder.customerID << endl;

                break;
            }

            // =====================================
            // DISPLAY ORDERS
            // =====================================

            case 4:
            {
                displayOrders();
                break;
            }

            // =====================================
            // PROCESS QUEUE INTO MAXHEAP
            // =====================================

            case 5:
            {
                processQueueToHeap();
                break;
            }

            // =====================================
            // DISPATCH ORDER
            // =====================================

            case 6:
            {
                dispatchOrders(graph, nodes, totalNodes);
                break;
            }

            // =====================================
            // DISPLAY HASH TABLE
            // =====================================

            case 7:
            {
                displayHashTable();
                break;
            }

            // =====================================
            // DISPLAY PLACES
            // =====================================

            case 8:
            {
                displayPlaces();
                break;
            }

            // =====================================
            // DISPLAY CUSTOMERS
            // =====================================

            case 9:
            {
                displayCustomers();
                break;
            }

            // =====================================
            // MOVE VEHICLE TO PICKUP
            // =====================================

            case 10:
            {
                int orderID;

                cout << "\nEnter Order ID: ";
                if(!(cin >> orderID)){
                    cout << "Invalid order ID!\n";
                    if(!cin.eof()){ cin.clear(); cin.ignore(10000, '\n'); }
                    break;
                }

                const Order* order = findOrderByID(orderID);

                if (order == NULL)
                {
                    cout << "Order not found!\n";
                    break;
                }

                Vehicle* vehicle = SearchVehicle(order->assignedVehicleID);

                if (vehicle == NULL)
                {
                    cout << "Assigned vehicle not found!\n";
                    break;
                }

                moveVehicleToPickup(vehicle, *order, graph, nodes, totalNodes);

                break;
            }

            // =====================================
            // MOVE VEHICLE TO CUSTOMER
            // =====================================

            case 11:
            {
                int orderID;

                cout << "\nEnter Order ID: ";
                if(!(cin >> orderID)){
                    cout << "Invalid order ID!\n";
                    if(!cin.eof()){ cin.clear(); cin.ignore(10000, '\n'); }
                    break;
                }

                const Order* order = findOrderByID(orderID);

                if (order == NULL)
                {
                    cout << "Order not found!\n";
                    break;
                }

                Vehicle* vehicle = SearchVehicle(order->assignedVehicleID);

                if (vehicle == NULL)
                {
                    cout << "Assigned vehicle not found!\n";
                    break;
                }

                moveVehicleToDropoff(vehicle, *order, graph, nodes, totalNodes);

                break;
            }

            // =====================================
            // DISPLAY DELIVERY HISTORY
            // =====================================

            case 12:
            {
                cout << "\n========== DELIVERY HISTORY TEST ==========\n";

                displayHistory();
                displayHistoryReverse();

                cout << "\nTotal Completed Deliveries: "
                     << countDeliveries() << endl;

                int orderID;

                cout << "\nEnter Order ID to search: ";
                if(!(cin >> orderID)){
                    cout << "Invalid order ID!\n";
                    if(!cin.eof()){ cin.clear(); cin.ignore(10000, '\n'); }
                    break;
                }

                DeliveryRecord* record = searchHistory(orderID);

                if (record != NULL)
                {
                    cout << "\nDelivery Record Found!\n";
                    cout << "Order ID: " << record->orderID << endl;
                    cout << "Vehicle ID: " << record->vehicleID << endl;
                    cout << "Distance: " << record->distanceTravelled << " km" << endl;
                    cout << "Result: " << record->result << endl;
                }
                else
                {
                    cout << "Delivery record not found!\n";
                }

                break;
            }

            // =====================================
            // TEST ROAD BLOCKING
            // =====================================

            case 14:
{
    int source = findNodeIndex(nodes, totalNodes, 224568781LL);
    int destination = findNodeIndex(nodes, totalNodes, 253164233LL);
    if(source == -1 || destination == -1){
        cout << "Road test nodes not found!" << endl;
        break;
    }

    cout << "\n========== ROAD BLOCKING TEST ==========\n";

    cout << "\nOriginal route:\n";
    graph.dijkstra(source, destination, false, true);

    int pathLength = 0;

    int* path = graph.getShortestPath(source, destination, pathLength);

    if (path == NULL)
    {
        cout << "\nCould not find original route!\n";
        break;
    }

    RoadBlockStack stack;
    bool alternativeFound = false;

    for (int i = 0; i < pathLength - 1; i++)
    {
        int from = path[i];
        int to = path[i + 1];

        if(!stack.closeRoad(graph, from, to))
            continue;

        double newDistance = graph.dijkstra(
            source, destination, false, false
        );

        if (newDistance < 1e18)
        {
            cout << "\nRoad successfully blocked: "
                 << from << " -> " << to << endl;

            cout << "\nAlternative route found:\n";
            graph.dijkstra(source, destination, false, true);

            stack.undoRoad(graph);

            alternativeFound = true;
            break;
        }

        stack.undoRoad(graph);
    }

    if (!alternativeFound)
    {
        cout << "\nNo alternative route found for the roads tested.\n";
    }

    delete[] path;

    cout << "\nRoad blocking test completed!\n";

    break;
}

            // =====================================
            // EXIT
            // =====================================

            case 15:
            {
                cout << "\nThank you for using CityRush!\n";
                break;
            }

            default:
            {
                cout << "Invalid choice!\n";
            }
        }

    } while (choice != 15);

    // =====================================
    // 3. FREE DYNAMIC MEMORY
    // =====================================

    clearVehicles();
    delete[] nodes;

    return 0;
}
