//HashMap.h - hash map from team name to its position in the team array
//collisions handled by chaining (a linked list per bucket)
//average O(1) lookup, worst case O(n) if every name lands in one bucket
#pragma once
#include <string>


class HashMap{
    struct HashNode    {
        std::string key;
        int value;
        HashNode* next;
    };

    static const int BUCKETS = 31;   //prime, spreads keys evenly
    HashNode* table[BUCKETS];

    //names compared without case, so "lions" finds "Lions"
    static std::string lower(const std::string& s){
        std::string out = s;
        for (char& c : out)
            if (c >= 'A' && c <= 'Z')
                c = char(c - 'A' + 'a');
        return out;
    }

    static int hash(const std::string& key){
        unsigned long h = 0;
        for (char c : key)
            h = h * 31 + (unsigned char)c;
        return int(h % BUCKETS);
    }

public:
    HashMap(){
        for (int i = 0; i < BUCKETS; i++)
            table[i] = nullptr;
    }

    ~HashMap(){
        clear();
    }

    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    void clear(){
        for (int i = 0; i < BUCKETS; i++){
            while (table[i] != nullptr){
                HashNode* old = table[i];
                table[i] = table[i]->next;
                delete old;
            }
        }
    }

    /*
    Input: name: team name, value: its index in the team array
    O(1), inserts at the head of the bucket's chain
    */
    void insert(const std::string& name, int value){
        std::string key = lower(name);
        int b = hash(key);
        table[b] = new HashNode{key, value, table[b]};
    }

    /*
    Input: name: team name to remove
    Output: true if it was found and removed
    */
    bool remove(const std::string& name){
        std::string key = lower(name);
        int b = hash(key);
        HashNode* prev = nullptr;
        for (HashNode* cur = table[b]; cur != nullptr; prev = cur, cur = cur->next){
            if (cur->key == key){
                if (prev == nullptr)    //removing the head of the chain
                    table[b] = cur->next;
                else
                    prev->next = cur->next;
                delete cur;
                return true;
            }
        }
        return false;
    }

    /*
    Input: name: team name
    Output: stored index, -1 if the name is not present
    */
    int find(const std::string& name) const{
        std::string key = lower(name);
        for (HashNode* cur = table[hash(key)]; cur != nullptr; cur = cur->next)
            if (cur->key == key)
                return cur->value;
        return -1;
    }
};
