#include "Place.h"
#include <iostream>
using namespace std;

int main()
{
    if (loadPlaces())
    {
        cout << "\nTesting Place Search:\n";

        Place* place = findPlaceByID(1);

        if (place != nullptr)
        {
            cout << "Place Found!" << endl;
            cout << "ID: " << place->placeID << endl;
            cout << "Name: " << place->placeName << endl;
            cout << "Type: " << place->placeType << endl;
            cout << "Node ID: " << place->nodeID << endl;
        }
        else
        {
            cout << "Place not found!" << endl;
        }
    }

    return 0;
}