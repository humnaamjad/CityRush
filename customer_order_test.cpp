#include "Customer.h"
#include <iostream>
using namespace std;

int main()
{
    loadCustomers();

    Order order;

    order.orderID = 101;
    order.pickupLocation = 245425896;
    order.priority = 2;
    order.status = "Pending";

    // Assign Ali to the order
    if (assignCustomerToOrder(order, 1001))
    {
        cout << "\nOrder Created Successfully!" << endl;
        cout << "Order ID: " << order.orderID << endl;
        cout << "Customer ID: " << order.customerID << endl;
        cout << "Pickup Location: " << order.pickupLocation << endl;
        cout << "Dropoff Location: " << order.dropoffLocation << endl;
    }

    return 0;
}
