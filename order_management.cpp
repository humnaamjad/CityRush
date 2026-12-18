#include <iostream>
using namespace std;

//1.Order Structure
struct Order{
    int orderID;
    long long pickupLocation;
    long long dropoffLocation;
    int priority;
    string status;
};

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
        cout << "Order ID: " << orders[i].orderID << ", Pickup Location: " << orders[i].pickupLocation 
             << ", Dropoff Location: " << orders[i].dropoffLocation << ", Priority: " << orders[i].priority 
             << ", Status: " << orders[i].status << endl;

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
bool isOccupied[TABLE_SIZE] = {false};

void insertHashTable(Order order){
    int index = order.orderID % TABLE_SIZE;
    int i = 0; //probe counter

    while(i < MAX_PROBES){
        int newIndex = (index + i*i) % TABLE_SIZE; //Quadratic probing for collision resolution
        if(!isOccupied[newIndex]){
            hashTable[newIndex] = order;
            isOccupied[newIndex] = true;
            return;
        }
        i++;
    }
    cout << "Hash Table is full. Cannot add more orders." << endl;
}

void searchHashTable(int orderID){
    int index = orderID % TABLE_SIZE;
    int i = 0; //probe counter

    while(i < MAX_PROBES){
        int newIndex = (index + i*i) % TABLE_SIZE; //Quadratic probing for collision resolution
        if(isOccupied[newIndex] && hashTable[newIndex].orderID == orderID){
            cout << "Order Found: " << hashTable[newIndex].orderID << ", Pickup Location: " << hashTable[newIndex].pickupLocation 
                 << ", Dropoff Location: " << hashTable[newIndex].dropoffLocation << ", Priority: " << hashTable[newIndex].priority 
                 << ", Status: " << hashTable[newIndex].status << endl;
            return;
        }
        i++;
    }
    cout << "Order with ID " << orderID << " not found." << endl;
}

void deleteHashTable(int orderID){
    int index = orderID % TABLE_SIZE;
    int i = 0; //probe counter

    while(i < MAX_PROBES){
        int newIndex = (index + i*i) % TABLE_SIZE; //Quadratic probing for collision resolution
        if(isOccupied[newIndex] && hashTable[newIndex].orderID == orderID){
            isOccupied[newIndex] = false; // Mark as deleted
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
        if(isOccupied[i]){
            cout << "Index: " << i << ", Order ID: " << hashTable[i].orderID 
                 << ", Pickup Location: " << hashTable[i].pickupLocation 
                 << ", Dropoff Location: " << hashTable[i].dropoffLocation 
                 << ", Priority: " << hashTable[i].priority 
                 << ", Status: " << hashTable[i].status << endl;
        }
    }
}

int main(){
    Order o1 = {101, 100, 200, 1, "Pending"};
    Order o2 = {312, 300, 400, 3, "Pending"};
    Order o3 = {523, 500, 600, 2, "Pending"};

    enqueue(o1);
    enqueue(o2);
    enqueue(o3);

    displayOrders();

    dequeue();
    displayOrders();

    insertMaxHeap(o1);
    insertMaxHeap(o2);
    insertMaxHeap(o3);
    removeMaxHeap();

    insertHashTable(o1);
    insertHashTable(o2);
    insertHashTable(o3);

    searchHashTable(312);
    searchHashTable(999); // Non-existent order

    deleteHashTable(312);
   
    searchHashTable(312);
    searchHashTable(523);

    displayHashTable();

    return 0;
}