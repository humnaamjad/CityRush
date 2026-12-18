#include "Order.h"
#include <iostream>
using namespace std;

//1.Order Structure in the Order.h

//2.Circular Queue Implementation
//enque, dequeue, displayOrders functions

const int SIZE = 100;

Order orders[SIZE];
int front = -1;
int rear = -1;

void enqueue(Order order){
    if((rear + 1 ) % SIZE == front){
        cout << "Queue is full. Cannot add more orders." << endl;
        return;
    }

    if(front == -1){ // Queue is empty
        front = 0;
    }

    rear = (rear + 1) % SIZE;
    orders[rear] = order;
}

void dequeue(){
    if(front == -1){
        cout << "Queue is empty. Cannot remove orders." << endl;
        return;
    }
   
    cout << "Removed Order: " << orders[front].orderID << endl;

    if(front == rear){ // Queue is now empty
        front = -1;
        rear = -1;
    }else{
        front = (front + 1) % SIZE;
    }
}

void displayOrders(){
    if(front == -1){
        cout << "Queue is empty. No orders to display." << endl;
        return;
    }

    int i = front;

   while(true){
        cout << "Order ID: " << orders[i].orderID << ", Pickup Location: " << orders[i].pickupLocation  << ", Dropoff Location: " << orders[i].dropoffLocation << ", Priority: " << orders[i].priority << ", Status: " << orders[i].status << ", Assigned Vehicle: " << orders[i].assignedVehicleID << endl;

        if(i == rear){
            break;
        } 

        i = (i + 1) % SIZE;
    }
}

//3.Max-Heap Implementation for Priority Queue
//insertMaxHeap, removeMaxHeap functions
//hepifyUp, heapifyDown functions to maintain the heap property
 
Order heap[100];
int heapSize = 0;

void heapifyUp(int i){ 
    while(i > 0){
        int parent = (i - 1) / 2;

        if(heap[i].priority > heap[parent].priority){
            Order temp = heap[i]; //swapping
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

        if(leftChild < heapSize && heap[leftChild].priority > heap[largest].priority){
            largest = leftChild;
        }

        if(rightChild < heapSize && heap[rightChild].priority > heap[largest].priority){
            largest = rightChild;
        }

        if(largest != i){
            Order temp = heap[i]; //swapping
            heap[i] = heap[largest];
            heap[largest] = temp;
            i = largest;
        }else{
            break;
        }
    }
}

void removeMaxHeap(){
    if(heapSize == 0){
        cout << "Heap is empty. Cannot remove orders." << endl;
        return;
    }

    cout << "Removed Order: " << heap[0].orderID << " with Priority: " << heap[0].priority << endl;

    heap[0] = heap[heapSize - 1];
    heapSize--;
    heapifyDown(0);
}

//4.Hash Table Implementation for Order Lookup
const int TABLE_SIZE = 211; // Using a prime number for better distribution
const int MAX_PROBES = 106; // Half of TABLE_SIZE to avoid infinite loops
Order hashTable[TABLE_SIZE]; 
int status[TABLE_SIZE] = {0};  //- 0 = Empty (never occupied), 1 = Occupied, 2 = Deleted (tombstone)

Order* findOrderByID(int orderID){
    int index = orderID % TABLE_SIZE;
    int i = 0;

    while(i < MAX_PROBES){
        int newIndex = (index + i*i) % TABLE_SIZE;

        if(status[newIndex] == 0){
            return NULL;
        }

        if(status[newIndex] == 1 && hashTable[newIndex].orderID == orderID){
            return &hashTable[newIndex];
        }

        i++;
    }

    return NULL;
}

void updateOrderCopies(Order order){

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
    int index = orderID % TABLE_SIZE;
    int i = 0; //probe counter

    while(i < MAX_PROBES){
        int newIndex = (index + i*i) % TABLE_SIZE; //Quadratic probing for collision resolution

        if(status[newIndex] == 0){
            break; //Stop if slot was never occupied, meaning the order isn't in the table
        }

        if(status[newIndex] == 1 && hashTable[newIndex].orderID == orderID){
            cout << "Order Found: " << hashTable[newIndex].orderID << ", Pickup Location: " << hashTable[newIndex].pickupLocation 
                 << ", Dropoff Location: " << hashTable[newIndex].dropoffLocation << ", Priority: " << hashTable[newIndex].priority 
                 << ", Status: " << hashTable[newIndex].status << ", Assigned Vehicle: " << hashTable[newIndex].assignedVehicleID << endl;
            return;
        }
        i++;
    }
    cout << "Order with ID " << orderID << " not found." << endl;
}

void deleteHashTable(int orderID){
    int index = orderID % TABLE_SIZE;
    int i = 0;

    while(i < MAX_PROBES){
        int newIndex = (index + i*i) % TABLE_SIZE;

        if(status[newIndex] == 0){
            cout << "Order with ID " << orderID << " not found in hash table." << endl;
            return;
        }

        if(status[newIndex] == 1 && hashTable[newIndex].orderID == orderID){
            status[newIndex] = 2;
            cout << "Order with ID " << orderID << " deleted from hash table." << endl;
            return;
        }

        i++;
    }

    cout << "Order with ID " << orderID << " not found in hash table." << endl;
}

void displayHashTable(){
    cout << "Hash Table Contents:" << endl;
    for(int i = 0; i < TABLE_SIZE; i++){
        if(status[i] == 1){
            cout << "Index: " << i << ", Order ID: " << hashTable[i].orderID 
                 << ", Pickup Location: " << hashTable[i].pickupLocation 
                 << ", Dropoff Location: " << hashTable[i].dropoffLocation 
                 << ", Priority: " << hashTable[i].priority 
                 << ", Status: " << hashTable[i].status
                 << ", Assigned Vehicle: " << hashTable[i].assignedVehicleID << endl;
        }
    }
}

//int main(){
    //Order o1 = {101, 100, 200, 1, "Pending", -1};
    //Order o2 = {312, 300, 400, 3, "Pending", -1};
    //Order o3 = {523, 500, 600, 2, "Pending", -1};

    //enqueue(o1);
    //enqueue(o2);
    //enqueue(o3);

    //displayOrders();

    //dequeue();
    //displayOrders();

    //insertMaxHeap(o1);
    //insertMaxHeap(o2);
    //insertMaxHeap(o3);
    //removeMaxHeap();

    //insertHashTable(o1);
    //insertHashTable(o2);
    //insertHashTable(o3);

    //searchHashTable(312);
    //searchHashTable(999); // Non-existent order

    //deleteHashTable(312);
   
    //searchHashTable(312);
    //searchHashTable(523);

    //displayHashTable();

    //return 0;
//}