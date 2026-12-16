//Stack.h - linked stack of played matches (bcuz we need LIFO)
//newest result on top, which is what "recent results" and "undo last result" need
#pragma once
#include "Models.h"

struct StackNode {
    Match data;
    StackNode* next;   //the result recorded before this one
};

class MatchStack {
    StackNode* head;
    int count;

public:
    MatchStack(){
        head = nullptr;
        count = 0;
    }
    ~MatchStack(){
        clear();
    }

    MatchStack(const MatchStack&) = delete;
    MatchStack& operator=(const MatchStack&) = delete;

    void clear(){
        while (!isEmpty())
            pop();
    }
    bool isEmpty() const{
        return head == nullptr;
    }
    int size() const{
        return count;
    }
    //O(1), new result goes on top
    void push(const Match& m){
        head = new StackNode{m, head};
        count++;
    }
    //O(1), caller checks isEmpty first
    Match pop(){
        StackNode* old = head;
        Match m = old->data;
        head = head->next;
        delete old;
        count--;
        return m;
    }
    const Match& peek() const{
        return head->data;
    }
    //read-only walk from the newest result
    const StackNode* top() const{
        return head;
    }
};
