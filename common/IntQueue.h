//IntQueue.h - queue of ints stored in a fixed array (first in, first out)
//the array is used as a ring: front and back wrap around to index 0,
//compare with MatchQueue (Queue.h), the linked list version
#pragma once

class IntQueue {
    static const int CAPACITY = 64;
    int items[CAPACITY];
    int front;      //index of the next item to leave
    int count;

public:
    IntQueue(){
        front = 0;
        count = 0;
    }
    bool isEmpty() const{
        return count == 0;
    }
    bool isFull() const{
        return count == CAPACITY;
    }
    int size() const{
        return count;
    }
    /*
    Input: value: item to add at the back
    Output: false instead of overflowing when the array is full
    O(1)
    */
    bool enqueue(int value){
        if (isFull())
            return false;
        items[(front + count) % CAPACITY] = value;  //back of the ring
        count++;
        return true;
    }
    //O(1), caller checks isEmpty first
    int dequeue(){
        int value = items[front];
        front = (front + 1) % CAPACITY;
        count--;
        return value;
    }
};
