#include "Renderer.h"
#include <algorithm>
#include <iostream>

//colours used on every screen
static const sf::Color BACKGROUND(19, 39, 29);    //pitch green page
static const sf::Color PANEL(25, 47, 37);         //header band and boxes
static const sf::Color PANEL_ALT(23, 43, 34);     //alternate rows
static const sf::Color LINE(42, 65, 54);          //hairlines and inactive dots
static const sf::Color STRIPE(255, 255, 255, 9);  //faint tint on alternate rows
static const sf::Color ACCENT(163, 214, 178);     //points, scores, current page
static const sf::Color GOLD(201, 162, 75);        //leader, next match, champion
static const sf::Color WHITE(236, 232, 220);      //main text (warm off-white)
static const sf::Color MUTED(138, 158, 146);      //labels and secondary text

//background images
static const char* BACKGROUND_FILES[SCREEN_COUNT + 1] = {
    "display/backgrounds/standings.png", "display/backgrounds/results.png",
    "display/backgrounds/fixtures.png",  "display/backgrounds/bracket.png",
    "display/backgrounds/scorers.png",   "display/backgrounds/waiting.png"};

static const char* TITLES[SCREEN_COUNT] = {"Standings", "Recent Results",
                                           "Upcoming Fixtures", "Knockout Bracket",
                                           "Top Scorers"};

//layout, matches the boxes in the background images
static const float LEFT = 80.f;       //left margin
static const float WIDTH = 1120.f;    //content width
static const float TOP = 120.f;       //y where the first row starts
static const int MAX_ROWS = 10;       //rows that fit on one screen


Renderer::Renderer(sf::RenderWindow& win, const sf::Font& f) : window(win), font(f){
    for (int i = 0; i <= SCREEN_COUNT; i++){
        hasBackground[i] = backgrounds[i].loadFromFile(projectFile(BACKGROUND_FILES[i]));
        if (!hasBackground[i])
            std::cerr<<"Note: "<<BACKGROUND_FILES[i]<<" not found, drawing plain shapes.\n";
    }
}


//helpers

void Renderer::text(const std::string& s, float x, float y, unsigned size, sf::Color color){
    sf::Text label(font, s, size);
    label.setFillColor(color);
    label.setPosition({x, y});
    window.draw(label);
}


//like text(), but rightX is where the text ends
void Renderer::textRight(const std::string& s, float rightX, float y, unsigned size,
                         sf::Color color){
    sf::Text label(font, s, size);
    label.setFillColor(color);
    label.setPosition({rightX - label.getLocalBounds().size.x, y});
    window.draw(label);
}


void Renderer::box(float x, float y, float w, float h, sf::Color fill){
    sf::RectangleShape shape({w, h});
    shape.setPosition({x, y});
    shape.setFillColor(fill);
    window.draw(shape);
}


//draws the screen's image, or the plain header band if it did not load
void Renderer::background(int index){
    window.clear(BACKGROUND);
    if (hasBackground[index]){
        sf::Sprite sprite(backgrounds[index]);
        window.draw(sprite);
    }
    else{
        box(0, 0, 1280, 90, PANEL);
        box(0, 88, 1280, 2, GOLD);
    }
}


//a list row's box, only drawn when the screen's image is missing
void Renderer::rowBox(int screen, float y, float h, int row){
    if (!hasBackground[screen])
        box(LEFT, y, WIDTH, h, row % 2 == 0 ? PANEL : PANEL_ALT);
}


//background, title and page indicator shared by all screens
void Renderer::frame(const Tournament& t, const std::string& title, int page){
    background(page);
    text(title, LEFT, 22, 38, WHITE);
    textRight(t.sport + " Tournament", LEFT + WIDTH, 34, 22, MUTED);

    for (int i = 0; i < SCREEN_COUNT; i++)  //one dot per screen
        box(590.f + i * 24, 684, 12, 12, i == page ? ACCENT : LINE);
    text("Page " + std::to_string(page + 1) + "/" + std::to_string(SCREEN_COUNT),
         LEFT, 678, 18, MUTED);
    textRight("Esc to exit", LEFT + WIDTH, 678, 18, MUTED);
}


void Renderer::emptyNote(const std::string& message){
    text(message, LEFT, TOP + 20, 24, MUTED);
}


void Renderer::drawWaiting(){
    background(WAITING_SCREEN);
    text("Waiting for tournament data...", LEFT, 320, 34, WHITE);
    text("Start the admin program and register a team.", LEFT, 372, 22, MUTED);
}


//screen 1: standings (array + merge sort)

