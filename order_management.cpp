
#include "OrderInternal.h"
#include "DeliveryHistory.h"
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
const int SIZE = ORDER_QUEUE_CAPACITY;

const int TABLE_SIZE = ORDER_CAPACITY;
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
    const Order* stored = findOrderByID(order.orderID);
    if(stored == NULL || stored->status != WAITING || hasPendingOrder(order.orderID)){
        cout << "Order cannot be queued!" << endl;
        return;
    }
    order = *stored;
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
    extern Order hashTable[];
    extern int status[];
    bool found = false;
    for(int i = 0; i < TABLE_SIZE; i++){
        if(status[i] != 1)
            continue;
        found = true;
        Order order = hashTable[i];
        cout << "Order ID: " << order.orderID
             << ", Customer ID: " << order.customerID
             << ", Pickup Place ID: " << order.pickupPlaceID
             << ", Pickup Node: " << order.pickupLocation
             << ", Dropoff Node: " << order.dropoffLocation
             << ", Priority: " << order.priority << ", Status: ";
        displayStatus(order.status);
        cout << ", Assigned Vehicle: " << order.assignedVehicleID << endl;
    }
    if(!found)
        cout << "No orders to display." << endl;
}

// 3. Max Heap Implementation for Priority Queue
Order heap[ORDER_HEAP_CAPACITY];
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
    const Order* stored = findOrderByID(order.orderID);
    if(stored == NULL || stored->status != WAITING || hasPendingOrder(order.orderID)){
        cout << "Order cannot enter the heap!" << endl;
        return;
    }
    order = *stored;

    if(heapSize == ORDER_HEAP_CAPACITY){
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
const int MAX_PROBES = 106;

Order hashTable[TABLE_SIZE];

// 0 = Empty, 1 = Occupied, 2 = Deleted
int status[TABLE_SIZE] = {0};

Order* findStoredOrder(int orderID){
    if(orderID <= 0)
        return NULL;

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

const Order* findOrderByID(int orderID){
    return findStoredOrder(orderID);
}

bool insertHashTable(Order order){
    if(order.orderID <= 0){
        cout << "Order ID must be positive!" << endl;
        return false;
    }

    if(order.status != WAITING || order.assignedVehicleID != -1){
        cout << "New orders must be waiting and unassigned!" << endl;
        return false;
    }
    if(searchHistory(order.orderID) != NULL){
        cout << "Order ID already exists in delivery history!" << endl;
        return false;
    }
    if(findStoredOrder(order.orderID) != NULL){
        cout << "Order already exists in hash table!" << endl;
        return false;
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
            return true;
        }

        i++;
    }

    if(firstDeleted != -1){
        hashTable[firstDeleted] = order;
        status[firstDeleted] = 1;
        return true;
    }

    cout << "Hash Table cannot accept this order." << endl;
    return false;
}

void searchHashTable(int orderID){

    const Order* foundOrder = findOrderByID(orderID);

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

bool hasPendingOrder(int orderID){
    if(front != -1){
        int i = front;
        while(true){
            if(orders[i].orderID == orderID)
                return true;
            if(i == rear)
                break;
            i = (i + 1) % SIZE;
        }
    }
    for(int i = 0; i < heapSize; i++)
        if(heap[i].orderID == orderID)
            return true;
    return false;
}

void removePendingOrder(int orderID){
    if(front != -1){
        int count = (rear - front + SIZE) % SIZE + 1;
        for(int i = 0; i < count; i++){
            Order order;
            dequeue(order);
            if(order.orderID != orderID)
                enqueue(order);
        }
    }
    int count = 0;
    for(int i = 0; i < heapSize; i++){
        if(heap[i].orderID != orderID)
            heap[count++] = heap[i];
    }
    heapSize = count;
    for(int i = heapSize / 2 - 1; i >= 0; i--)
        heapifyDown(i);
}

void deleteHashTable(int orderID){
    Order* order = findStoredOrder(orderID);
    if(order == NULL){
        cout << "Order not found in hash table." << endl;
        return;
    }
    if(order->status != COMPLETED || searchHistory(orderID) == NULL || hasPendingOrder(orderID)){
        cout << "Only completed, recorded orders can be removed!" << endl;
        return;
    }
    int index = orderID % TABLE_SIZE;
    for(int i = 0; i < MAX_PROBES; i++){
        int newIndex = (index + i*i) % TABLE_SIZE;
        if(status[newIndex] == 1 && hashTable[newIndex].orderID == orderID){
            status[newIndex] = 2;
            return;
        }
    }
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
    int transferred = 0;

    while(!isEmpty() && heapSize < ORDER_HEAP_CAPACITY){

        if(dequeue(order)){
            insertMaxHeap(order);
            transferred++;
        }
    }

    int remaining = isEmpty() ? 0 : (rear - front + SIZE) % SIZE + 1;
    cout << transferred << " orders transferred to MaxHeap, " << remaining << " orders remain in queue." << endl;
}


// Synchronize pending copies from the stored order only.
void syncOrderCopies(int orderID){
    const Order* order = findOrderByID(orderID);
    if(order == NULL)
        return;
    if(front != -1){
        int i = front;
        while(true){
            if(orders[i].orderID == orderID)
                orders[i] = *order;
            if(i == rear)
                break;
            i = (i + 1) % SIZE;
        }
    }
    for(int i = 0; i < heapSize; i++)
        if(heap[i].orderID == orderID)
            heap[i] = *order;
    for(int i = heapSize / 2 - 1; i >= 0; i--)
        heapifyDown(i);
}
