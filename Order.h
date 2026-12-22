
#ifndef ORDER_H
#define ORDER_H

#include <string>
using namespace std;

// Order Status
enum OrderStatus{WAITING,ASSIGNED,PICKED_UP,COMPLETED};

// Order Structure
struct Order{
    int orderID = -1;

    long long pickupLocation = -1;
    long long dropoffLocation = -1;

    int pickupPlaceID = -1;
    int customerID = -1;
    int assignedVehicleID = -1;

    int priority = 0;
    int deadline = 0;
    int weight = 1;

    OrderStatus status = WAITING;
};

const int ORDER_CAPACITY = 211;
const int ORDER_QUEUE_CAPACITY = 100;
const int ORDER_HEAP_CAPACITY = 100;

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
bool insertHashTable(Order order);
void searchHashTable(int orderID);
void deleteHashTable(int orderID);
void displayHashTable();

// Integration
const Order* findOrderByID(int orderID);

#endif
