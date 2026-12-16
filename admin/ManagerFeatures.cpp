//ManagerFeatures.cpp - Team Manager features: F10 to F13
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "Features.h"
#include "Graph.h"
#include "Input.h"
#include "Sorts.h"
using namespace std;


// F10: Squad List by Jersey Number (bubble sort + binary search) 
//squads are small and usually entered almost in order,
//which is the one case where bubble sort with early exit does well

/*
Input: team: index of the manager's team
Prints the squad by jersey, then finds numbers by binary search until 0 is typed
*/
void squadList(const Tournament& t, int team){
    Player squad[MAX_PLAYERS];
    int n = 0;
    for (const PlayerNode* p = t.teams[team].roster.first(); p != nullptr; p = p->next)
        squad[n++] = p->data;   //copy the list into an array
    if (n == 0){
        cout<<"  The squad is empty.\n";
        return;
    }
    bubbleSort(squad, n, playerByJersey);
    for (int i = 0; i<n; i++)
        cout<<"  #"<<setw(2)<<squad[i].jersey<<"  "<<left<<setw(24)
            <<squad[i].name<<right<<" goals: "<<squad[i].goals<<"\n";

    //the array is now sorted by jersey, so a number is found
    //by binary search in O(log n) instead of walking the whole list
    while (true){
        int jersey = readInt("  Find a jersey number (0 to stop): ", 0, 99);
        if (jersey == 0)
            return;
        int at = binarySearchJersey(squad, n, jersey);
        if (at == -1)
            cout<<"  No player wears #"<<jersey<<".\n";
        else
            cout<<"  #"<<jersey<<" is "<<squad[at].name<<" ("<<squad[at].goals<<" goals).\n";
    }
}


// F11: Head-to-Head Lookup (stack walk + graph BFS)

void headToHead(const Tournament& t){
    int from = askTeam(t, "First team: ");
    if (from == -1)
        return;
    int to = askTeam(t, "Second team: ");
    if (to == -1)
        return;
    if (from == to){
        cout<<"  Choose two different teams.\n";
        return;
    }

    //past meetings: walk the results stack, newest first
    const string& nameA = t.teams[from].stats.name;
    const string& nameB = t.teams[to].stats.name;
    int winsA = 0, winsB = 0, draws = 0, meetings = 0;
    cout<<"  Past results between "<<nameA<<" and "<<nameB<<":\n";
    for (const StackNode* r = t.results.top(); r != nullptr; r = r->next){
        const Match& m = r->data;
        bool sameTeams = (m.home == from && m.away == to) || (m.home == to && m.away == from);
        if (!sameTeams)
            continue;
        meetings++;
        cout<<"    Match "<<m.id<<": "<<t.teams[m.home].stats.name<<" "
            <<m.homeGoals<<"-"<<m.awayGoals<<" "<<t.teams[m.away].stats.name<<"\n";
        int goalsA = (m.home == from) ? m.homeGoals : m.awayGoals;
        int goalsB = (m.home == from) ? m.awayGoals : m.homeGoals;
        if (goalsA > goalsB)
            winsA++;
        else if (goalsB > goalsA)
            winsB++;
        else
            draws++;
    }
    if (meetings == 0)
        cout<<"    They have not played each other yet.\n";
    else
        cout<<"    Record: "<<nameA<<" "<<winsA<<" wins, "<<nameB<<" "
            <<winsB<<" wins, "<<draws<<" draws.\n";

    //chain of wins: build the graph from the results stack (winner -> loser)
    H2HGraph graph;
    for (const StackNode* r = t.results.top(); r != nullptr; r = r->next){
        const Match& m = r->data;
        if (m.homeGoals > m.awayGoals)
            graph.addEdge(m.home, m.away);
        if (m.awayGoals > m.homeGoals)
            graph.addEdge(m.away, m.home);
    }
    int path[MAX_TEAMS];
    int len = graph.findPath(from, to, path);
    if (len == 0){
        cout<<"  No chain of wins leads from "<<nameA<<" to "<<nameB<<".\n";
        return;
    }
    cout<<"  Shortest chain of wins: ";
    for (int i = 0; i < len; i++){
        if (i > 0)
            cout<<" beat ";
        cout<<t.teams[path[i]].stats.name;
    }
    cout<<"\n";
}

