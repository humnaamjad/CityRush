#ifndef ORDER_H
#define ORDER_H

#include <string>
using namespace std;

struct Order
{
    int orderID;
    long long pickupLocation;
    long long dropoffLocation;
    int priority;
    string status;
    int assignedVehicleID = -1;
};

//METHOD DECLARATIONS

// Circular Queue
void enqueue(Order order);
void dequeue();
void displayOrders();

// Max Heap
void heapifyUp(int i);
void insertMaxHeap(Order order);
void heapifyDown(int i);
void removeMaxHeap();

// Hash Table
void insertHashTable(Order order);
void searchHashTable(int orderID);
void deleteHashTable(int orderID);
void displayHashTable();

// Integration with Vehicle Management
Order* findOrderByID(int orderID);
void updateOrderCopies(Order order);

#endif