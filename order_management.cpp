
#include "Order.h"
#include <iostream>
using namespace std;

// 1. Order Structure is in Order.h
// Function to display enum status
void displayStatus(OrderStatus status){
    if(status == WAITING)
        cout << "Waiting";
    else if(status == ASSIGNED)
        cout << "Assigned";
    else if(status == PICKED_UP)
        cout << "Picked Up";
    else if(status == COMPLETED)
        cout << "Completed";
}

// 2. Circular Queue Implementation
const int SIZE = 100;

Order orders[SIZE];
int front = -1;
int rear = -1;

bool isEmpty(){
    return front == -1;
}

bool isFull(){
    return (rear + 1) % SIZE == front;
}

void enqueue(Order order){
    if(isFull()){
        cout << "Queue is full. Cannot add more orders." << endl;
        return;
    }

    if(front == -1){
        front = 0;
    }

    rear = (rear + 1) % SIZE;
    orders[rear] = order;
}

bool dequeue(Order &removedOrder){
    if(isEmpty()){
        cout << "Queue is empty. Cannot remove orders." << endl;
        return false;
    }

    removedOrder = orders[front];

    if(front == rear){
        front = -1;
        rear = -1;
    }else{
        front = (front + 1) % SIZE;
    }

    return true;
}

void displayOrders(){
    if(isEmpty()){
        cout << "Queue is empty. No orders to display." << endl;
        return;
    }

    int i = front;

    while(true){
        cout << "Order ID: " << orders[i].orderID
             << ", Pickup Location: " << orders[i].pickupLocation
             << ", Dropoff Location: " << orders[i].dropoffLocation
             << ", Priority: " << orders[i].priority
             << ", Status: ";

        displayStatus(orders[i].status);

        cout << ", Assigned Vehicle: "
             << orders[i].assignedVehicleID << endl;

        if(i == rear){
            break;
        }

        i = (i + 1) % SIZE;
    }
}


// 3. Max Heap Implementation for Priority Queue
Order heap[100];
int heapSize = 0;

// Higher priority comes first.
// If priority is equal, earlier deadline comes first.
// If both are equal, smaller Order ID comes first.
bool hasHigherPriority(Order a, Order b){

    if(a.priority != b.priority){
        return a.priority > b.priority;
    }

    if(a.deadline != b.deadline){
        return a.deadline < b.deadline;
    }

    return a.orderID < b.orderID;
}

void heapifyUp(int i){

    while(i > 0){
        int parent = (i - 1) / 2;

        if(hasHigherPriority(heap[i], heap[parent])){
            Order temp = heap[i];
            heap[i] = heap[parent];
            heap[parent] = temp;

            i = parent;
        }else{
            break;
        }
    }
}

void insertMaxHeap(Order order){

    if(heapSize == 100){
        cout << "Heap is full. Cannot add more orders." << endl;
        return;
    }

    heap[heapSize] = order;
    heapifyUp(heapSize);
    heapSize++;
}

void heapifyDown(int i){

    while(i < heapSize){
        int leftChild = 2 * i + 1;
        int rightChild = 2 * i + 2;
        int largest = i;

        if(leftChild < heapSize &&
           hasHigherPriority(heap[leftChild], heap[largest])){
            largest = leftChild;
        }

        if(rightChild < heapSize &&
           hasHigherPriority(heap[rightChild], heap[largest])){
            largest = rightChild;
        }

        if(largest != i){
            Order temp = heap[i];
            heap[i] = heap[largest];
            heap[largest] = temp;

            i = largest;
        }else{
            break;
        }
    }
}

bool isHeapEmpty(){
    return heapSize == 0;
}

bool peekMax(Order &topOrder){

    if(isHeapEmpty()){
        return false;
    }

    topOrder = heap[0];
    return true;
}

bool removeMaxHeap(Order &removedOrder){

    if(isHeapEmpty()){
        cout << "Heap is empty. Cannot remove orders." << endl;
        return false;
    }

    removedOrder = heap[0];

    heap[0] = heap[heapSize - 1];
    heapSize--;

    if(heapSize > 0){
        heapifyDown(0);
    }

    return true;
}


// 4. Hash Table Implementation for Order Lookup
const int TABLE_SIZE = 211;
const int MAX_PROBES = 106;

Order hashTable[TABLE_SIZE];

// 0 = Empty, 1 = Occupied, 2 = Deleted
int status[TABLE_SIZE] = {0};

Order* findOrderByID(int orderID){

    int index = orderID % TABLE_SIZE;
    int i = 0;

    while(i < MAX_PROBES){

        int newIndex = (index + i*i) % TABLE_SIZE;

        if(status[newIndex] == 0){
            return NULL;
        }

        if(status[newIndex] == 1 &&
           hashTable[newIndex].orderID == orderID){
            return &hashTable[newIndex];
        }

        i++;
    }

    return NULL;
}

