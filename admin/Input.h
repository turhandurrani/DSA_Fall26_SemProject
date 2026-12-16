//every prompt in admin goes through these, so bad input never reaches the data
#pragma once
#include <cstdlib>
#include <iostream>
#include <string>


//removes spaces (and the '\r' a Windows line can end with) from both ends
inline std::string trim(const std::string& line){
    size_t start = 0, end = line.size();
    while (start<end && line[start] == ' ')
        start++;
    while (end>start && (line[end - 1] == ' ' || line[end - 1] == '\r'))
        end--;
    return line.substr(start, end - start);
}

/*
Input: prompt: text to show, lo, hi: allowed range
Output: a whole number from lo to hi (it keeps asking until it gets one)
*/
inline int readInt(const std::string& prompt, int lo, int hi){
    while (true){
        std::cout<<prompt;
        std::string line;
        if (!std::getline(std::cin, line))  //input closed
            std::exit(0);
        line = trim(line);

        bool ok = !line.empty() && line.size() <= 6;
        int value = 0;
        for (size_t i = 0; i<line.size() && ok; i++){
            if (line[i]<'0' || line[i]>'9')
                ok = false;
            else
                value = value*10 + (line[i] - '0');
        }
        if (ok && value >= lo && value <= hi)
            return value;
        std::cout<<"  Please enter a number from "<<lo<<" to "<<hi<<".\n";
    }
}
/*
Input: prompt: text to show
Output: a usable name: not empty, at most 24 characters, no '|'
('|' separates fields in the data file)
*/
inline std::string readName(const std::string& prompt){
    while (true){
        std::cout<<prompt;
        std::string line;
        if (!std::getline(std::cin, line))
            std::exit(0);
        std::string name = trim(line);

        bool hasBar = false;
        for (char c : name)
            if (c == '|')
                hasBar = true;
        if (name.empty())
            std::cout<<"  This cannot be empty.\n";
        else if (name.size() > 24)
            std::cout<<"  Please use 24 characters or fewer.\n";
        else if (hasBar)
            std::cout<<"  The character | is not allowed.\n";
        else
            return name;
    }
}
