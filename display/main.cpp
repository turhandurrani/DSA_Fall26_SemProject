//display - read-only SFML window for spectators and players
//it never writes to the data file. Every 2 seconds it checks the file's
//version number and reloads only when admin has saved something new
#include <SFML/Graphics.hpp>
#include <iostream>
#include "DataStore.h"
#include "Renderer.h"
#include "ScreenCycle.h"
#include "ScorerList.h"
#include "Sorts.h"

const std::string DATA_FILE = projectFile("tournament.dat");
const float POLL_SECONDS = 2.f;
const float CYCLE_SECONDS = 10.f;


/*
Input: t: freshly loaded tournament, standings, scorers: views to rebuild
Rebuilds the two structures that exist only for display:
the sorted standings array and the ordered scorer list
*/
static void buildViews(const Tournament& t, TeamRow standings[], ScorerList& scorers){
    t.fillRows(standings);
    if (t.teamCount > 1)
        mergeSort(standings, 0, t.teamCount - 1, byPoints);

    scorers.clear();
    for (int i = 0; i < t.teamCount; i++)
        for (const PlayerNode* p = t.teams[i].roster.first(); p != nullptr; p = p->next)
            if (p->data.goals > 0)
                scorers.insertSorted(p->data.name, t.teams[i].stats.name, p->data.goals);
}


int main(){
    sf::RenderWindow window(sf::VideoMode({1280u, 720u}), "Tournament Display");
    window.setFramerateLimit(30);

    sf::Font font;
    if (!font.openFromFile(projectFile("font.ttf"))){
        std::cerr<<"Could not open font.ttf. Run this from the project folder.\n";
        return 1;
    }
    Renderer renderer(window, font);

    Tournament* data = new Tournament;
    TeamRow standings[MAX_TEAMS];
    ScorerList scorers;
    bool hasData = false;
    bool firstPoll = true;
    ScreenCycle cycle(SCREEN_COUNT);    //circular list: last screen links to the first
    sf::Clock pollClock, cycleClock;

    while (window.isOpen()){
        while (const std::optional event = window.pollEvent()){
            if (event->is<sf::Event::Closed>())
                window.close();
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>()){
                if (key->code == sf::Keyboard::Key::Escape)
                    window.close();
            }
        }

        //poll: a clock decides when to look, so the window never freezes
        if (firstPoll || pollClock.getElapsedTime().asSeconds() >= POLL_SECONDS){
            firstPoll = false;
            pollClock.restart();
            int version = readVersion(DATA_FILE);
            if (version != -1 && (!hasData || version != data->version)){
                //load into a fresh object first, so if the file
                //turns out to be unreadable the old data stays on screen
                Tournament* fresh = new Tournament;
                if (loadTournament(*fresh, DATA_FILE)){
                    delete data;
                    data = fresh;
                    hasData = true;
                    buildViews(*data, standings, scorers);
                }
                else
                    delete fresh;
            }
        }

        //cycle: move to the next screen every 10 seconds
        if (cycleClock.getElapsedTime().asSeconds() >= CYCLE_SECONDS){
            cycleClock.restart();
            cycle.advance();
        }

        int screen = cycle.screen();
        if (!hasData)
            renderer.drawWaiting();
        else if (screen == 0)
            renderer.drawStandings(*data, standings, data->teamCount);
        else if (screen == 1)
            renderer.drawResults(*data);
        else if (screen == 2)
            renderer.drawFixtures(*data);
        else if (screen == 3)
            renderer.drawBracket(*data);
        else
            renderer.drawScorers(*data, scorers);
        window.display();
    }
    delete data;
    return 0;
}