/*
Input: rows: teams already merge sorted into league order, n: team count
*/
void Renderer::drawStandings(const Tournament& t, const TeamRow rows[], int n){
    frame(t, TITLES[0], 0);
    if (n == 0){
        emptyNote("No teams have been registered yet.");
        return;
    }
    const char* heads[8] = {"P", "W", "D", "L", "GF", "GA", "GD", "Pts"};
    float firstCol = LEFT + 560;    //right edge of the first number column
    float colGap = 76;
    float rowH = (n > 12) ? 33.f : 40.f;    //smaller rows so 16 teams still fit
    unsigned size = (n > 12) ? 19 : 22;

    text("#", LEFT + 16, TOP - 26, 18, MUTED);
    text("Team", LEFT + 70, TOP - 26, 18, MUTED);
    for (int c = 0; c < 8; c++)
        textRight(heads[c], firstCol + c * colGap, TOP - 26, 18, MUTED);

    for (int i = 0; i < n; i++){
        float y = TOP + i * rowH;
        if (!hasBackground[0])
            box(LEFT, y, WIDTH, rowH - 3, i % 2 == 0 ? PANEL : PANEL_ALT);
        else if (i % 2 == 1)    //the image has one card, so tint every other row
            box(LEFT + 1, y, WIDTH - 2, rowH, STRIPE);
        if (i == 0)     //leader marker
            box(LEFT + 1, y, 5, rowH - 3, GOLD);

        const TeamRow& r = rows[i];
        int values[8] = {r.played, r.won, r.drawn, r.lost, r.goalsFor,
                         r.goalsAgainst, r.goalDiff(), r.points};
        text(std::to_string(i + 1), LEFT + 16, y + 4, size, MUTED);
        text(r.name, LEFT + 70, y + 4, size, WHITE);
        for (int c = 0; c < 8; c++)
            textRight(std::to_string(values[c]), firstCol + c * colGap, y + 4, size,
                      c == 7 ? ACCENT : WHITE);
    }
}


//screen 2: recent results (stack)
//walking down from the top of the stack gives the newest result first

void Renderer::drawResults(const Tournament& t){
    frame(t, TITLES[1], 1);
    if (t.results.isEmpty()){
        emptyNote("No matches have been played yet.");
        return;
    }
    int row = 0;
    for (const StackNode* r = t.results.top(); r != nullptr && row < MAX_ROWS; r = r->next){
        const Match& m = r->data;
        float y = TOP + row * 52.f;
        float mid = LEFT + WIDTH / 2;
        rowBox(1, y, 46, row);
        text("Match " + std::to_string(m.id), LEFT + 16, y + 11, 18, MUTED);
        //the losing team is greyed out, a draw keeps both white
        textRight(t.teams[m.home].stats.name, mid - 70, y + 8, 24,
                  m.homeGoals >= m.awayGoals ? WHITE : MUTED);
        textRight(std::to_string(m.homeGoals), mid - 16, y + 8, 24, ACCENT);
        text("-", mid - 5, y + 8, 24, MUTED);
        text(std::to_string(m.awayGoals), mid + 16, y + 8, 24, ACCENT);
        text(t.teams[m.away].stats.name, mid + 70, y + 8, 24,
             m.awayGoals >= m.homeGoals ? WHITE : MUTED);
        row++;
    }
}


//screen 3: upcoming fixtures (queue)
//walking from the front of the queue gives the matches in playing order

void Renderer::drawFixtures(const Tournament& t){
    frame(t, TITLES[2], 2);
    if (t.fixtures.isEmpty()){
        emptyNote(t.fixturesMade ? "All league matches have been played."
                                 : "Fixtures have not been generated yet.");
        return;
    }
    int row = 0;
    for (const QueueNode* q = t.fixtures.front(); q != nullptr && row < MAX_ROWS; q = q->next){
        const Match& m = q->data;
        float y = TOP + row * 52.f;
        float mid = LEFT + WIDTH / 2;
        rowBox(2, y, 46, row);
        if (row == 0)   //next match marker
            box(LEFT + 1, y + 1, 5, 44, GOLD);
        text(row == 0 ? "NEXT" : "Match " + std::to_string(m.id), LEFT + 16, y + 11, 18,
             row == 0 ? GOLD : MUTED);
        textRight(t.teams[m.home].stats.name, mid - 40, y + 8, 24, WHITE);
        text("vs", mid - 12, y + 11, 18, MUTED);
        text(t.teams[m.away].stats.name, mid + 40, y + 8, 24, WHITE);
        if (m.day > 0)
            textRight("Day " + std::to_string(m.day), LEFT + WIDTH - 20, y + 11, 18, MUTED);
        row++;
    }
    int more = t.fixtures.size() - row;
    if (more > 0)
        text("+ " + std::to_string(more) + " more", LEFT + 16, TOP + row * 52.f + 6, 18, MUTED);
}


