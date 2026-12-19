//to implement Dijkstra's algorithm using Min heap
#ifndef MINHEAP_H
#define MINHEAP_H

#include <iostream>
using namespace std;

struct HeapNode{
    int vertex;
    double distance;
};

struct MinHeap{
    HeapNode arr[10000];
    int size = 0;

    bool isEmpty()
    {
        return size == 0;
    }

    void insert(int vertex, double distance)
    {
        if (size == 10000)
        {
            cout << "Heap is full!" << endl;
            return;
        }

        int i = size;
        size++;

        arr[i].vertex = vertex;
        arr[i].distance = distance;

        // Heapify Up
        while (i > 0){
            int parent = (i - 1) / 2;

            if (arr[parent].distance <= arr[i].distance)
                break;

            HeapNode temp = arr[parent];
            arr[parent] = arr[i];
            arr[i] = temp;

            i = parent;
        }
    }

    bool removeMin(HeapNode& minNode){
        if (isEmpty())
            return false;

        minNode = arr[0];

        if (size == 1){
            size--;
            return true;
        }

        arr[0] = arr[size - 1];
        size--;

        // Heapify Down
        int i = 0;

        while (true)
        {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;

            if (left < size &&arr[left].distance < arr[smallest].distance){
                smallest = left;
            }

            if (right < size &&arr[right].distance < arr[smallest].distance){
                smallest = right;
            }

            if (smallest == i)
                break;

            HeapNode temp = arr[i];
            arr[i] = arr[smallest];
            arr[smallest] = temp;

            i = smallest;
        }
        return true;
    }
};

#endif
