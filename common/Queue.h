//Queue.h - linked queue of upcoming matches (bcuz we need FIFO)
//fixtures are played in the order they were scheduled, so the next match is at the front
#pragma once
#include "Models.h"

struct QueueNode {
    Match data;
    QueueNode* next;
};

class MatchQueue {
    QueueNode* head;   //front: next match to play
    QueueNode* tail;   //back: last match scheduled
    int count;

public:
    MatchQueue(){
        head = nullptr;
        tail = nullptr;
        count = 0;
    }
    ~MatchQueue(){
        clear();
    }
    MatchQueue(const MatchQueue&) = delete;
    MatchQueue& operator=(const MatchQueue&) = delete;

    void clear(){
        while (!isEmpty())
            dequeue();
    }
    bool isEmpty() const{
        return head == nullptr;
    }
    int size() const{
        return count;
    }
    //O(1), adds at the back
    void enqueue(const Match& m){
        QueueNode* node = new QueueNode{m, nullptr};
        if (tail == nullptr)
            head = node;
        else
            tail->next = node;
        tail = node;
        count++;
    }

    //O(1), removes from the front, caller checks isEmpty first
    Match dequeue(){
        QueueNode* old = head;
        Match m = old->data;
        head = head->next;
        if (head == nullptr)
            tail = nullptr;
        delete old;
        count--;
        return m;
    }

    //O(1), only used by undo to put a match back where it came from
    void pushFront(const Match& m){
        head = new QueueNode{m, head};
        if (tail == nullptr)
            tail = head;
        count++;
    }
    const Match& peek() const{
        return head->data;
    }
    //read-only walk from the front
    const QueueNode* front() const{
        return head;
    }
};
