//ScorerList.h - linked list kept in order of goals (w highest first)
//each insert walks to the right place, basically insertion sort on a list:
//nothing is shifted, only two pointers change
#pragma once
#include <string>

struct ScorerNode {
    std::string player;
    std::string team;
    int goals;
    ScorerNode* next;
};

class ScorerList {
    ScorerNode* head;
    int count;

public:
    ScorerList(){
        head = nullptr;
        count = 0;
    }
    ~ScorerList(){
        clear();
    }
    ScorerList(const ScorerList&) = delete;
    ScorerList& operator=(const ScorerList&) = delete;

    void clear(){
        while (head != nullptr){
            ScorerNode* old = head;
            head = head->next;
            delete old;
        }
        count = 0;
    }
    /*
    Input: player, team: names to show, goals: the player's goals
    O(p) per insert, so O(p^2) to insert p players
    */
    void insertSorted(const std::string& player, const std::string& team, int goals){
        ScorerNode* node = new ScorerNode{player, team, goals, nullptr};
        //new top scorer goes in front of the head
        if (head == nullptr || goals > head->goals){
            node->next = head;
            head = node;
        }
        else{
            //walk until the next node has fewer goals, then link in after cur
            ScorerNode* cur = head;
            while (cur->next != nullptr && cur->next->goals >= goals)
                cur = cur->next;
            node->next = cur->next;
            cur->next = node;
        }
        count++;
    }
    int size() const{
        return count;
    }
    const ScorerNode* first() const{
        return head;
    }
};
