//Models.h - plain data records shared by admin and display
#pragma once
#include <string>

const int MAX_TEAMS = 16;     //biggest tournament supported
const int MAX_PLAYERS = 25;   //biggest squad per team
const int MAX_MATCHES = MAX_TEAMS * (MAX_TEAMS - 1) / 2;   //full round robin


struct Player{
    std::string name;
    int jersey = 0;
    int goals = 0;
};


//one row of the standings table
struct TeamRow{
    std::string name;
    int played = 0, won = 0, drawn = 0, lost = 0;
    int goalsFor = 0, goalsAgainst = 0, points = 0;

    int goalDiff() const{
        return goalsFor - goalsAgainst;
    }
};


//a league match, home and away are positions in the team array
struct Match{
    int id = 0;
    int home = -1, away = -1;
    int homeGoals = 0, awayGoals = 0;
    int day = 0;    //match day, 0 means no date set
};
