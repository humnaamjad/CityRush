#include "Customer.h"
#include <iostream>
#include <fstream>
#include <sstream>
using namespace std;

const int MAX_CUSTOMERS = 100;

Customer customers[MAX_CUSTOMERS];
int customerCount = 0;

// Load customers from CSV
bool loadCustomers(){
    ifstream file("customers.csv");

    if (!file.is_open()){
        cout << "Error opening customers.csv" << endl;
        return false;
    }

    string line;

    // Skip CSV header
    getline(file, line);

    customerCount = 0;

    while (getline(file, line)){
        if (customerCount >= MAX_CUSTOMERS){
            break;
        }

        stringstream ss(line);
        string id, name, nodeID, latitude, longitude;

        getline(ss, id, ',');
        getline(ss, name, ',');
        getline(ss, nodeID, ',');
        getline(ss, latitude, ',');
        getline(ss, longitude, ',');

        customers[customerCount].customerID = stoi(id);
        customers[customerCount].customerName = name;
        customers[customerCount].homeNodeID = stoll(nodeID);
        customers[customerCount].homeLatitude = stod(latitude);
        customers[customerCount].homeLongitude = stod(longitude);

        customerCount++;
    }

    file.close();

    cout << customerCount << " customers loaded successfully!" << endl;

    return true;
}

// Display all customers
void displayCustomers(){
    for (int i = 0; i < customerCount; i++){
        cout << "Customer ID: " << customers[i].customerID
             << ", Name: " << customers[i].customerName
             << ", Home Node: " << customers[i].homeNodeID
             << endl;
    }
}

// Find customer using ID
Customer* findCustomerByID(int customerID){
    for (int i = 0; i < customerCount; i++){
        if (customers[i].customerID == customerID){
            return &customers[i];
        }
    }

    return nullptr;
}

// Assign customer details to an order
bool assignCustomerToOrder(Order &order, int customerID){
    Customer* customer = findCustomerByID(customerID);

    if (customer == nullptr){
        cout << "Customer not found!" << endl;
        return false;
    }

    order.customerID = customer->customerID;
    order.dropoffLocation = customer->homeNodeID;

    return true;
}
