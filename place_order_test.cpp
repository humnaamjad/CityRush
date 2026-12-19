#include "Place.h"
#include <iostream>
using namespace std;

int main()
{
    loadPlaces();

    Order order;

    order.orderID = 101;
    order.priority = 2;
    order.status = "Pending";

    if (assignPlaceToOrder(order, 1))
    {
        cout << "\nPlace Assigned Successfully!" << endl;
        cout << "Order ID: " << order.orderID << endl;
        cout << "Pickup Place ID: " << order.pickupPlaceID << endl;
        cout << "Pickup Location: " << order.pickupLocation << endl;
    }

    return 0;
}