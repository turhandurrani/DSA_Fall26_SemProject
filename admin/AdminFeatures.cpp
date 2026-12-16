//AdminFeatures.cpp - Admin/Host features: settings, F1 to F4, remove and rename team
#include <iomanip>
#include <iostream>
#include "Features.h"
#include "Input.h"
#include "Sorts.h"
using namespace std;


//sport name and points, locked once a result exists so points stay consistent
void tournamentSettings(Tournament& t){
    if (t.results.size() > 0){
        cout<<"  Settings are locked once results have been recorded.\n";
        return;
    }
    t.sport = readName("Sport name: ");
    t.winPoints = readInt("Points for a win (1-10): ", 1, 10);
    t.drawPoints = readInt("Points for a draw (0-" + to_string(t.winPoints) + "): ",
                           0, t.winPoints);
    commit(t);
}


// F1: Team Registration & Lookup 
void registerTeam(Tournament& t){
    if (t.fixturesMade){
        cout<<"  Fixtures already exist, so no more teams can join.\n";
        return;
    }
    if (t.teamCount == MAX_TEAMS){
        cout<<"  The tournament is full ("<<MAX_TEAMS<<" teams).\n";
        return;
    }
    string name = readName("New team name: ");
    if (t.findTeam(name) != -1){    //duplicate check through the hash map
        cout<<"  A team with that name already exists.\n";
        return;
    }
    t.teams[t.teamCount].stats = TeamRow();
    t.teams[t.teamCount].stats.name = name;
    t.teamIndex.insert(name, t.teamCount);
    t.teamCount++;
    cout<<"  Registered "<<name<<" (team "<<t.teamCount<<" of "<<MAX_TEAMS<<").\n";
    commit(t);
}

//only before fixtures exist, since matches store teams by their array position
void removeTeam(Tournament& t){
    if (t.fixturesMade){
        cout<<"  Fixtures already exist, cannot remove team now.\n";
        return;
    }
    if (t.teamCount == 0){
        cout<<"  No teams exist.\n";
        return;
    }
    string name = readName("Team to remove: ");
    int teamIndex = t.findTeam(name);
    if (teamIndex == -1){
        cout<<"  Team does not exist.\n";
        return;
    }
    string removedTeamName = t.teams[teamIndex].stats.name;    //stored spelling, not what was typed
    t.removeTeam(teamIndex);
    cout<<"  Team "<<removedTeamName<<" has successfully been removed.\n";
    commit(t);
}

//the team keeps its slot, so only its hash entry changes
void renameTeam(Tournament& t){
    int i = askTeam(t, "Team to rename: ");
    if (i == -1)
        return;
    string newName = readName("New name: ");
    int other = t.findTeam(newName);
    if (other != -1 && other != i){     //same team is fine (e.g. a case change)
        cout<<"  A team with that name already exists.\n";
        return;
    }
    t.teamIndex.remove(t.teams[i].stats.name);
    t.teamIndex.insert(newName, i);
    cout<<"  "<<t.teams[i].stats.name<<" is now "<<newName<<".\n";
    t.teams[i].stats.name = newName;
    commit(t);
}

void lookupTeam(const Tournament& t){
    int i = askTeam(t, "Team name: ");
    if (i == -1)
        return;
    const TeamRow& s = t.teams[i].stats;
    cout<<"  "<<s.name<<": played "<<s.played<<", won "<<s.won
        <<", drawn "<<s.drawn<<", lost "<<s.lost<<", goals "<<s.goalsFor
        <<"-"<<s.goalsAgainst<<", points "<<s.points<<", squad of "
        <<t.teams[i].roster.size()<<"\n";
}

// F2: Player Roster Management (linked list) 

static void printRoster(const Team& team){
    if (team.roster.size() == 0){
        cout<<"  The squad is empty.\n";
        return;
    }
    for (const PlayerNode* p = team.roster.first(); p != nullptr; p = p->next)
        cout<<"  #"<<setw(2)<<p->data.jersey<<"  "<<left<<setw(24)
            <<p->data.name<<right<<" goals: "<<p->data.goals<<"\n";
}

