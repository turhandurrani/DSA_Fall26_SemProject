//ScorerFeatures.cpp - Scorekeeper features: F6 to F9 and F14 (fixture rescheduler)
#include <algorithm>
#include <iostream>
#include "Features.h"
#include "Input.h"
#include "RescheduleStack.h"
#include "Sorts.h"
using namespace std;

/*
Input: m: a played match, sign: +1 to apply the result, -1 to take it back (undo)
Updates both teams' statistics
*/
static void applyResult(Tournament& t, const Match& m, int sign){
    TeamRow& home = t.teams[m.home].stats;
    TeamRow& away = t.teams[m.away].stats;
    home.played += sign;
    away.played += sign;
    home.goalsFor += sign * m.homeGoals;
    home.goalsAgainst += sign * m.awayGoals;
    away.goalsFor += sign * m.awayGoals;
    away.goalsAgainst += sign * m.homeGoals;

    if (m.homeGoals>m.awayGoals){     //home win
        home.won += sign;
        away.lost += sign;
        home.points += sign * t.winPoints;
    }
    else if (m.homeGoals<m.awayGoals){    //away win
        away.won += sign;
        home.lost += sign;
        away.points += sign * t.winPoints;
    }
    else{   //draw
        home.drawn += sign;
        away.drawn += sign;
        home.points += sign * t.drawPoints;
        away.points += sign * t.drawPoints;
    }
}


// F6: Record Match Result (dequeue, update array, push) 

void recordResult(Tournament& t){
    if (t.fixtures.isEmpty()){
        cout<<"  There are no league matches waiting.\n";
        return;
    }
    Match m = t.fixtures.peek();
    string home = t.teams[m.home].stats.name, away = t.teams[m.away].stats.name;
    cout<<"  Match "<<m.id<<": "<<home<<" vs "<<away<<"\n";
    m.homeGoals = readInt("  " + home + " score: ", 0, 99);
    m.awayGoals = readInt("  " + away + " score: ", 0, 99);

    t.fixtures.dequeue();
    applyResult(t, m, +1);
    t.results.push(m);
    commit(t);
}

// F7: Undo Last Result (pop) 

void undoLastResult(Tournament& t){
    if (t.results.isEmpty()){
        cout<<"  There is nothing to undo.\n";
        return;
    }
    if (!t.bracket.isEmpty()){
        cout<<"  The bracket is built, so league results are final.\n";
        return;
    }
    Match m = t.results.pop();
    applyResult(t, m, -1);
    m.homeGoals = m.awayGoals = 0;
    t.fixtures.pushFront(m);    //it becomes the next match again
    cout<<"  Undone: "<<t.teams[m.home].stats.name<<" vs "
        <<t.teams[m.away].stats.name<<". Scorer goals are not changed.\n";
    commit(t);
}

// F8: Goal Scorer Entry (linked list search) 

void enterScorer(Tournament& t){
    int team = askTeam(t, "Team name: ");
    if (team == -1)
        return;
    int jersey = readInt("Jersey number: ", 1, 99);
    Player* p = t.teams[team].roster.findByJersey(jersey);
    if (p == nullptr){
        cout<<"  No player wears that number in this team.\n";
        return;
    }
    p->goals += readInt("Goals to add (1-20): ", 1, 20);
    cout<<"  "<<p->name<<" now has "<<p->goals<<" goals.\n";
    commit(t);
}

// F9: Advance Knockout Winner (recursive tree search) 

//a match is ready when both of its children have a team decided
static bool isReady(const BracketNode* node){
    return node->matchId != 0 && node->team == -1 &&
           node->left->team != -1 && node->right->team != -1;
}

/*
Input: node: subtree to search
Output: how many matches are ready to play (each one is printed)
*/
static int listReady(const Tournament& t, const BracketNode* node){
    if (node == nullptr || node->matchId == 0)  //base case: empty or a leaf
        return 0;
    int count = listReady(t, node->left) + listReady(t, node->right);
    if (isReady(node)){
        cout<<"  Match "<<node->matchId<<": "
            <<t.teams[node->left->team].stats.name<<" vs "
            <<t.teams[node->right->team].stats.name<<"\n";
        count++;
    }
    return count;
}

