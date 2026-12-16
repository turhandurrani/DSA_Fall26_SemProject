//LinkedList.h - doubly linked list of players, one list per team

#pragma once
#include "Models.h"


struct PlayerNode {
    Player data;
    PlayerNode* prev;   //player before this one (nullptr at the head)
    PlayerNode* next;   //player after this one (nullptr at the tail)
};

class PlayerList {
    PlayerNode* head;
    PlayerNode* tail;
    int count;

public:
    PlayerList(){
        head = nullptr;
        tail = nullptr;
        count = 0;
    }

    ~PlayerList(){
        clear();
    }
    PlayerList(const PlayerList&) = delete;
    PlayerList& operator=(const PlayerList&) = delete;

    void clear(){
        while (head != nullptr){
            PlayerNode* old = head;
            head = head->next;
            delete old;
        }
        tail = nullptr;
        count = 0;
    }
    /*
    Input: p: player to add
    O(1), the tail pointer saves walking the list
    */
    void addBack(const Player& p){
        PlayerNode* node = new PlayerNode{p, tail, nullptr};
        if (head == nullptr)
            head = node;
        else
            tail->next = node;
        tail = node;
        count++;
    }
    /*
    Input: jersey: number to look for
    Output: pointer to the player, nullptr if not found
    O(p) linear search
    */
    Player* findByJersey(int jersey){
        for (PlayerNode* cur = head; cur != nullptr; cur = cur->next)
            if (cur->data.jersey == jersey)
                return &cur->data;
        return nullptr;
    }
    /*
    Input: jersey: number of the player to remove
    Output: true if removed, false if no player wears it
    O(p) to find the node, O(1) to unlink it using its own prev and next
    */
    bool removeByJersey(int jersey){
        PlayerNode* cur = head;
        while (cur != nullptr && cur->data.jersey != jersey)
            cur = cur->next;
        if (cur == nullptr)
            return false;

        if (cur->prev == nullptr)   //removing the head
            head = cur->next;
        else
            cur->prev->next = cur->next;

        if (cur->next == nullptr)   //removing the tail
            tail = cur->prev;
        else
            cur->next->prev = cur->prev;

        delete cur;
        count--;
        return true;
    }
    //swaps whole lists by swapping head, tail and count, no nodes are copied
    void swapWith(PlayerList& other){
        PlayerNode* tempHead = head;
        head = other.head;
        other.head = tempHead;

        PlayerNode* tempTail = tail;
        tail = other.tail;
        other.tail = tempTail;

        int tempCount = count;
        count = other.count;
        other.count = tempCount;
    }
    int size() const{
        return count;
    }
    //read-only walk from the first player
    const PlayerNode* first() const{
        return head;
    }
};