/*
Input: team: index of the team whose roster is edited
 it loops until the user picks Back
*/
void manageRoster(Tournament& t, int team){
    PlayerList& roster = t.teams[team].roster;
    while (true){
        cout<<"\n  Roster of "<<t.teams[team].stats.name<<" ("<<roster.size()<<" players)\n"
            <<"  1. Add player  2. Remove player  3. List  4. Edit player  0. Back\n";
        int choice = readInt("  Choose: ", 0, 4);
        if (choice == 0)
            return;

        if (choice == 1){
            if (roster.size() == MAX_PLAYERS){
                cout<<"  The squad is full.\n";
                continue;
            }
            Player p;
            p.name = readName("  Player name: ");
            p.jersey = readInt("  Jersey number (1-99): ", 1, 99);
            if (roster.findByJersey(p.jersey) != nullptr){
                cout<<"  That jersey number is already taken.\n";
                continue;
            }
            roster.addBack(p);
            commit(t);
        }

        if (choice == 2){
            int jersey = readInt("  Jersey number to remove: ", 1, 99);
            if (roster.removeByJersey(jersey))
                commit(t);
            else
                cout<<"  No player wears that number.\n";
        }

        if (choice == 3)
            printRoster(t.teams[team]);

        if (choice == 4){
            int jersey = readInt("  Jersey number of the player to edit: ", 1, 99);
            Player* p = roster.findByJersey(jersey);    //linked list search
            if (p == nullptr){
                cout<<"  No player wears that number.\n";
                continue;
            }
            string newName = readName("  New name: ");
            int newJersey = readInt("  New jersey number (1-99): ", 1, 99);
            if (newJersey != jersey && roster.findByJersey(newJersey) != nullptr){
                cout<<"  That jersey number is already taken.\n";
                continue;
            }
            p->name = newName;
            p->jersey = newJersey;
            commit(t);
        }
    }
}

// F3: Round-Robin Fixture Generation (array + queue)
/*
method: keep slot 0 fixed and rotate the others one place each round.
Pair the first slot with the last, the second with the second last...
After n-1 rounds every team has met every other team
*/
void generateFixtures(Tournament& t){
    if (t.fixturesMade){
        cout<<"  Fixtures have already been generated.\n";
        return;
    }
    if (t.teamCount < 2){
        cout<<"  Register at least 2 teams first.\n";
        return;
    }
    int slots[MAX_TEAMS + 1];
    int n = t.teamCount;
    for (int i = 0; i < n; i++)
        slots[i] = i;
    if (n % 2 == 1)     //odd number of teams: -1 means "rest this round"
        slots[n++] = -1;

    for (int round = 0; round < n - 1; round++){
        for (int i = 0; i < n / 2; i++){
            int a = slots[i], b = slots[n - 1 - i];
            if (a == -1 || b == -1)
                continue;
            Match m;
            m.id = t.nextMatchId++;
            m.home = (round % 2 == 0) ? a : b;  //alternate home and away
            m.away = (round % 2 == 0) ? b : a;
            m.day = round + 1;                  //one round per match day
            t.fixtures.enqueue(m);
        }
        //rotate every slot except slot 0 one place right
        int last = slots[n - 1];
        for (int i = n - 1; i > 1; i--)
            slots[i] = slots[i - 1];
        slots[1] = last;
    }
    t.fixturesMade = true;
    cout<<"  Created "<<t.fixtures.size()<<" matches.\n";
    commit(t);
}
// F4: Knockout Bracket Build (selection sort + recursive tree)

void buildBracket(Tournament& t){
    if (!t.fixturesMade || !t.fixtures.isEmpty()){
        cout<<"  Finish all league matches before building the bracket.\n";
        return;
    }
    if (!t.bracket.isEmpty()){
        cout<<"  The bracket has already been built.\n";
        return;
    }
    int k = 0;
    while (k != 2 && k != 4 && k != 8){
        k = readInt("How many teams qualify (2, 4 or 8)? ", 2, 8);
        if (k != 2 && k != 4 && k != 8)
            cout<<"  Only 2, 4 or 8 are allowed.\n";
        else if (k > t.teamCount){
            cout<<"  There are only "<<t.teamCount<<" teams.\n";
            k = 0;
        }
    }
    //only the top k places matter, so k passes of selection sort are enough
    TeamRow rows[MAX_TEAMS];
    t.fillRows(rows);
    selectionSort(rows, t.teamCount, k, byPoints);

    int seeds[8];
    for (int i = 0; i < k; i++){
        seeds[i] = t.findTeam(rows[i].name);
        cout<<"  Seed "<<i + 1<<": "<<rows[i].name<<"\n";
    }
    t.bracket.build(seeds, k);
    printBracket(t);
    commit(t);
}