void recordKnockout(Tournament& t){
    if (t.bracket.isEmpty()){
        cout<<"  No bracket has been built yet.\n";
        return;
    }
    cout<<"  Matches ready to play:\n";
    if (listReady(t, t.bracket.getRoot()) == 0){
        cout<<"  None. The knockout stage is finished.\n";
        return;
    }
    BracketNode* node = t.bracket.findMatch(readInt("Match number: ", 1, 15));
    if (node == nullptr || !isReady(node)){
        cout<<"  That match is not ready to be played.\n";
        return;
    }
    string a = t.teams[node->left->team].stats.name;
    string b = t.teams[node->right->team].stats.name;
    int ga = readInt("  " + a + " score: ", 0, 99);
    int gb = readInt("  " + b + " score: ", 0, 99);
    if (ga == gb){
        cout<<"  A knockout match needs a winner. Enter the score after "
              "extra time or penalties.\n";
        return;
    }
    node->leftGoals = ga;
    node->rightGoals = gb;
    //setting the winner here feeds the parent match:
    //the parent reads its two teams from its children's "team" values
    node->team = (ga > gb) ? node->left->team : node->right->team;
    cout<<"  "<<t.teams[node->team].stats.name<<" won "<<max(ga, gb)<<"-"<<min(ga, gb)
        <<(node == t.bracket.getRoot() ? " and are the champions!\n" : " and go through.\n");
    commit(t);
}

// F14: Fixture Rescheduler (queue -> array, bubble sort, rebuild queue) 
//a queue can only be read from the front, so to move one match the whole queue is
//emptied into an array, the day is changed, the array is bubble sorted by day,
//and the queue is rebuilt in the new order.
//every change is pushed onto an array based stack so it can be undone.
//the history lasts while admin is open, it is not saved to the file

static RescheduleStack rescheduleHistory;

/*
Input: id: match to move, newDay: its new day
Output: the match's old day, -1 if it is not waiting to be played
*/
static int setMatchDay(Tournament& t, int id, int newDay){
    Match all[MAX_MATCHES];
    int n = 0;
    while (!t.fixtures.isEmpty())
        all[n++] = t.fixtures.dequeue();

    int oldDay = -1;
    for (int i = 0; i<n; i++){
        if (all[i].id == id){
            oldDay = all[i].day;
            all[i].day = newDay;
        }
    }
    if (oldDay != -1)
        bubbleSort(all, n, matchByDay);
    for (int i = 0; i<n; i++)     //rebuild the queue
        t.fixtures.enqueue(all[i]);
    return oldDay;
}

static void printNextMatch(const Tournament& t){
    if (t.fixtures.isEmpty())
        return;
    cout<<"  Next match is now "<<t.teams[t.fixtures.peek().home].stats.name
        <<" vs "<<t.teams[t.fixtures.peek().away].stats.name<<".\n";
}

void rescheduleMatch(Tournament& t){
    if (t.fixtures.isEmpty()){
        cout<<"  There are no league matches waiting.\n";
        return;
    }
    cout<<"  Upcoming matches:\n";
    for (const QueueNode* q = t.fixtures.front(); q != nullptr; q = q->next)
        cout<<"  Match "<<q->data.id<<"  day "<<q->data.day<<": "
            <<t.teams[q->data.home].stats.name<<" vs "
            <<t.teams[q->data.away].stats.name<<"\n";

    int id = readInt("Match number to move: ", 1, 9999);
    bool waiting = false;
    for (const QueueNode* q = t.fixtures.front(); q != nullptr; q = q->next)
        if (q->data.id == id)
            waiting = true;
    if (!waiting){
        cout<<"  That match is not waiting to be played.\n";
        return;
    }
    int newDay = readInt("New day (1-365): ", 1, 365);
    int oldDay = setMatchDay(t, id, newDay);
    if (!rescheduleHistory.push(Reschedule{id, oldDay}))
        cout<<"  (Undo history is full, so this change cannot be undone.)\n";
    printNextMatch(t);
    commit(t);
}

void undoReschedule(Tournament& t){
    if (rescheduleHistory.isEmpty()){
        cout<<"  There is no reschedule to undo.\n";
        return;
    }
    Reschedule last = rescheduleHistory.pop();
    if (setMatchDay(t, last.matchId, last.oldDay) == -1){
        cout<<"  Match "<<last.matchId<<" has already been played, so its day "
            <<"cannot be changed back.\n";
        return;
    }
    cout<<"  Match "<<last.matchId<<" is back on day "<<last.oldDay<<".\n";
    printNextMatch(t);
    commit(t);
}
