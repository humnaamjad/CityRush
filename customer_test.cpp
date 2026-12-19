#include "Customer.h"
#include <iostream>
using namespace std;

int main()
{
    // Load customers from CSV
    if (loadCustomers())
    {
        cout << "\n--- Customer Records ---" << endl;

        // Display all customers
        displayCustomers();

        // Search for a customer
        cout << "\n--- Searching Customer ---" << endl;

        Customer* c = findCustomerByID(1001);

        if (c != nullptr)
        {
            cout << "Customer Found!" << endl;
            cout << "Name: " << c->customerName << endl;
            cout << "Home Node: " << c->homeNodeID << endl;
        }
        else
        {
            cout << "Customer not found." << endl;
        }
    }

    return 0;
}
