#include "DataStore.h"
#include <fstream>
#include <filesystem>


//Tournament

Tournament::Tournament(){
    clear();
}


void Tournament::clear(){
    sport = "Football";
    winPoints = 3;
    drawPoints = 1;
    version = 0;
    nextMatchId = 1;
    fixturesMade = false;
    for (int i = 0; i < MAX_TEAMS; i++){
        teams[i].stats = TeamRow();
        teams[i].roster.clear();
    }
    teamCount = 0;
    teamIndex.clear();
    fixtures.clear();
    results.clear();
    bracket.clear();
}


int Tournament::findTeam(const std::string& name) const{
    return teamIndex.find(name);
}


void Tournament::fillRows(TeamRow rows[]) const{
    for (int i = 0; i < teamCount; i++)
        rows[i] = teams[i].stats;
}


/*
Input: index: position of the team to remove
Walks the team to the end of the array one swap at a time,
fixing each moved team's hash entry, then clears the last slot
*/
void Tournament::removeTeam(int index){
    teamIndex.remove(teams[index].stats.name);
    for (int i = index; i < teamCount - 1; i++){
        TeamRow temp = teams[i].stats;
        teams[i].stats = teams[i + 1].stats;
        teams[i + 1].stats = temp;
        teams[i].roster.swapWith(teams[i + 1].roster);
        //the team now at i used to be at i + 1, so update its index
        teamIndex.remove(teams[i].stats.name);
        teamIndex.insert(teams[i].stats.name, i);
    }
    teams[teamCount - 1].stats = TeamRow();
    teams[teamCount - 1].roster.clear();
    teamCount--;
}


//helper functions

//turns "-12" into -12, stops at the first non digit
static int toInt(const std::string& s){
    int value = 0;
    size_t i = 0;
    bool negative = false;
    if (!s.empty() && s[0] == '-'){
        negative = true;
        i = 1;
    }
    for (; i < s.size() && s[i] >= '0' && s[i] <= '9'; i++)
        value = value * 10 + (s[i] - '0');
    return negative ? -value : value;
}


/*
Input: line: "A|B|C", parts: array to fill, maxParts: size of parts
Output: how many parts were found
*/
static int split(const std::string& line, std::string parts[], int maxParts){
    int count = 0;
    std::string current;
    for (char c : line){
        if (c == '|' && count < maxParts - 1){
            parts[count++] = current;
            current = "";
        }
        else if (c != '\r')
            current += c;
    }
    parts[count++] = current;
    return count;
}


/*
Input: in: open file, tag: expected first field, parts: array to fill, minParts: fields needed
Output: true if the line has enough fields and starts with tag
*/
static bool readRecord(std::ifstream& in, const std::string& tag,
                       std::string parts[], int minParts){
    std::string line;
    for (int i = 0; i < 12; i++)
        parts[i] = "";      //missing fields read as empty
    if (!std::getline(in, line))
        return false;
    int n = split(line, parts, 12);
    return n >= minParts && parts[0] == tag;
}


//saving

//the stack's top is the newest result. Recursing first and writing on the way back
//puts the oldest result first in the file, so pushing in file order rebuilds the same stack
static void writeResults(std::ofstream& out, const StackNode* node){
    if (node == nullptr)
        return;
    writeResults(out, node->next);
    const Match& m = node->data;
    out<<"R|"<<m.id<<"|"<<m.home<<"|"<<m.away<<"|"
       <<m.homeGoals<<"|"<<m.awayGoals<<"|"<<m.day<<"\n";
}


//pre-order: node, then left subtree, then right subtree. "#" marks no node
static void writeNode(std::ofstream& out, const BracketNode* node){
    if (node == nullptr){
        out<<"#\n";
        return;
    }
    out<<"N|"<<node->matchId<<"|"<<node->team<<"|"
       <<node->leftGoals<<"|"<<node->rightGoals<<"\n";
    writeNode(out, node->left);
    writeNode(out, node->right);
}


bool saveTournament(Tournament& t, const std::string& path){
    std::string tempPath = path + ".tmp";
    std::ofstream out(tempPath);
    if (!out)
        return false;

    t.version++;
    out<<"VERSION "<<t.version<<"\n";
    out<<"SPORT|"<<t.sport<<"|"<<t.winPoints<<"|"<<t.drawPoints<<"\n";
    out<<"STATE|"<<t.nextMatchId<<"|"<<(t.fixturesMade ? 1 : 0)<<"\n";

    out<<"TEAMS|"<<t.teamCount<<"\n";
    for (int i = 0; i < t.teamCount; i++){
        const TeamRow& s = t.teams[i].stats;
        out<<"T|"<<s.name<<"|"<<s.played<<"|"<<s.won<<"|"<<s.drawn
           <<"|"<<s.lost<<"|"<<s.goalsFor<<"|"<<s.goalsAgainst<<"|"
           <<s.points<<"|"<<t.teams[i].roster.size()<<"\n";
        for (const PlayerNode* p = t.teams[i].roster.first(); p != nullptr; p = p->next)
            out<<"P|"<<p->data.name<<"|"<<p->data.jersey<<"|"<<p->data.goals<<"\n";
    }

    out<<"FIXTURES|"<<t.fixtures.size()<<"\n";
    for (const QueueNode* q = t.fixtures.front(); q != nullptr; q = q->next)
        out<<"M|"<<q->data.id<<"|"<<q->data.home<<"|"<<q->data.away<<"|"<<q->data.day<<"\n";

    out<<"RESULTS|"<<t.results.size()<<"\n";
    writeResults(out, t.results.top());

    out<<"BRACKET\n";
    writeNode(out, t.bracket.getRoot());

    out.close();    //must be closed before renaming
    if (out.fail())
        return false;
    //replaces the old file
    std::error_code ec;
    std::filesystem::rename(tempPath, path, ec);
    return !ec;
}


