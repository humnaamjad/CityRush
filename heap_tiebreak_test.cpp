
#include "Order.h"
#include <iostream>
using namespace std;

int main(){

    Order o1;
    o1.orderID = 101;
    o1.priority = 2;
    o1.deadline = 50;

    Order o2;
    o2.orderID = 102;
    o2.priority = 2;
    o2.deadline = 30;

    Order o3;
    o3.orderID = 103;
    o3.priority = 2;
    o3.deadline = 30;

    // Insert into Max Heap
    insertHashTable(o1);
    insertHashTable(o2);
    insertHashTable(o3);
    insertMaxHeap(o1);
    insertMaxHeap(o2);
    insertMaxHeap(o3);

    cout << "===== HEAP TIE-BREAKING TEST =====" << endl;

    Order removedOrder;

    while(removeMaxHeap(removedOrder)){
        cout << "Removed Order: " << removedOrder.orderID
             << ", Priority: " << removedOrder.priority
             << ", Deadline: " << removedOrder.deadline << endl;
    }

    return 0;
}
