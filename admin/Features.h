//Features.h - every menu action in admin, grouped by user type
#pragma once
#include <string>
#include "DataStore.h"

const std::string DATA_FILE = projectFile("tournament.dat");

//shared helpers (main.cpp)
void commit(Tournament& t);                                   //save to file
int askTeam(const Tournament& t, const std::string& prompt);  //index or -1
void printBracket(const Tournament& t);

//Admin/Host (AdminFeatures.cpp)
void tournamentSettings(Tournament& t);
void registerTeam(Tournament& t);
void removeTeam(Tournament& t);
void renameTeam(Tournament& t);
void lookupTeam(const Tournament& t);
void manageRoster(Tournament& t, int team);     //also used by Team Manager
void generateFixtures(Tournament& t);
void buildBracket(Tournament& t);

//Scorekeeper (ScorerFeatures.cpp)
void recordResult(Tournament& t);
void undoLastResult(Tournament& t);
void enterScorer(Tournament& t);
void recordKnockout(Tournament& t);
void rescheduleMatch(Tournament& t);
void undoReschedule(Tournament& t);

//Team Manager (ManagerFeatures.cpp)
void squadList(const Tournament& t, int team);
void headToHead(const Tournament& t);
void teamDirectory(const Tournament& t);
void sortComparison(const Tournament& t);
