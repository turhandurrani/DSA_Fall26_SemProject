//BracketTree.h - binary tree for the knockout stage
//a leaf is a winner team, every other node is a match between the winners
//of its two children, so the root is the final
#pragma once


struct BracketNode{
    int matchId;       //0 for a leaf, otherwise the knockout match number
    int team;          //leaf: the team, match: the winner (-1 until played)
    int leftGoals;     //score of the team coming from the left child
    int rightGoals;    //score of the team coming from the right child
    BracketNode* left;
    BracketNode* right;
};


class BracketTree{
    BracketNode* root;
    int nextId;

    /*
    Input: order: teams in bracket order, lo, hi: range to build
    Output: root of the subtree for order[lo..hi]
    */
    BracketNode* buildRange(const int order[], int lo, int hi){
        BracketNode* node = new BracketNode{0, -1, 0, 0, nullptr, nullptr};
        //base case: one team is a leaf
        if (lo == hi){
            node->team = order[lo];
            return node;
        }
        int mid = (lo + hi) / 2;
        node->left = buildRange(order, lo, mid);
        node->right = buildRange(order, mid + 1, hi);
        node->matchId = nextId++;   //numbered after its children, so earlier rounds get lower numbers
        return node;
    }

    void destroy(BracketNode* node){
        if (node == nullptr)
            return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    BracketNode* findRec(BracketNode* node, int id) const{
        if (node == nullptr)
            return nullptr;
        if (node->matchId == id)
            return node;
        BracketNode* found = findRec(node->left, id);
        if (found != nullptr)
            return found;
        return findRec(node->right, id);
    }

    int heightRec(const BracketNode* node) const{
        if (node == nullptr)
            return 0;
        int l = heightRec(node->left);
        int r = heightRec(node->right);
        return 1 + (l > r ? l : r);
    }

public:
    BracketTree(){
        root = nullptr;
        nextId = 1;
    }

    ~BracketTree(){
        clear();
    }

    BracketTree(const BracketTree&) = delete;
    BracketTree& operator=(const BracketTree&) = delete;

    void clear(){
        destroy(root);
        root = nullptr;
        nextId = 1;
    }

    bool isEmpty() const{
        return root == nullptr;
    }

    const BracketNode* getRoot() const{
        return root;
    }

    //used by the file loader
    void setRoot(BracketNode* node){
        root = node;
    }

    int height() const{
        return heightRec(root);
    }

    /*
    Input: seeds: team indexes, seeds[0] is the best team, k: 2, 4 or 8
    Seeds are arranged so 1 plays k, 2 plays k-1,
    and the top two seeds can only meet in the final
    */
    void build(const int seeds[], int k){
        clear();
        int order[16];
        order[0] = 0;
        for (int len = 1; len < k; len *= 2){
            for (int i = len - 1; i >= 0; i--){
                int s = order[i];
                order[2 * i] = s;
                order[2 * i + 1] = (2 * len - 1) - s;
            }
        }
        int teams[16];
        for (int i = 0; i < k; i++)
            teams[i] = seeds[order[i]];
        root = buildRange(teams, 0, k - 1);
    }

    /*
    Input: id: knockout match number
    Output: that match's node, nullptr if not found
    O(k), recursive search of the whole tree in the worst case
    */
    BracketNode* findMatch(int id){
        if (id <= 0)
            return nullptr;
        return findRec(root, id);
    }
};