void insertHashTable(Order order){

    if(findOrderByID(order.orderID) != NULL){
        cout << "Order already exists in hash table!" << endl;
        return;
    }

    int index = order.orderID % TABLE_SIZE;
    int firstDeleted = -1;
    int i = 0;

    while(i < MAX_PROBES){

        int newIndex = (index + i*i) % TABLE_SIZE;

        if(status[newIndex] == 2 && firstDeleted == -1){
            firstDeleted = newIndex;
        }

        if(status[newIndex] == 0){

            if(firstDeleted != -1){
                newIndex = firstDeleted;
            }

            hashTable[newIndex] = order;
            status[newIndex] = 1;
            return;
        }

        i++;
    }

    if(firstDeleted != -1){
        hashTable[firstDeleted] = order;
        status[firstDeleted] = 1;
        return;
    }

    cout << "Hash Table is full. Cannot add more orders." << endl;
}

void searchHashTable(int orderID){

    Order* foundOrder = findOrderByID(orderID);

    if(foundOrder == NULL){
        cout << "Order with ID " << orderID << " not found." << endl;
        return;
    }

    cout << "Order Found: " << foundOrder->orderID
         << ", Pickup Location: " << foundOrder->pickupLocation
         << ", Dropoff Location: " << foundOrder->dropoffLocation
         << ", Priority: " << foundOrder->priority
         << ", Status: ";

    displayStatus(foundOrder->status);

    cout << ", Assigned Vehicle: "
         << foundOrder->assignedVehicleID << endl;
}

void deleteHashTable(int orderID){

    int index = orderID % TABLE_SIZE;
    int i = 0;

    while(i < MAX_PROBES){

        int newIndex = (index + i*i) % TABLE_SIZE;

        if(status[newIndex] == 0){
            cout << "Order with ID " << orderID
                 << " not found in hash table." << endl;
            return;
        }

        if(status[newIndex] == 1 &&
           hashTable[newIndex].orderID == orderID){

            status[newIndex] = 2;

            cout << "Order with ID " << orderID
                 << " deleted from hash table." << endl;
            return;
        }

        i++;
    }

    cout << "Order with ID " << orderID
         << " not found in hash table." << endl;
}

void displayHashTable(){

    cout << "Hash Table Contents:" << endl;

    for(int i = 0; i < TABLE_SIZE; i++){

        if(status[i] == 1){

            cout << "Index: " << i
                 << ", Order ID: " << hashTable[i].orderID
                 << ", Pickup Location: " << hashTable[i].pickupLocation
                 << ", Dropoff Location: " << hashTable[i].dropoffLocation
                 << ", Priority: " << hashTable[i].priority
                 << ", Status: ";

            displayStatus(hashTable[i].status);

            cout << ", Assigned Vehicle: "
                 << hashTable[i].assignedVehicleID << endl;
        }
    }
}


// 5. Queue to Heap Integration
void processQueueToHeap(){

    Order order;

    while(!isEmpty() && heapSize < 100){

        if(dequeue(order)){
            insertMaxHeap(order);
        }
    }

    cout << "Orders transferred from Queue to Max Heap." << endl;
}


// 6. Updating Order Copies
void updateOrderCopies(Order order){

    // Update Hash Table
    Order* foundOrder = findOrderByID(order.orderID);

    if(foundOrder != NULL){
        *foundOrder = order;
    }

    // Update Circular Queue
    if(front != -1){

        int i = front;

        while(true){

            if(orders[i].orderID == order.orderID){
                orders[i] = order;
            }

            if(i == rear){
                break;
            }

            i = (i + 1) % SIZE;
        }
    }

    // Update Max Heap
    for(int i = 0; i < heapSize; i++){

        if(heap[i].orderID == order.orderID){
            heap[i] = order;
        }
    }

    // Restore Max Heap after possible priority/deadline changes
    for(int i = heapSize / 2 - 1; i >= 0; i--){
        heapifyDown(i);
    }
}

// 7. Update Order Status in all data structures
bool updateOrderStatus(int orderID, OrderStatus newStatus){

    // Find the original order in Hash Table
    Order* foundOrder = findOrderByID(orderID);

    if(foundOrder == NULL){
        cout << "Order not found!" << endl;
        return false;
    }

    // Update its status
    foundOrder->status = newStatus;

    // Synchronize other copies
    updateOrderCopies(*foundOrder);

    cout << "Order " << orderID << " status updated successfully." << endl;

    return true;
}

// 8. Assign Vehicle to Order
bool assignVehicleToOrder(int orderID, int vehicleID){

    Order* foundOrder = findOrderByID(orderID);

    // check if order exists
    if(foundOrder == NULL){
        cout << "Order not found!" << endl;
        return false;
    }

    // Check if order is eligible for assignment
    if(foundOrder->assignedVehicleID != -1 ||
       foundOrder->status != WAITING){

        cout << "Order cannot be assigned!" << endl;
        return false;
    }

    foundOrder->assignedVehicleID = vehicleID;
    foundOrder->status = ASSIGNED;

    updateOrderCopies(*foundOrder);

    cout << "Vehicle " << vehicleID
         << " assigned to Order " << orderID << "." << endl;

    return true;
}