// F12: Team Directory Listing (quick sort + paging) 
const int PAGE_SIZE = 10;
/*
Input: shown: rows printed so far, total: rows in the list
Output: true to show the next page, false to stop
*/
static bool nextPage(int shown, int total){
    int pages = (total + PAGE_SIZE - 1) / PAGE_SIZE;
    int page = (shown + PAGE_SIZE - 1) / PAGE_SIZE;
    cout<<"  Page "<<page<<" of "<<pages<<"\n";
    if (shown >= total)
        return false;
    return readInt("  1. Next page  0. Stop: ", 0, 1) == 1;
}

static void listTeams(const Tournament& t){
    cout<<"  Order by: 1. Name  2. Points  3. Goals scored  4. Fewest conceded  5. Wins\n";
    int key = readInt("  Choose: ", 1, 5);
    RowBefore rule = byName;
    if (key == 2)
        rule = byPoints;
    if (key == 3)
        rule = byGoalsFor;
    if (key == 4)
        rule = byGoalsAgainst;
    if (key == 5)
        rule = byWins;

    TeamRow rows[MAX_TEAMS];
    t.fillRows(rows);   //sort a copy, never the real data
    quickSort(rows, 0, t.teamCount - 1, rule);

    int shown = 0;
    do{
        cout<<"  "<<left<<setw(4)<<"#"<<setw(24)<<"Team"<<right<<setw(4)
            <<"P"<<setw(4)<<"W"<<setw(4)<<"D"<<setw(4)<<"L"<<setw(5)
            <<"GF"<<setw(5)<<"GA"<<setw(5)<<"Pts"<<"\n";
        for (int end = shown + PAGE_SIZE; shown < end && shown < t.teamCount; shown++){
            const TeamRow& r = rows[shown];
            cout<<"  "<<left<<setw(4)<<shown + 1<<setw(24)<<r.name<<right
                <<setw(4)<<r.played<<setw(4)<<r.won<<setw(4)<<r.drawn
                <<setw(4)<<r.lost<<setw(5)<<r.goalsFor<<setw(5)
                <<r.goalsAgainst<<setw(5)<<r.points<<"\n";
        }
    } while (nextPage(shown, t.teamCount));
}

static void listPlayers(const Tournament& t){
    //copy every player from every team's linked list into one array
    PlayerRow rows[MAX_TEAMS * MAX_PLAYERS];
    int n = 0;
    for (int i = 0; i < t.teamCount; i++)
        for (const PlayerNode* p = t.teams[i].roster.first(); p != nullptr; p = p->next)
            rows[n++] = PlayerRow{p->data.name, t.teams[i].stats.name, p->data.jersey,
                                  p->data.goals};
    if (n == 0){
        cout<<"  No players are registered yet.\n";
        return;
    }
    cout<<"  Order by: 1. Name  2. Goals\n";
    PlayerBefore rule = readInt("  Choose: ", 1, 2) == 1 ? playerByName : playerByGoals;
    quickSort(rows, 0, n - 1, rule);

    int shown = 0;
    do{
        cout<<"  "<<left<<setw(4)<<"#"<<setw(24)<<"Player"<<setw(24)
            <<"Team"<<right<<setw(6)<<"Shirt"<<setw(7)<<"Goals"<<"\n";
        for (int end = shown + PAGE_SIZE; shown < end && shown < n; shown++)
            cout<<"  "<<left<<setw(4)<<shown + 1<<setw(24)<<rows[shown].name
                <<setw(24)<<rows[shown].team<<right<<setw(6)<<rows[shown].jersey
                <<setw(7)<<rows[shown].goals<<"\n";
    } while (nextPage(shown, n));
}

void teamDirectory(const Tournament& t){
    int kind = readInt("  List 1. Teams  2. Players: ", 1, 2);
    if (kind == 1)
        listTeams(t);
    else
        listPlayers(t);
}

// F13: Sort Benchmark & Complexity Report (time complexity analysis) 
//runs all five sorts on the same data and prints how many comparisons and moves
//each one really made, and how long it took, next to its Big-O.
//the real tournament is small (at most 16 teams), so the report also generates
//larger player lists where the O(n^2) vs O(n log n) gap shows

