//main.cpp - admin console: shared helpers and the three role menus
#include <algorithm>
#include <filesystem>
#include <iostream>
#include "Features.h"
#include "Input.h"
using namespace std;


//saves the tournament and says whether it worked
void commit(Tournament& t){
    if (saveTournament(t, DATA_FILE))
        cout<<"  (saved, version "<<t.version<<")\n";
    else
        cout<<"  ERROR: could not write "<<DATA_FILE<<"\n";
}


/*
Input: prompt: text to show
Output: index of the typed team, -1 (with a message) if there is no such team
*/
int askTeam(const Tournament& t, const string& prompt){
    string name = readName(prompt);
    int index = t.findTeam(name);
    if (index == -1)
        cout<<"  No team called \""<<name<<"\".\n";
    return index;
}


//pre-order print: a match, then its two feeder branches indented below it
static void printNode(const Tournament& t, const BracketNode* node, int depth){
    if (node == nullptr)
        return;
    for (int i = 0; i < depth; i++)
        cout<<"    ";
    if (node->matchId == 0)     //leaf: a seeded team
        cout<<t.teams[node->team].stats.name<<"\n";
    else{
        cout<<"Match "<<node->matchId<<": ";
        if (node->team == -1)
            cout<<"not played yet\n";
        else{
            //winner's score first, so it never reads "won 2-3"
            int high = max(node->leftGoals, node->rightGoals);
            int low = min(node->leftGoals, node->rightGoals);
            cout<<t.teams[node->team].stats.name<<" won "<<high<<"-"<<low<<"\n";
        }
    }
    printNode(t, node->left, depth + 1);
    printNode(t, node->right, depth + 1);
}


void printBracket(const Tournament& t){
    if (t.bracket.isEmpty())
        cout<<"  No bracket has been built yet.\n";
    else
        printNode(t, t.bracket.getRoot(), 1);
}


static void adminMenu(Tournament& t){
    while (true){
        cout<<"\n--- Admin/Host ---\n"
            <<" 1. Tournament settings\n"
            <<" 2. Register a team\n"
            <<" 3. Look up a team\n"
            <<" 4. Manage a team's roster\n"
            <<" 5. Generate round-robin fixtures\n"
            <<" 6. Build knockout bracket\n"
            <<" 7. Show bracket\n"
            <<" 8. Rename a team\n"
            <<" 9. Remove a team\n"
            <<"10. Save now\n"
            <<" 0. Back\n";
        int choice = readInt("Choose: ", 0, 10);
        if (choice == 0)
            return;
        if (choice == 1)
            tournamentSettings(t);
        if (choice == 2)
            registerTeam(t);
        if (choice == 3)
            lookupTeam(t);
        if (choice == 4){
            int team = askTeam(t, "Team name: ");
            if (team != -1)
                manageRoster(t, team);
        }
        if (choice == 5)
            generateFixtures(t);
        if (choice == 6)
            buildBracket(t);
        if (choice == 7)
            printBracket(t);
        if (choice == 8)
            renameTeam(t);
        if (choice == 9)
            removeTeam(t);
        if (choice == 10)
            commit(t);
    }
}


static void scorekeeperMenu(Tournament& t){
    while (true){
        cout<<"\n--- Scorekeeper ---\n"
            <<" 1. Record next match result\n"
            <<" 2. Undo last result\n"
            <<" 3. Enter goal scorer\n"
            <<" 4. Record knockout result\n"
            <<" 5. Reschedule a match\n"
            <<" 6. Undo last reschedule\n"
            <<" 0. Back\n";
        int choice = readInt("Choose: ", 0, 6);
        if (choice == 0)
            return;
        if (choice == 1)
            recordResult(t);
        if (choice == 2)
            undoLastResult(t);
        if (choice == 3)
            enterScorer(t);
        if (choice == 4)
            recordKnockout(t);
        if (choice == 5)
            rescheduleMatch(t);
        if (choice == 6)
            undoReschedule(t);
    }
}


static void managerMenu(Tournament& t){
    if (t.teamCount == 0){
        cout<<"  No teams are registered yet.\n";
        return;
    }
    int team = askTeam(t, "Your team name: ");
    if (team == -1)
        return;
    while (true){
        cout<<"\n--- Team Manager: "<<t.teams[team].stats.name<<" ---\n"
            <<" 1. Manage my roster\n"
            <<" 2. Squad list by jersey number\n"
            <<" 3. Head-to-head\n"
            <<" 4. Team & player directory\n"
            <<" 5. Sort benchmark & complexity report\n"
            <<" 0. Back\n";
        int choice = readInt("Choose: ", 0, 5);
        if (choice == 0)
            return;
        if (choice == 1)
            manageRoster(t, team);
        if (choice == 2)
            squadList(t, team);
        if (choice == 3)
            headToHead(t);
        if (choice == 4)
            teamDirectory(t);
        if (choice == 5)
            sortComparison(t);
    }
}


int main(){
    Tournament* t = new Tournament;    //on the heap: it holds 16 teams and is large
    if (loadTournament(*t, DATA_FILE))
        cout<<"Loaded "<<DATA_FILE<<" ("<<t->teamCount<<" teams).\n";
    else if (filesystem::exists(DATA_FILE))
        cout<<DATA_FILE<<" could not be read. Starting a new tournament;\n"
            <<"the damaged file will be replaced on the next save.\n";
    else
        cout<<"No saved data found. Starting a new tournament.\n";

    while (true){
        cout<<"\n=== "<<t->sport<<" Tournament Manager ===\n"
            <<" 1. Admin/Host\n"
            <<" 2. Scorekeeper\n"
            <<" 3. Team Manager\n"
            <<" 0. Exit\n";
        int role = readInt("Who are you? ", 0, 3);
        if (role == 0)
            break;
        if (role == 1)
            adminMenu(*t);
        if (role == 2)
            scorekeeperMenu(*t);
        if (role == 3)
            managerMenu(*t);
    }
    delete t;
    return 0;
}
