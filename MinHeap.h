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
    HeapNode* arr;
    int size = 0;
    int capacity = 10000;

    MinHeap(){
        arr = new HeapNode[capacity];
    }

    ~MinHeap(){
        delete[] arr;
    }

    bool isEmpty()
    {
        return size == 0;
    }

    void insert(int vertex, double distance)
    {
        if(size == capacity){
            int newCapacity = capacity * 2;
            HeapNode* newArr = new HeapNode[newCapacity];
            for(int i = 0; i < size; i++)
                newArr[i] = arr[i];
            delete[] arr;
            arr = newArr;
            capacity = newCapacity;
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