//loading

static BracketNode* readNode(std::ifstream& in){
    std::string line, p[12];
    if (!std::getline(in, line))
        return nullptr;
    int n = split(line, p, 12);
    if (n < 5 || p[0] != "N")   //"#" or a damaged line
        return nullptr;
    BracketNode* node = new BracketNode{toInt(p[1]), toInt(p[2]), toInt(p[3]),
                                        toInt(p[4]), nullptr, nullptr};
    node->left = readNode(in);
    node->right = readNode(in);
    return node;
}


//reads the whole file into t, false at the first bad line (t may then be half filled)
static bool readFile(Tournament& t, std::ifstream& in){
    std::string line, p[12];
    if (!std::getline(in, line) || line.compare(0, 8, "VERSION ") != 0)
        return false;
    t.version = toInt(line.substr(8));

    if (!readRecord(in, "SPORT", p, 4))
        return false;
    t.sport = p[1];
    t.winPoints = toInt(p[2]);
    t.drawPoints = toInt(p[3]);

    if (!readRecord(in, "STATE", p, 3))
        return false;
    t.nextMatchId = toInt(p[1]);
    t.fixturesMade = toInt(p[2]) == 1;

    if (!readRecord(in, "TEAMS", p, 2))
        return false;
    int teamCount = toInt(p[1]);
    if (teamCount < 0 || teamCount > MAX_TEAMS)
        return false;
    for (int i = 0; i < teamCount; i++){
        if (!readRecord(in, "T", p, 10))
            return false;
        TeamRow& s = t.teams[i].stats;
        s.name = p[1];
        s.played = toInt(p[2]);
        s.won = toInt(p[3]);
        s.drawn = toInt(p[4]);
        s.lost = toInt(p[5]);
        s.goalsFor = toInt(p[6]);
        s.goalsAgainst = toInt(p[7]);
        s.points = toInt(p[8]);
        t.teamIndex.insert(s.name, i);
        t.teamCount = i + 1;
        int players = toInt(p[9]);
        for (int j = 0; j < players; j++){
            if (!readRecord(in, "P", p, 4))
                return false;
            Player pl;
            pl.name = p[1];
            pl.jersey = toInt(p[2]);
            pl.goals = toInt(p[3]);
            t.teams[i].roster.addBack(pl);
        }
    }

    if (!readRecord(in, "FIXTURES", p, 2))
        return false;
    int fixtureCount = toInt(p[1]);
    for (int i = 0; i < fixtureCount; i++){
        if (!readRecord(in, "M", p, 4))
            return false;
        Match m;
        m.id = toInt(p[1]);
        m.home = toInt(p[2]);
        m.away = toInt(p[3]);
        m.day = toInt(p[4]);    //0 in files saved before dates existed
        t.fixtures.enqueue(m);
    }

    if (!readRecord(in, "RESULTS", p, 2))
        return false;
    int resultCount = toInt(p[1]);
    for (int i = 0; i < resultCount; i++){
        if (!readRecord(in, "R", p, 6))
            return false;
        Match m;
        m.id = toInt(p[1]);
        m.home = toInt(p[2]);
        m.away = toInt(p[3]);
        m.homeGoals = toInt(p[4]);
        m.awayGoals = toInt(p[5]);
        m.day = toInt(p[6]);
        t.results.push(m);      //oldest first, so newest ends on top
    }

    if (!readRecord(in, "BRACKET", p, 1))
        return false;
    t.bracket.setRoot(readNode(in));
    return true;
}


bool loadTournament(Tournament& t, const std::string& path){
    std::ifstream in(path);
    if (!in)
        return false;
    t.clear();
    if (readFile(t, in))
        return true;
    t.clear();      //damaged file: never leave half the data behind
    return false;
}


std::string projectFile(const std::string& name){
    namespace fs = std::filesystem;
    if (fs::exists("font.ttf"))     
        return name;
    if (fs::exists("../font.ttf"))  //in case of starting from a build folder
        return "../" + name;
    return name;
}


int readVersion(const std::string& path){
    std::ifstream in(path);
    std::string word;
    int version = -1;
    if (in >> word >> version && word == "VERSION")
        return version;
    return -1;
}
