#ifndef CUSTOMER_H
#define CUSTOMER_H

#include <string>
#include "Order.h"

struct RoadNode;
using namespace std;

struct Customer{
    int customerID;
    string customerName;
    long long homeNodeID;
    double homeLatitude;
    double homeLongitude;
};

// Customer Management
bool loadCustomers();
bool validateCustomerNodes(RoadNode* nodes, int totalNodes);
void displayCustomers();
Customer* findCustomerByID(int customerID);


// Integration with Order Management
bool assignCustomerToOrder(Order &order, int customerID);

#endif
