//ScreenCycle.h - circular linked list of the display's screens
//the last node points back to the first, so "next screen" is always one
//pointer step and never needs a bounds check or a modulo
#pragma once


struct ScreenNode
{
    int screen;     //0 standings, 1 results, 2 fixtures, 3 bracket, 4 scorers
    ScreenNode* next;
};


class ScreenCycle
{
    ScreenNode* current;
    int count;

public:
    /*
    Input: n: number of screens
    Builds a ring 0 -> 1 -> ... -> n-1 -> back to 0
    */
    explicit ScreenCycle(int n){
        current = nullptr;
        count = n;
        ScreenNode* first = nullptr;
        ScreenNode* last = nullptr;
        for (int i = 0; i < n; i++){
            ScreenNode* node = new ScreenNode{i, nullptr};
            if (first == nullptr)
                first = node;
            else
                last->next = node;
            last = node;
        }
        if (last != nullptr)    //close the ring
            last->next = first;
        current = first;
    }

    //a ring has no nullptr end, so free exactly count nodes
    ~ScreenCycle(){
        for (int i = 0; i < count; i++){
            ScreenNode* old = current;
            current = current->next;
            delete old;
        }
    }

    ScreenCycle(const ScreenCycle&) = delete;
    ScreenCycle& operator=(const ScreenCycle&) = delete;

    int screen() const{
        return current->screen;
    }

    //O(1)
    void advance(){
        current = current->next;
    }
};