//screen 4: knockout bracket (tree + recursion)

/*
Input: node: subtree to draw, depth: 0 at the final, height: tree height,
leafCounter: leaves drawn so far, leafGap: vertical space per leaf
Output: y of the node's centre
A leaf takes the next free slot, a match sits halfway between its two children.
The column comes from the depth, so the final ends up on the right
*/
float Renderer::drawBracketNode(const Tournament& t, const BracketNode* node, int depth,
                                int height, int& leafCounter, float leafGap){
    const float colW = WIDTH / height;
    const float boxW = (colW - 50 > 250) ? 250 : colW - 50;
    const float boxH = 44;
    float x = LEFT + (height - 1 - depth) * colW;
    float y;

    if (node->left == nullptr){     //base case: a leaf (seeded team)
        y = TOP + leafCounter * leafGap + leafGap / 2;
        leafCounter++;
    }
    else{
        float yLeft = drawBracketNode(t, node->left, depth + 1, height, leafCounter, leafGap);
        float yRight = drawBracketNode(t, node->right, depth + 1, height, leafCounter, leafGap);
        y = (yLeft + yRight) / 2;
        //connector lines from the two children to this match
        float childRight = x - colW + boxW;
        float turnX = x - 25;
        box(childRight, yLeft - 1, turnX - childRight, 2, MUTED);
        box(childRight, yRight - 1, turnX - childRight, 2, MUTED);
        box(turnX - 1, yLeft, 2, yRight - yLeft, MUTED);
        box(turnX, y - 1, x - turnX, 2, MUTED);
    }

    bool decided = node->team != -1;
    bool champion = decided && depth == 0 && node->matchId != 0;
    box(x, y - boxH / 2, boxW, boxH, LINE);                     //1px hairline border,
    box(x + 1, y - boxH / 2 + 1, boxW - 2, boxH - 2, PANEL);    //like the image boxes
    box(x, y - boxH / 2, 4, boxH, champion ? GOLD : (decided ? ACCENT : MUTED));
    if (decided){
        text(t.teams[node->team].stats.name, x + 14, y - 13, 20, WHITE);
        if (node->matchId != 0){
            //winner's score first, so a win never reads "2-3"
            int high = std::max(node->leftGoals, node->rightGoals);
            int low = std::min(node->leftGoals, node->rightGoals);
            textRight(std::to_string(high) + "-" + std::to_string(low),
                      x + boxW - 10, y - 11, 17, MUTED);
        }
    }
    else
        text("Match " + std::to_string(node->matchId), x + 14, y - 13, 20, MUTED);

    if (depth == 0)
        text(champion ? "CHAMPION" : "FINAL", x + 14, y - boxH / 2 - 26, 16,
             champion ? GOLD : MUTED);
    return y;
}


void Renderer::drawBracket(const Tournament& t){
    frame(t, TITLES[3], 3);
    if (t.bracket.isEmpty()){
        emptyNote("The knockout stage has not started yet.");
        return;
    }
    int height = t.bracket.height();
    int leaves = 1;
    for (int i = 1; i < height; i++)
        leaves *= 2;
    int leafCounter = 0;
    drawBracketNode(t, t.bracket.getRoot(), 0, height, leafCounter, 540.f / leaves);
}


//screen 5: top scorers (linked list + insertion sort)

void Renderer::drawScorers(const Tournament& t, const ScorerList& scorers){
    frame(t, TITLES[4], 4);
    if (scorers.size() == 0){
        emptyNote("No goals have been recorded yet.");
        return;
    }
    text("#", LEFT + 16, TOP - 26, 18, MUTED);
    text("Player", LEFT + 70, TOP - 26, 18, MUTED);
    text("Team", LEFT + 520, TOP - 26, 18, MUTED);
    textRight("Goals", LEFT + WIDTH - 20, TOP - 26, 18, MUTED);

    int row = 0;
    for (const ScorerNode* s = scorers.first(); s != nullptr && row < MAX_ROWS; s = s->next){
        float y = TOP + row * 52.f;
        rowBox(4, y, 46, row);
        if (row == 0)   //top scorer marker
            box(LEFT + 1, y + 1, 5, 44, GOLD);
        text(std::to_string(row + 1), LEFT + 16, y + 9, 22, MUTED);
        text(s->player, LEFT + 70, y + 8, 24, WHITE);
        text(s->team, LEFT + 520, y + 9, 22, MUTED);
        textRight(std::to_string(s->goals), LEFT + WIDTH - 20, y + 8, 24, ACCENT);
        row++;
    }
}
