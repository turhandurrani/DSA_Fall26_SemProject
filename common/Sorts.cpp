#include "Sorts.h"

SortCounter sortCounter = {0, 0};

// team rules: 
//points, then goal difference, then goals scored, then name
bool byPoints(const TeamRow& a, const TeamRow& b){
    if (a.points != b.points)
        return a.points > b.points;
    if (a.goalDiff() != b.goalDiff())
        return a.goalDiff() > b.goalDiff();
    if (a.goalsFor != b.goalsFor)
        return a.goalsFor > b.goalsFor;
    return a.name < b.name;
}
bool byGoalsFor(const TeamRow& a, const TeamRow& b){
    return a.goalsFor > b.goalsFor;
}
bool byGoalsAgainst(const TeamRow& a, const TeamRow& b){
    return a.goalsAgainst < b.goalsAgainst;
}
bool byWins(const TeamRow& a, const TeamRow& b){
    return a.won > b.won;
}
bool byName(const TeamRow& a, const TeamRow& b){
    return a.name < b.name;
}

// player rules:
bool playerByName(const PlayerRow& a, const PlayerRow& b){
    return a.name < b.name;
}

//most goals first, ties A to Z
bool playerByGoals(const PlayerRow& a, const PlayerRow& b){
    if (a.goals != b.goals)
        return a.goals > b.goals;
    return a.name < b.name;
}
bool playerByJersey(const Player& a, const Player& b){
    return a.jersey < b.jersey;
}

// match rules:

//after one fixture's day changes the queue is almost in order,
//which is where bubble sort with early exit stops after very few passes
bool matchByDay(const Match& a, const Match& b){
    if (a.day != b.day)
        return a.day < b.day;
    return a.id < b.id;
}

// using binary search to find player
// searches using jersey number

//each call halves the range, so it takes O(log n) steps instead of O(n)
static int binarySearchRec(const Player a[], int lo, int hi, int jersey){
    if (lo > hi)    //base case: range is empty
        return -1;
    int mid = (lo + hi) / 2;
    if (a[mid].jersey == jersey)
        return mid;
    if (a[mid].jersey < jersey)
        return binarySearchRec(a, mid + 1, hi, jersey);    //search the right half
    return binarySearchRec(a, lo, mid - 1, jersey);        //search the left half
}

int binarySearchJersey(const Player a[], int n, int jersey){
    return binarySearchRec(a, 0, n - 1, jersey);
}
