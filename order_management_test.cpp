#include "Order.h"
#include <iostream>
using namespace std;

int main(){

    Order o1;
    o1.orderID = 101;
    o1.pickupLocation = 100;
    o1.dropoffLocation = 200;
    o1.priority = 1;
    o1.deadline = 50;
    o1.weight = 2;
    o1.status = WAITING;

    Order o2;
    o2.orderID = 312;
    o2.pickupLocation = 300;
    o2.dropoffLocation = 400;
    o2.priority = 3;
    o2.deadline = 40;
    o2.weight = 3;
    o2.status = WAITING;

    Order o3;
    o3.orderID = 523;
    o3.pickupLocation = 500;
    o3.dropoffLocation = 600;
    o3.priority = 2;
    o3.deadline = 60;
    o3.weight = 1;
    o3.status = WAITING;

    // Insert orders into Queue and Hash Table
    insertHashTable(o1);
    enqueue(o1);

    insertHashTable(o2);
    enqueue(o2);

    insertHashTable(o3);
    enqueue(o3);

    cout << "\n===== INCOMING ORDERS =====\n";
    displayOrders();

    // Transfer Queue orders to Heap
    cout << "\n===== TRANSFERRING TO HEAP =====\n";
    processQueueToHeap();

    cout << "\nQueue after transfer:\n";
    displayOrders();

    // Check highest-priority order
    Order topOrder;

    cout << "\n===== HEAP TEST =====\n";

    if(peekMax(topOrder)){
        cout << "Highest Priority Order: "
             << topOrder.orderID << endl;
    }

    // Remove highest-priority order
    Order removedOrder;

    if(removeMaxHeap(removedOrder)){
        cout << "Removed Order: "
             << removedOrder.orderID << endl;
    }

    // Search Hash Table
    cout << "\n===== HASH TABLE SEARCH =====\n";
    searchHashTable(312);

    // Update an order's status
    // Update order status
cout << "\n===== STATUS UPDATE TEST =====\n";

// Status changes require the vehicle workflow.

// Verify updated status
searchHashTable(101);

    // Delete an order
    cout << "\n===== HASH TABLE DELETE =====\n";
    // Active orders cannot be deleted.
    deleteHashTable(312);
    searchHashTable(312);

    return 0;
}
