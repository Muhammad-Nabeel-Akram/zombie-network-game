// ============================================================================
//  common.h - shared constants, enums and small string helpers
// ============================================================================
#ifndef COMMON_H
#define COMMON_H

#include <string>
using namespace std;

const int MAXLOC = 40;     // maximum number of locations in one city
const int CAMPAIGN_COUNT = 12;
enum ChapterMission { CH_NONE, CH_SIGNAL, CH_POWER, CH_QUARANTINE, CH_ESCORT, CH_FLOODGATE, CH_SACRIFICE, CH_EXTRACTION };
const int MAX_DAYS = 30;   // safety limit for one game

// State of a location
enum State { SAFE, INFECTED, PROTECTED };

// A PROTECTED (soldier-held) location is overrun when this many infected
// neighbours attack it in the same night. Fewer attackers are held off.
// (2 was tried and made levels 4 and 5 too hard; 3 keeps every level winnable.)
const int OVERRUN_ATTACKERS = 3;

// Special locations give bonuses when they are PROTECTED (garrisoned)
//   HOSPITAL -> +1 soldier every morning
//   MARKET   -> +1 barricade every morning
//   HAVEN    -> the Radio Tower (player's base, survivors evacuate here)
enum LocType { NORMAL, HOSPITAL, MARKET, HAVEN };

// Action types (used by the undo stack and the solver)
const int ACTION_BLOCK = 1;
const int ACTION_PROTECT = 2;
const int ACTION_REINFORCE = 3;
const int ACTION_DEMOLISH = 4;
const int ACTION_CHAPTER = 5;

const int MAX_ROADS = 200;      // size of arrays that list roads
const int BREAK_CHANCE = 30;    // % chance a barricade next to the infection breaks each night
const int STORM_BONUS = 20;     // extra % on spread and breaking during a storm

// kind of a radio message (the frontend picks a colour from it)
enum MsgKind { MSG_SURVIVOR, MSG_ADVISOR, MSG_EVENT, MSG_CONVOY };

// refugee convoys (migration)
enum ConvoyType { CV_ENGINEERS, CV_SOLDIERS, CV_MEDICS, CV_WORKERS };
enum Clue { CLUE_HEALTHY, CLUE_COUGHING, CLUE_EVASIVE };

inline string toLowerStr(string s) {
    for (int i = 0; i < (int)s.size(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = s[i] - 'A' + 'a';
    return s;
}

inline string trimStr(const string& s) {
    int a = 0, b = (int)s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
    return s.substr(a, b - a);
}

inline bool isNumberStr(const string& s) {
    if (s.empty()) return false;
    for (int i = 0; i < (int)s.size(); i++)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

// Replace every "{NAME}" in text with the player's name
inline string insertName(string text, const string& name) {
    string token = "{NAME}";
    size_t pos = text.find(token);
    while (pos != string::npos) {
        text.replace(pos, token.size(), name);
        pos = text.find(token, pos + name.size());
    }
    return text;
}

inline string stateName(State s) {
    if (s == SAFE) return "SAFE";
    if (s == INFECTED) return "INFECTED";
    return "PROTECTED";
}

inline string typeName(LocType t) {
    if (t == HOSPITAL) return "Hospital";
    if (t == MARKET) return "Market";
    if (t == HAVEN) return "Radio Tower";
    return "";
}

#endif
