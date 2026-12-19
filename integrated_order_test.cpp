#include "Customer.h"
#include "Place.h"
#include <iostream>
using namespace std;

int main()
{
    // Load datasets
    loadCustomers();
    loadPlaces();

    // Create a new order
    Order order;

    order.orderID = 101;
    order.priority = 2;
    order.status = "Pending";

    // Assign restaurant
    if (!assignPlaceToOrder(order, 1))
    {
        cout << "Restaurant assignment failed!" << endl;
        return 0;
    }

    // Assign customer
    if (!assignCustomerToOrder(order, 1001))
    {
        cout << "Customer assignment failed!" << endl;
        return 0;
    }

    // Display order details
    cout << "\n========== ORDER DETAILS ==========" << endl;
    cout << "Order ID: " << order.orderID << endl;
    cout << "Customer ID: " << order.customerID << endl;
    cout << "Pickup Place ID: " << order.pickupPlaceID << endl;
    cout << "Pickup Location: " << order.pickupLocation << endl;
    cout << "Dropoff Location: " << order.dropoffLocation << endl;
    cout << "Priority: " << order.priority << endl;
    cout << "Status: " << order.status << endl;

    // Insert into all three data structures
    enqueue(order);
    insertMaxHeap(order);
    insertHashTable(order);

    cout << "\nOrder added to Queue, Max Heap and Hash Table!" << endl;

    return 0;
}