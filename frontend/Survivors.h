// ============================================================================
// Survivors.h - named specialists attached to city locations.
// Their abilities remain active while their assigned location is not infected.
// ============================================================================
#ifndef SURVIVORS_H
#define SURVIVORS_H

#include <string>

using namespace std;

enum SurvivorRole { SURVIVOR_DOCTOR, SURVIVOR_ENGINEER, SURVIVOR_RADIO };

struct Survivor {
    string name;
    string title;
    string ability;
    SurvivorRole role;
    int location;
    bool alive;
};

inline string survivorRoleName(SurvivorRole role) {
    if (role == SURVIVOR_DOCTOR) return "DOCTOR";
    if (role == SURVIVOR_ENGINEER) return "ENGINEER";
    return "RADIO OPERATOR";
}

#endif
