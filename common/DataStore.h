//DataStore.h - the whole tournament in memory, plus saving and loading it
//both admin and display include this, so they agree on the file format
#pragma once
#include <string>
#include "Models.h"
#include "LinkedList.h"
#include "HashMap.h"
#include "Queue.h"
#include "Stack.h"
#include "BracketTree.h"


struct Team
{
    TeamRow stats;
    PlayerList roster;
};


class Tournament
{
public:
    std::string sport;
    int winPoints, drawPoints;
    int version;            //+1 on every save
    int nextMatchId;
    bool fixturesMade;

    Team teams[MAX_TEAMS];  //array: fast access by index
    int teamCount;
    HashMap teamIndex;      //team name -> index in teams[]
    MatchQueue fixtures;    //matches still to play
    MatchStack results;     //matches played, newest on top
    BracketTree bracket;    //knockout stage

    Tournament();
    void clear();
    int findTeam(const std::string& name) const;   //-1 if not found
    void fillRows(TeamRow rows[]) const;           //copy stats for sorting
    void removeTeam(int index);
};


/*
Input: t: tournament to save, path: data file
Output: true if saved
Writes a temp file, then renames it over the real file,
so a reader never sees a half-written file. Also increases t.version
*/
bool saveTournament(Tournament& t, const std::string& path);

/*
Input: t: tournament to fill, path: data file
Output: true if loaded. On false, t is left empty (never half loaded)
*/
bool loadTournament(Tournament& t, const std::string& path);

/*
Input: name: a file in the project folder (the folder holding font.ttf)
Output: path to it, whether started from the project folder or from build/
so admin and display always share the same tournament.dat
*/
std::string projectFile(const std::string& name);

/*
Input: path: data file
Output: version on its first line, -1 if missing or invalid
*/
int readVersion(const std::string& path);
