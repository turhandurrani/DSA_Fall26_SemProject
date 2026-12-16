//Renderer.h - draws the five screens
//it receives everything as const, so the compiler guarantees it only reads tournament data
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "DataStore.h"
#include "ScorerList.h"

const int SCREEN_COUNT = 5;
const int WAITING_SCREEN = SCREEN_COUNT;    //background index for "waiting for data"


class Renderer
{
    sf::RenderWindow& window;
    const sf::Font& font;

    //one background image per screen plus the waiting screen, loaded once.
    //the images already contain the header band and the row boxes, so those are
    //only drawn in code when an image is missing
    sf::Texture backgrounds[SCREEN_COUNT + 1];
    bool hasBackground[SCREEN_COUNT + 1];

    //small drawing helpers
    void text(const std::string& s, float x, float y, unsigned size, sf::Color color);
    void textRight(const std::string& s, float rightX, float y, unsigned size, sf::Color color);
    void box(float x, float y, float w, float h, sf::Color fill);
    void background(int index);
    void rowBox(int screen, float y, float h, int row);
    void frame(const Tournament& t, const std::string& title, int page);
    void emptyNote(const std::string& message);
    float drawBracketNode(const Tournament& t, const BracketNode* node, int depth,
                          int height, int& leafCounter, float leafGap);

public:
    Renderer(sf::RenderWindow& win, const sf::Font& f);

    void drawWaiting();
    void drawStandings(const Tournament& t, const TeamRow rows[], int n);
    void drawResults(const Tournament& t);
    void drawFixtures(const Tournament& t);
    void drawBracket(const Tournament& t);
    void drawScorers(const Tournament& t, const ScorerList& scorers);
};
