
#ifndef ORDER_H
#define ORDER_H

#include <string>
using namespace std;

// Order Status
enum OrderStatus{
    WAITING,
    ASSIGNED,
    PICKED_UP,
    COMPLETED
};

// Order Structure
struct Order{
    int orderID;

    long long pickupLocation;
    long long dropoffLocation;

    int pickupPlaceID = -1;
    int customerID = -1;
    int assignedVehicleID = -1;

    int priority;
    int deadline = 0;
    int weight = 1;

    OrderStatus status = WAITING;
};

// Circular Queue
void enqueue(Order order);
bool dequeue(Order &removedOrder);
bool isEmpty();
bool isFull();
void displayOrders();

// Max Heap
void heapifyUp(int i);
void insertMaxHeap(Order order);
void heapifyDown(int i);
bool removeMaxHeap(Order &removedOrder);
bool peekMax(Order &topOrder);
bool isHeapEmpty();

// Queue to Heap
void processQueueToHeap();

// Hash Table
void insertHashTable(Order order);
void searchHashTable(int orderID);
void deleteHashTable(int orderID);
void displayHashTable();

// Integration
Order* findOrderByID(int orderID);
void updateOrderCopies(Order order);
bool updateOrderStatus(int orderID, OrderStatus newStatus);

bool assignVehicleToOrder(int orderID, int vehicleID);

#endif
