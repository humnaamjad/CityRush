#ifndef ORDERINTERNAL_H
#define ORDERINTERNAL_H

#include "Order.h"

// Used by the order and vehicle operations after their checks.
Order* findStoredOrder(int orderID);
void syncOrderCopies(int orderID);
void removePendingOrder(int orderID);
bool hasPendingOrder(int orderID);
bool hasHigherPriority(Order a, Order b);

#endif
