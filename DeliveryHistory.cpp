
#include "DeliveryHistory.h"
#include <iostream>
using namespace std;

//DeliveryRecord Struct is defined in DeliveryHistory.h

// Definition of head and tail pointers
DeliveryRecord* historyHead = NULL;
DeliveryRecord* historyTail = NULL;


bool addHistory(int orderID, int vehicleID,double distanceTravelled, string result){ //insert at end
    // Prevent duplicate history records
    if (searchHistory(orderID) != NULL){
        cout << "This order already exists in history.\n";
        return false;
    }

    // Create a new node
    DeliveryRecord* newNode = new DeliveryRecord;

    newNode->orderID = orderID;
    newNode->vehicleID = vehicleID;
    newNode->distanceTravelled = distanceTravelled;
    newNode->result = result;

    // If the list is empty
    if (historyHead == NULL){
        historyHead = newNode;
        historyTail = newNode;
    }
    else{
        // Connect new node to the last node
        historyTail->next = newNode;
        newNode->prev = historyTail;
        // Update tail
        historyTail = newNode;
    }
    return true;
}

//Oldest to Newest
void displayHistory(){
    if (historyHead == NULL){
        cout << "No delivery history available.\n";
        return;
    }

    DeliveryRecord* temp = historyHead;
    
    cout << "\n========== ORDER HISTORY ==========\n";

    while (temp != NULL){
        cout << "\nOrder ID: " << temp->orderID;
        cout << "\nVehicle ID: " << temp->vehicleID;
        cout << "\nDistance: " << temp->distanceTravelled << " km";
        cout << "\nResult: " << temp->result;
        cout << "\n";

        temp = temp->next;
    }
}

//Newest to Oldest
void displayHistoryReverse(){
    if (historyTail == NULL)
    {
        cout << "No delivery history available.\n";
        return;
    }

    DeliveryRecord* temp = historyTail;

    cout << "\n========== RECENT DELIVERIES ==========\n";

    while (temp != NULL)
    {
        cout << "\nOrder ID: " << temp->orderID;
        cout << "\nVehicle ID: " << temp->vehicleID;
        cout << "\nDistance: " << temp->distanceTravelled << " km";
        cout << "\nResult: " << temp->result;
        cout << "\n";

        temp = temp->prev;
    }
}


DeliveryRecord* searchHistory(int orderID)
{
    DeliveryRecord* temp = historyHead;

    while (temp != NULL)
    {
        if (temp->orderID == orderID)
        {
            return temp;
        }

        temp = temp->next;
    }

    return NULL;
}


int countDeliveries()
{
    int count = 0;

    DeliveryRecord* temp = historyHead;

    while (temp != NULL)
    {
        count++;

        temp = temp->next;
    }

    return count;
}
