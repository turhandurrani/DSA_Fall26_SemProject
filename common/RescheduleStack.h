//remembers each fixture's day before it was moved, so the newest change is undone first
//compare with MatchStack (Stack.h), the linked list version
#pragma once

struct Reschedule {
    int matchId;
    int oldDay;     //the day the match had before the change
};

class RescheduleStack {
    static const int CAPACITY = 50;
    Reschedule items[CAPACITY];
    int top;        //number of items, items[top - 1] is the newest

public:
    RescheduleStack(){
        top = 0;
    }
    bool isEmpty() const{
        return top == 0;
    }
    bool isFull() const{
        return top == CAPACITY;
    }
    int size() const{
        return top;
    }
    /*
    Input: r: change to remember
    Output: false instead of overflowing when the array is full
    O(1)
    */
    bool push(const Reschedule& r){
        if (isFull())
            return false;
        items[top++] = r;
        return true;
    }
    //O(1), caller checks isEmpty first
    Reschedule pop(){
        return items[--top];
    }
};
