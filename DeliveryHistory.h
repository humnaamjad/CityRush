#ifndef DELIVERYHISTORY_H
#define DELIVERYHISTORY_H

#include <string>
using namespace std;

struct DeliveryRecord  //Doubly LL
{
    int orderID;
    int vehicleID;
    double distanceTravelled;
    string result;

    DeliveryRecord* next = NULL;
    DeliveryRecord* prev = NULL;
};

// Head and tail pointers
extern DeliveryRecord* historyHead;
extern DeliveryRecord* historyTail;

// Function declarations
bool addHistory(int orderID, int vehicleID,double distanceTravelled, string result);

void displayHistory();

void displayHistoryReverse();

DeliveryRecord* searchHistory(int orderID);

int countDeliveries();

#endif
