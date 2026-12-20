
#include "Graph.h"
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
        return 0;
    }

    Graph graph(totalNodes);

    loadRoads(graph, nodes, totalNodes);

    if (!loadPlaces())
    {
        cout << "Could not load places!" << endl;
        delete[] nodes;
        return 0;
    }

    if (!loadCustomers())
    {
        cout << "Could not load customers!" << endl;
        delete[] nodes;
        return 0;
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
                cin >> vehicleID;

                cout << "Enter Driver Name: ";
                cin.ignore(10000, '\n');
                getline(cin, driverName);

                cout << "Enter Vehicle Type: ";
                getline(cin, vehicleType);

                cout << "Enter Current Graph Node Index: ";
                cin >> currentNode;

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
                cin >> newOrder.orderID;

                cout << "Enter Pickup Place ID: ";
                cin >> placeID;

                cout << "Enter Customer ID: ";
                cin >> customerID;

                cout << "Enter Order Priority: ";
                cin >> newOrder.priority;

                cout << "Enter Order Deadline: ";
                cin >> newOrder.deadline;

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

                insertHashTable(newOrder);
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

                cout << "\nOrders transferred from queue to MaxHeap.\n";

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
                cin >> orderID;

                Order* order = findOrderByID(orderID);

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
                cin >> orderID;

                Order* order = findOrderByID(orderID);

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
                cin >> orderID;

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
    int source = 2871;
    int destination = 3209;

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

    bool alternativeFound = false;

    for (int i = 0; i < pathLength - 1; i++)
    {
        int from = path[i];
        int to = path[i + 1];

        graph.blockRoad(from, to);

        double newDistance = graph.dijkstra(
            source, destination, false, false
        );

        if (newDistance < 1e18)
        {
            cout << "\nRoad successfully blocked: "
                 << from << " -> " << to << endl;

            cout << "\nAlternative route found:\n";
            graph.dijkstra(source, destination, false, true);

            graph.unblockRoad(from, to);

            alternativeFound = true;
            break;
        }

        graph.unblockRoad(from, to);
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

    delete[] nodes;

    return 0;
}