/*
Input: s: which sort (0-4), data: unsorted input, n: size, before: ordering rule
Sorts a copy of data and prints one table line
*/
template <typename T>
static void benchmarkOne(int s, const T data[], int n, bool (*before)(const T&, const T&)){
    static const char* names[5] = {"Bubble", "Insertion", "Selection", "Quick", "Merge"};
    static const char* best[5] = {"O(n)", "O(n)", "O(n^2)", "O(n log n)", "O(n log n)"};
    static const char* worst[5] = {"O(n^2)", "O(n^2)", "O(n^2)", "O(n^2)", "O(n log n)"};

    T* rows = new T[n];
    for (int i = 0; i < n; i++)     //same unsorted input every time
        rows[i] = data[i];
    sortCounter = {0, 0};
    auto start = chrono::steady_clock::now();
    if (s == 0)
        bubbleSort(rows, n, before);
    if (s == 1)
        insertionSort(rows, n, before);
    if (s == 2)
        selectionSort(rows, n, n, before);
    if (s == 3)
        quickSort(rows, 0, n - 1, before);
    if (s == 4)
        mergeSort(rows, 0, n - 1, before);
    double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - start).count();
    delete[] rows;

    cout<<"  "<<left<<setw(11)<<names[s]<<right<<setw(13)
        <<sortCounter.comparisons<<setw(12)<<sortCounter.moves<<setw(10)
        <<fixed<<setprecision(2)<<ms<<"   "<<left<<setw(12)<<best[s]
        <<worst[s]<<"\n"<<right;
}

/*
Input: title: table heading, data: unsorted input, n: size, before: ordering rule
Prints one table: all five sorts on the same data
*/
template <typename T>
static void benchmarkTable(const string& title, const T data[], int n,
                           bool (*before)(const T&, const T&)){
    cout<<"\n  "<<title<<" (n = "<<n<<")\n";
    cout<<"  "<<left<<setw(11)<<"Sort"<<right<<setw(13)<<"Comparisons"
        <<setw(12)<<"Moves"<<setw(10)<<"ms"<<"   "<<left<<setw(12)
        <<"Best"<<"Worst\n"<<right;
    for (int s = 0; s < 5; s++)
        benchmarkOne(s, data, n, before);
    cout<<"  For reference: n^2 = "<<(long)n * n<<", n log2 n = "
        <<(long)(n * log2((double)n))<<"\n";
}

void sortComparison(const Tournament& t){
    //1. the real teams, in league order
    if (t.teamCount >= 2){
        TeamRow rows[MAX_TEAMS];
        t.fillRows(rows);
        benchmarkTable("Real teams sorted by points", rows, t.teamCount, byPoints);
    }
    else
        cout<<"  (Fewer than 2 teams, so the real-team table is skipped.)\n";

    //2. every real player, by goals
    PlayerRow* players = new PlayerRow[MAX_TEAMS * MAX_PLAYERS];
    int n = 0;
    for (int i = 0; i<t.teamCount; i++)
        for (const PlayerNode* p = t.teams[i].roster.first(); p != nullptr; p = p->next)
            players[n++] = PlayerRow{p->data.name, t.teams[i].stats.name, p->data.jersey,
                                     p->data.goals};
    if (n >= 2)
        benchmarkTable("Real players sorted by goals", players, n, playerByGoals);
    delete[] players;

    //3. generated players of growing size
    //a fixed seed gives the same data every run, so runs can be compared
    cout<<"\n  Generating larger player lists. The 5000 run can take a few seconds.\n";
    const int sizes[3] = {100, 1000, 5000};
    srand(222);
    for (int k = 0; k < 3; k++){
        int size = sizes[k];
        PlayerRow* gen = new PlayerRow[size];
        for (int i = 0; i < size; i++){
            gen[i].name = "Player" + to_string(i + 1);
            gen[i].team = "Generated";
            gen[i].jersey = 1 + rand() % 99;
            gen[i].goals = rand() % 50;
        }
        benchmarkTable("Generated players sorted by goals", gen, size, playerByGoals);
        delete[] gen;
    }
    cout<<"\n  Bubble, insertion and selection grow with n^2; quick and merge with\n"
          "  n log n. Compare the counts above with the two reference values.\n";
    cout<<defaultfloat;     //undo "fixed" for later output
}
