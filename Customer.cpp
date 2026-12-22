#include "Customer.h"
#include "Graph.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include "CsvValues.h"
#include <algorithm>
#include <stdexcept>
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

    int row = 1;
    while (getline(file, line)){
        row++;
        if (customerCount >= MAX_CUSTOMERS){
            cout << "Too many customers in customers.csv!" << endl;
            customerCount = 0;
            return false;
        }

        try{
            if(count(line.begin(), line.end(), ',') < 4)
                throw invalid_argument("Missing fields");
            stringstream ss(line);
            string id, name, nodeID, latitude, longitude;

            getline(ss, id, ',');
            getline(ss, name, ',');
            getline(ss, nodeID, ',');
            getline(ss, latitude, ',');
            getline(ss, longitude, ',');

            customers[customerCount].customerID = readInt(id);
            if(customers[customerCount].customerID <= 0)
                throw invalid_argument("Invalid customer ID");
            for(int i = 0; i < customerCount; i++)
                if(customers[i].customerID == customers[customerCount].customerID)
                    throw invalid_argument("Duplicate customer ID");
            customers[customerCount].customerName = name;
            customers[customerCount].homeNodeID = readID(nodeID);
            customers[customerCount].homeLatitude = readNumber(latitude);
            customers[customerCount].homeLongitude = readNumber(longitude);

            customerCount++;
        }catch(const exception&){
            cout << "Invalid customers.csv row " << row << endl;
            customerCount = 0;
            return false;
        }
    }

    file.close();

    if(customerCount == 0){
        cout << "No customers loaded!" << endl;
        return false;
    }
    cout << customerCount << " customers loaded successfully!" << endl;

    return true;
}

bool validateCustomerNodes(RoadNode* nodes, int totalNodes){
    for(int i = 0; i < customerCount; i++){
        bool found = false;
        for(int j = 0; j < totalNodes; j++){
            if(nodes[j].id == customers[i].homeNodeID){
                found = true;
                break;
            }
        }
        if(!found){
            cout << "Invalid home node for customer " << customers[i].customerID << endl;
            return false;
        }
    }
    return customerCount > 0;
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
