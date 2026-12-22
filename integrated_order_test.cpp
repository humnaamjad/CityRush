#include "Customer.h"
#include "Place.h"
#include <iostream>
#include <cassert>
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
    assert(insertHashTable(order));
    assert(!insertHashTable(order));
    enqueue(order);
    processQueueToHeap();
    Order top;
    assert(peekMax(top) && top.orderID == order.orderID);

    cout << "\nOrder added to Queue, Max Heap and Hash Table!" << endl;

    return 0;
}