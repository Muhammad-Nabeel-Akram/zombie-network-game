// ============================================================================
//  Buildings.h - Realistic Weathered 2.5D Landmarks for Tactical City Map
//  Features grounded ambient-occlusion shadows, concrete parapet roofs,
//  HVAC rooftop details, boarded/emergency-lit windows, sandbag fortifications,
//  and scorched damage + rising smoke on infected buildings.
// ============================================================================
#ifndef BUILDINGS_H
#define BUILDINGS_H

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "Draw.h"
#include "../backend/common.h"

enum BStyle {
    B_OFFICE = 0,
    B_HOSPITAL,
    B_MARKET,
    B_TOWER,
    B_POWER,
    B_AIRPORT,
    B_HOUSES,
    B_BRIDGE,
    B_STADIUM,
    B_INDUSTRY
};

inline bool nameHas(const std::string& n, const char* w) { return n.find(w) != std::string::npos; }

inline BStyle buildingStyle(const std::string& name, LocType type) {
    if (type == HAVEN) return B_TOWER;
    if (type == HOSPITAL) return B_HOSPITAL;
    if (type == MARKET) return B_MARKET;
    std::string n = toLowerStr(name);
    if (nameHas(n, "clinic") || nameHas(n, "hospital") || nameHas(n, "medical")) return B_HOSPITAL;
    if (nameHas(n, "market") || nameHas(n, "mall") || nameHas(n, "bazaar") || nameHas(n, "shop") || nameHas(n, "trade")) return B_MARKET;
    if (nameHas(n, "power") || nameHas(n, "reservoir") || nameHas(n, "water") || nameHas(n, "nuclear")) return B_POWER;
    if (nameHas(n, "airport") || nameHas(n, "airfield")) return B_AIRPORT;
    if (nameHas(n, "bridge") || nameHas(n, "ferry") || nameHas(n, "riverside")) return B_BRIDGE;
    if (nameHas(n, "residential") || nameHas(n, "suburb") || nameHas(n, "flats") || nameHas(n, "housing") ||
        nameHas(n, "village") || nameHas(n, "old town") || nameHas(n, "hotel") || nameHas(n, "school") ||
        nameHas(n, "college") || nameHas(n, "university")) return B_HOUSES;
    if (nameHas(n, "stadium") || nameHas(n, "park") || nameHas(n, "cinema")) return B_STADIUM;
    if (nameHas(n, "factory") || nameHas(n, "plant") || nameHas(n, "warehouse") ||
        nameHas(n, "depot") || nameHas(n, "yard") || nameHas(n, "station") || nameHas(n, "harbor") ||
        nameHas(n, "docks")) return B_INDUSTRY;
    return B_OFFICE;
}

inline IconKind styleIcon(BStyle s) {
    switch (s) {
        case B_HOSPITAL: return ICON_HOSPITAL;
        case B_MARKET:   return ICON_MARKET;
        case B_TOWER:    return ICON_TOWER;
        case B_POWER:    return ICON_POWER;
        case B_AIRPORT:  return ICON_AIRPORT;
        case B_HOUSES:   return ICON_HOUSING;
        case B_BRIDGE:   return ICON_CHOKES;
        case B_INDUSTRY: return ICON_BARRICADE;
        default:         return ICON_PEOPLE;
    }
}

enum ThreatVisual {
    TV_SAFE = 0,       // Green (#4EA46C)
    TV_THREATENED,     // Amber (#D4A34B)
    TV_HIGH_RISK,      // Orange (#DA7A32)
    TV_INFECTED,       // Red (#B83C42)
    TV_LOST,           // Dark Red (#681C22)
    TV_PROTECTED       // Tactical Cyan/Shield
};

inline sf::Color threatColor(ThreatVisual tv) {
    switch (tv) {
        case TV_SAFE:       return Theme::SAFE_GREEN;
        case TV_THREATENED: return Theme::WARN_AMBER;
        case TV_HIGH_RISK:  return Theme::HIGH_ORANGE;
        case TV_INFECTED:   return Theme::BLOOD_RED;
        case TV_LOST:       return Theme::DARK_RED;
        case TV_PROTECTED:  return Theme::PROTECTED_CYAN;
    }
    return Theme::SAFE_GREEN;
}

namespace Iso {

inline sf::Color shade(sf::Color c, float k) {
    return col(static_cast<int>(c.r * k), static_cast<int>(c.g * k), static_cast<int>(c.b * k), c.a);
}

struct Face { sf::Vector2f A, B, D; };
inline sf::Vector2f fp(const Face& f, float u, float v) {
    return {
        f.A.x + u * (f.B.x - f.A.x) + v * (f.D.x - f.A.x),
        f.A.y + u * (f.B.y - f.A.y) + v * (f.D.y - f.A.y)
    };
}
inline void faceRect(Ui& ui, const Face& f, float u0, float v0, float u1, float v1, sf::Color c) {
    ui.poly({fp(f, u0, v0), fp(f, u1, v0), fp(f, u1, v1), fp(f, u0, v1)}, c);
}

// Weathered realistic isometric structure with recessed roof parapet, ribs, HVAC & survival windows
inline Face isoBox(Ui& ui, sf::Vector2f g, float w, float d, float h,
                   sf::Color wall, sf::Color roof, sf::Color winLit, bool windows, int seed,
                   bool infected = false, bool roofDetail = true) {
    float hw = w * 0.5f;
    float hd = d * 0.5f;
    sf::Vector2f L = {g.x - hw, g.y};
    sf::Vector2f B = {g.x, g.y + hd};
    sf::Vector2f R = {g.x + hw, g.y};
    sf::Vector2f T = {g.x, g.y - hd};

    sf::Vector2f Lt = {L.x, L.y - h};
    sf::Vector2f Bt = {B.x, B.y - h};
    sf::Vector2f Rt = {R.x, R.y - h};
    sf::Vector2f Tt = {T.x, T.y - h};

    // Soft cast shadow & ground ambient occlusion
    ui.poly({{L.x + 2.f, L.y + 2.f}, {B.x + 6.f, B.y + 5.f},
             {R.x + 12.f, R.y + 5.f}, {T.x + 7.f, T.y + 2.f}}, col(4, 6, 9, 145));
    ui.poly({{L.x - 1.f, L.y + 1.f}, {B.x, B.y + 3.f}, {R.x + 2.f, R.y + 1.f}, {T.x, T.y - 1.f}},
            col(6, 8, 12, 110));

    Face fL = {L, B, Lt};
    Face fR = {B, R, Bt};
    Face fTop = {Lt, Bt, Tt};

    sf::Color cL = shade(wall, 0.80f);
    sf::Color cR = shade(wall, 0.54f);
    ui.poly({L, B, Bt, Lt}, cL, col(12, 14, 18, 210), 0.9f);
    ui.poly({B, R, Rt, Bt}, cR, col(12, 14, 18, 210), 0.9f);
    ui.poly({Tt, Rt, Bt, Lt}, roof, col(200, 206, 216, 48), 0.9f);

    // Subtle concrete grime / weathering band at base & top cornice
    faceRect(ui, fL, 0.f, 0.f, 1.f, 0.14f, col(10, 12, 15, 72));
    faceRect(ui, fR, 0.f, 0.f, 1.f, 0.14f, col(8, 10, 14, 85));
    faceRect(ui, fL, 0.f, 0.91f, 1.f, 1.f, shade(roof, 0.82f));
    faceRect(ui, fR, 0.f, 0.91f, 1.f, 1.f, shade(roof, 0.68f));

    // Recessed dark rooftop membrane inside concrete parapet rim
    if (roofDetail) {
        ui.poly({
            fp(fTop, 0.10f, 0.10f), fp(fTop, 0.90f, 0.10f),
            fp(fTop, 0.90f, 0.90f), fp(fTop, 0.10f, 0.90f)
        }, shade(roof, 0.72f), col(20, 24, 30, 120), 0.7f);
    }

    // Sparse post-apocalyptic windows (mostly dark/shattered, a few dim emergency-lit)
    if (windows && h >= 10.f) {
        int rows = std::max(2, std::min(4, static_cast<int>(h / 7.5f)));
        int cols = 4;
        for (int i = 0; i < cols; ++i) {
            for (int j = 0; j < rows; ++j) {
                int hsh = (i * 11 + j * 7 + seed * 5) % 13;
                sf::Color wc = col(15, 18, 24); // dark shattered glass
                if (hsh == 2 || hsh == 9) wc = winLit; // faint interior lamp / firelight
                else if (hsh == 5) wc = col(34, 42, 52); // boarded / dusty reflection
                if (infected && hsh == 4) wc = col(205, 58, 42); // burning room
                float u0 = (i + 0.22f) / cols, u1 = (i + 0.78f) / cols;
                float v0 = 0.20f + 0.66f * (j + 0.2f) / rows;
                float v1 = 0.20f + 0.66f * (j + 0.7f) / rows;
                faceRect(ui, fL, u0, v0, u1, v1, wc);
                faceRect(ui, fR, u0, v0, u1, v1, shade(wc, 0.72f));
            }
        }
        // Subtle vertical structural pilasters
        for (int p = 1; p < cols; ++p) {
            float u = static_cast<float>(p) / cols;
            ui.line(fp(fL, u, 0.14f), fp(fL, u, 0.91f), 1.f, col(12, 14, 18, 65));
            ui.line(fp(fR, u, 0.14f), fp(fR, u, 0.91f), 1.f, col(10, 12, 16, 75));
        }
    }

    // Soot scorch cracks on infected buildings
    if (infected && h >= 12.f) {
        ui.line(fp(fR, 0.20f, 0.90f), fp(fR, 0.42f, 0.56f), 1.6f, col(16, 8, 10, 210));
        ui.line(fp(fR, 0.42f, 0.56f), fp(fR, 0.30f, 0.24f), 1.5f, col(16, 8, 10, 210));
    }
    return fTop;
}

inline void pitchedHouse(Ui& ui, sf::Vector2f g, float w, float d, float h,
                         sf::Color wall, sf::Color roofA, sf::Color roofB, sf::Color winLit, int seed, bool infected) {
    Face top = isoBox(ui, g, w, d, h, wall, roofA, winLit, true, seed, infected, false);
    float peakH = h * 0.52f;
    sf::Vector2f p1 = fp(top, 0.5f, 0.14f); p1.y -= peakH;
    sf::Vector2f p2 = fp(top, 0.5f, 0.86f); p2.y -= peakH;
    sf::Vector2f Lt = top.A, Bt = top.B, Tt = top.D;
    sf::Vector2f Rt = {top.B.x + (top.D.x - top.A.x), top.B.y + (top.D.y - top.A.y)};
    ui.poly({Lt, Bt, p2, p1}, roofA, col(14, 16, 20, 175), 0.8f);
    ui.poly({Bt, Rt, p2}, shade(roofB, 0.72f), col(14, 16, 20, 175), 0.8f);
    ui.poly({Tt, Rt, p2, p1}, shade(roofB, 0.88f), col(14, 16, 20, 175), 0.8f);
}

inline void coolingTower(Ui& ui, sf::Vector2f g, float rBase, float h, sf::Color concrete,
                         float time, bool animate, bool infected, int seed) {
    float rWaist = rBase * 0.60f;
    float rTop = rBase * 0.70f;
    std::vector<sf::Vector2f> body = {
        {g.x - rBase, g.y},
        {g.x - rWaist, g.y - h * 0.62f},
        {g.x - rTop, g.y - h},
        {g.x + rTop, g.y - h},
        {g.x + rWaist, g.y - h * 0.62f},
        {g.x + rBase, g.y}
    };
    ui.ellipse({g.x + 4.f, g.y + 3.f}, rBase * 1.25f, rBase * 0.52f, col(6, 8, 12, 150));
    ui.poly(body, shade(concrete, 0.92f), col(18, 22, 28), 1.f);
    ui.poly({
        {g.x, g.y + rBase * 0.24f},
        {g.x, g.y - h},
        {g.x + rTop, g.y - h},
        {g.x + rWaist, g.y - h * 0.62f},
        {g.x + rBase, g.y}
    }, shade(concrete, 0.62f));
    ui.line({g.x - rBase * 0.88f, g.y - h * 0.16f}, {g.x + rBase * 0.88f, g.y - h * 0.16f}, 2.2f, Theme::WARN_AMBER);
    ui.ellipse({g.x, g.y - h}, rTop, rTop * 0.34f, col(18, 20, 26), col(152, 158, 168), 1.2f);

    for (int k = 0; k < 3; ++k) {
        float t = animate ? std::fmod(time * 0.32f + k * 0.33f + seed * 0.11f, 1.f) : (k * 0.3f + 0.2f);
        sf::Vector2f sp = {g.x + std::sin(t * 5.f + k) * 4.f + t * 9.f, g.y - h - 4.f - t * 28.f};
        int a = static_cast<int>(110.f * (1.f - t));
        sf::Color sc = infected ? col(82, 32, 34, a) : col(182, 188, 198, a);
        ui.circle(sp, 3.5f + t * 6.5f, sc);
    }
}

} // namespace Iso

inline float bHalfW(float r) { return r * 1.15f; }
inline float bHeight(int pop, float r) { return r * (0.65f + std::min(0.85f, pop / 3200.f)); }
inline float bTopOffset(int pop, float r) { return bHalfW(r) * 0.45f + bHeight(pop, r); }
inline float bTileHalfH(float r) { return bHalfW(r) * 0.62f; }

inline void drawTacticalNode(Ui& ui, const std::string& name, LocType type, State st,
                             ThreatVisual tv, int pop, int seed, sf::Vector2f g, float r,
                             float time, bool selected, bool hovered, bool canSettle,
                             bool animate = true, float zoom = 1.f) {
    BStyle style = buildingStyle(name, type);
    float pulse = animate ? (0.5f + 0.5f * std::sin(time * 3.4f + static_cast<float>(seed))) : 0.65f;
    sf::Color ringCol = threatColor(tv);
    float s = r * 1.05f;

    // 1. Ground-level glowing tactical perimeter ring
    float ringRx = s * 1.68f;
    float ringRy = s * 1.02f;
    if (st == INFECTED) {
        int haloA = (tv == TV_LOST) ? 35 : (45 + static_cast<int>(45 * pulse));
        ui.ellipse(g, ringRx * 1.25f, ringRy * 1.25f, col(184, 48, 54, haloA));
    } else if (tv == TV_HIGH_RISK) {
        ui.ellipse(g, ringRx * 1.18f, ringRy * 1.18f, col(218, 122, 50, 26 + static_cast<int>(26 * pulse)));
    } else if (st == PROTECTED) {
        ui.ellipse(g, ringRx * 1.16f, ringRy * 1.16f, col(84, 162, 206, 28 + static_cast<int>(20 * pulse)));
    }

    ui.ellipse(g, ringRx, ringRy, col(13, 16, 21, 188), ringCol, selected ? 2.8f : (hovered ? 2.3f : 1.9f));
    ui.ellipse(g, ringRx * 0.88f, ringRy * 0.88f, sf::Color::Transparent,
               col(ringCol.r, ringCol.g, ringCol.b, 85), 1.f);

    // Sandbag / Hesco perimeter blocks around PROTECTED locations
    if (st == PROTECTED) {
        for (int k = 0; k < 6; ++k) {
            float a = k * PI_F / 3.f + 0.3f;
            sf::Vector2f sb = {g.x + std::cos(a) * ringRx * 0.86f, g.y + std::sin(a) * ringRy * 0.86f};
            ui.rect(sb.x - 4.f, sb.y - 2.5f, 8.f, 5.f, col(146, 124, 88), col(54, 44, 30), 0.8f);
        }
    }

    if (canSettle) {
        ui.ellipse(g, ringRx * 1.22f + pulse * 4.f, ringRy * 1.22f + pulse * 2.5f,
                   sf::Color::Transparent, Theme::SAFE_GREEN, 2.5f);
    }
    if (selected) {
        ui.ellipse(g, ringRx * 1.14f, ringRy * 1.14f, sf::Color::Transparent, col(245, 245, 240, 210), 1.4f);
    }

    // Weathered urban concrete / steel palettes
    sf::Color winLit = col(224, 178, 104);
    if (st == PROTECTED) winLit = col(154, 210, 242);
    if (st == INFECTED)  winLit = col(212, 66, 48);
    auto tintState = [&](sf::Color base) {
        base = Iso::shade(base, 0.86f);
        if (st == INFECTED) return Theme::lerpColor(base, col(68, 30, 34), tv == TV_LOST ? 0.72f : 0.45f);
        if (st == PROTECTED) return Theme::lerpColor(base, col(84, 134, 168), 0.14f);
        return base;
    };

    // 2. Weathered Realistic Architectural Landmark
    float bTopY = g.y - s * 1.1f;
    switch (style) {
        case B_HOSPITAL: {
            sf::Color w = tintState(col(174, 180, 188));
            sf::Color rf = tintState(col(196, 202, 210));
            Iso::isoBox(ui, {g.x - s * 0.48f, g.y + s * 0.10f}, s * 1.05f, s * 0.65f, s * 0.62f, w, rf, winLit, true, seed, st == INFECTED);
            Iso::isoBox(ui, {g.x + s * 0.44f, g.y + s * 0.08f}, s * 0.95f, s * 0.62f, s * 0.58f, w, rf, winLit, true, seed + 2, st == INFECTED);
            Iso::Face top = Iso::isoBox(ui, {g.x, g.y - s * 0.06f}, s * 1.28f, s * 0.78f, s * 0.98f, w, rf, winLit, true, seed + 1, st == INFECTED, false);
            // Helipad ring + bold red medical cross
            ui.ellipse(Iso::fp(top, 0.5f, 0.5f), s * 0.34f, s * 0.20f, col(44, 48, 56), col(190, 194, 202), 1.f);
            sf::Color crossC = (st == INFECTED) ? col(152, 42, 46) : col(206, 40, 46);
            Iso::faceRect(ui, top, 0.42f, 0.18f, 0.58f, 0.82f, crossC);
            Iso::faceRect(ui, top, 0.18f, 0.42f, 0.82f, 0.58f, crossC);
            bTopY = g.y - s * 1.38f;
            break;
        }
        case B_MARKET: {
            sf::Color w1 = tintState(col(144, 114, 86));
            sf::Color r1 = tintState(col(164, 134, 102));
            sf::Color w2 = tintState(col(122, 128, 138));
            sf::Color r2 = tintState(col(148, 154, 164));
            Iso::isoBox(ui, {g.x - s * 0.42f, g.y - s * 0.10f}, s * 1.05f, s * 0.62f, s * 0.62f, w1, r1, winLit, true, seed, st == INFECTED);
            Iso::isoBox(ui, {g.x + s * 0.36f, g.y + s * 0.12f}, s * 1.00f, s * 0.62f, s * 0.52f, w2, r2, winLit, true, seed + 3, st == INFECTED);
            for (int k = 0; k < 5; ++k) {
                sf::Color ac = (k % 2 == 0) ? col(172, 56, 48) : col(198, 190, 174);
                if (st == INFECTED) ac = Iso::shade(ac, 0.52f);
                ui.rect(g.x - s * 0.72f + k * (s * 0.24f), g.y - s * 0.04f, s * 0.22f, s * 0.16f, ac);
            }
            bTopY = g.y - s * 1.02f;
            break;
        }
        case B_TOWER: {
            sf::Color w = tintState(col(108, 116, 128));
            sf::Color rf = tintState(col(136, 144, 158));
            Iso::isoBox(ui, {g.x, g.y + s * 0.10f}, s * 1.38f, s * 0.84f, s * 0.56f, w, rf, winLit, true, seed, st == INFECTED);
            sf::Vector2f base = {g.x, g.y - s * 0.42f};
            sf::Vector2f tip  = {g.x, g.y - s * 2.15f};
            ui.line({base.x - s * 0.24f, base.y}, tip, 2.2f, col(174, 180, 190));
            ui.line({base.x + s * 0.24f, base.y}, tip, 2.2f, col(132, 138, 148));
            for (int k = 1; k <= 4; ++k) {
                float f = k / 5.f;
                float hw = s * 0.24f * (1.f - f);
                float cy = base.y + (tip.y - base.y) * f;
                ui.line({base.x - hw, cy}, {base.x + hw, cy}, 1.4f, col(162, 168, 180));
            }
            sf::Color bc = (st == INFECTED) ? Theme::BLOOD_RED : Theme::WARN_AMBER;
            ui.circle(tip, 4.0f, bc);
            if (animate && st != INFECTED) {
                float wv = std::fmod(time * 0.7f, 1.f);
                ui.circle(tip, 6.f + wv * 18.f, sf::Color::Transparent,
                          col(bc.r, bc.g, bc.b, static_cast<int>(150 * (1.f - wv))), 1.3f);
            }
            bTopY = tip.y - 6.f;
            break;
        }
        case B_POWER: {
            sf::Color hallW = tintState(col(94, 102, 114));
            sf::Color hallR = tintState(col(118, 126, 138));
            sf::Color towC  = tintState(col(132, 136, 144));
            Iso::isoBox(ui, {g.x - s * 0.36f, g.y + s * 0.14f}, s * 1.00f, s * 0.62f, s * 0.56f, hallW, hallR, winLit, true, seed, st == INFECTED);
            Iso::coolingTower(ui, {g.x + s * 0.18f, g.y - s * 0.08f}, s * 0.38f, s * 1.18f, towC, time, animate, st == INFECTED, seed);
            Iso::coolingTower(ui, {g.x + s * 0.72f, g.y + s * 0.12f}, s * 0.34f, s * 1.04f, towC, time, animate, st == INFECTED, seed + 4);
            bTopY = g.y - s * 1.48f;
            break;
        }
        case B_AIRPORT: {
            sf::Color rwyC = col(28, 32, 40);
            ui.poly({{g.x - s * 1.32f, g.y + s * 0.18f}, {g.x + s * 1.15f, g.y - s * 0.42f},
                     {g.x + s * 1.36f, g.y - s * 0.12f}, {g.x - s * 1.10f, g.y + s * 0.48f}},
                    rwyC, col(62, 68, 80), 1.f);
            ui.dashedLine({g.x - s * 1.06f, g.y + s * 0.28f}, {g.x + s * 1.12f, g.y - s * 0.26f},
                          1.6f, col(185, 190, 198, 175), 6.f, 5.f);
            sf::Color hWall = tintState(col(102, 110, 122));
            sf::Color hRoof = tintState(col(130, 140, 154));
            Iso::isoBox(ui, {g.x - s * 0.36f, g.y - s * 0.18f}, s * 0.96f, s * 0.56f, s * 0.52f, hWall, hRoof, winLit, false, seed, st == INFECTED);
            Iso::isoBox(ui, {g.x + s * 0.46f, g.y - s * 0.22f}, s * 0.42f, s * 0.34f, s * 1.08f,
                        tintState(col(126, 134, 146)), tintState(col(158, 166, 178)), winLit, true, seed + 1, st == INFECTED);
            sf::Vector2f ap = {g.x + s * 0.20f, g.y + s * 0.14f};
            ui.line({ap.x - s * 0.26f, ap.y + s * 0.06f}, {ap.x + s * 0.28f, ap.y - s * 0.07f}, 3.0f, col(175, 180, 188));
            ui.line({ap.x - s * 0.08f, ap.y - s * 0.18f}, {ap.x + s * 0.10f, ap.y + s * 0.18f}, 2.2f, col(158, 164, 172));
            bTopY = g.y - s * 1.38f;
            break;
        }
        case B_BRIDGE: {
            ui.poly({{g.x - s * 0.70f, g.y - s * 0.78f}, {g.x + s * 0.10f, g.y - s * 0.88f},
                     {g.x + s * 0.70f, g.y + s * 0.78f}, {g.x - s * 0.10f, g.y + s * 0.88f}},
                    col(18, 36, 52, 215), col(40, 68, 94, 160), 1.f);
            sf::Color deckC = tintState(col(76, 82, 94));
            ui.poly({{g.x - s * 1.25f, g.y + s * 0.18f}, {g.x + s * 1.08f, g.y - s * 0.36f},
                     {g.x + s * 1.26f, g.y - s * 0.06f}, {g.x - s * 1.06f, g.y + s * 0.48f}},
                    deckC, col(130, 138, 150), 1.2f);
            ui.dashedLine({g.x - s * 1.05f, g.y + s * 0.30f}, {g.x + s * 1.05f, g.y - s * 0.20f},
                          1.4f, Theme::WARN_AMBER, 5.f, 5.f);
            sf::Vector2f pL = {g.x - s * 0.48f, g.y + s * 0.12f};
            sf::Vector2f pR = {g.x + s * 0.48f, g.y - s * 0.12f};
            sf::Color steel = tintState(col(122, 130, 144));
            ui.line(pL, {pL.x, pL.y - s * 0.92f}, 3.5f, steel);
            ui.line(pR, {pR.x, pR.y - s * 0.92f}, 3.5f, steel);
            ui.line({pL.x, pL.y - s * 0.88f}, {pR.x, pR.y - s * 0.88f}, 2.4f, steel);
            ui.line({pL.x, pL.y - s * 0.86f}, {g.x - s * 1.15f, g.y + s * 0.24f}, 1.3f, col(152, 160, 172, 175));
            ui.line({pR.x, pR.y - s * 0.86f}, {g.x + s * 1.15f, g.y - s * 0.22f}, 1.3f, col(152, 160, 172, 175));
            bTopY = g.y - s * 1.18f;
            break;
        }
        case B_HOUSES: {
            sf::Color wA = tintState(col(146, 130, 114));
            sf::Color rA = tintState(col(124, 66, 58));
            sf::Color wB = tintState(col(128, 134, 144));
            sf::Color rB = tintState(col(94, 100, 112));
            Iso::isoBox(ui, {g.x + s * 0.34f, g.y - s * 0.18f}, s * 0.78f, s * 0.50f, s * 0.90f, wB, rB, winLit, true, seed, st == INFECTED);
            Iso::pitchedHouse(ui, {g.x - s * 0.44f, g.y + s * 0.04f}, s * 0.68f, s * 0.46f, s * 0.44f, wA, rA, rA, winLit, seed + 1, st == INFECTED);
            Iso::pitchedHouse(ui, {g.x + s * 0.16f, g.y + s * 0.26f}, s * 0.64f, s * 0.44f, s * 0.40f, wA, tintState(col(104, 72, 62)), rA, winLit, seed + 2, st == INFECTED);
            bTopY = g.y - s * 1.24f;
            break;
        }
        case B_STADIUM: {
            sf::Color wall = tintState(col(128, 134, 146));
            ui.ellipse({g.x + 4.f, g.y - s * 0.14f}, s * 1.14f, s * 0.70f, col(6, 8, 12, 130));
            ui.ellipse({g.x, g.y - s * 0.18f}, s * 1.12f, s * 0.68f, wall, col(20, 24, 30), 1.5f);
            ui.ellipse({g.x, g.y - s * 0.28f}, s * 0.76f, s * 0.44f,
                       st == INFECTED ? col(68, 34, 36) : col(48, 96, 62), col(185, 190, 198), 1.2f);
            bTopY = g.y - s * 0.95f;
            break;
        }
        case B_INDUSTRY: {
            sf::Color w = tintState(col(94, 100, 112));
            sf::Color rf = tintState(col(118, 124, 136));
            Iso::isoBox(ui, {g.x - s * 0.14f, g.y + s * 0.06f}, s * 1.22f, s * 0.72f, s * 0.66f, w, rf, winLit, true, seed, st == INFECTED);
            Iso::isoBox(ui, {g.x + s * 0.44f, g.y - s * 0.22f}, s * 0.30f, s * 0.24f, s * 1.05f,
                        tintState(col(112, 82, 74)), tintState(col(132, 98, 90)), winLit, false, seed, st == INFECTED, false);
            bTopY = g.y - s * 1.28f;
            break;
        }
        default: {
            sf::Color w = tintState(col(110, 118, 134));
            sf::Color rf = tintState(col(138, 146, 162));
            Iso::isoBox(ui, {g.x - s * 0.24f, g.y + s * 0.08f}, s * 0.96f, s * 0.64f, s * 0.88f, w, rf, winLit, true, seed, st == INFECTED);
            Iso::isoBox(ui, {g.x + s * 0.36f, g.y - s * 0.06f}, s * 0.64f, s * 0.48f, s * 0.62f, w, rf, winLit, true, seed + 2, st == INFECTED);
            bTopY = g.y - s * 1.18f;
            break;
        }
    }

    // Animated rising fire/smoke embers over INFECTED buildings
    if (st == INFECTED && animate) {
        for (int k = 0; k < 3; ++k) {
            float t = std::fmod(time * 0.42f + k * 0.33f + seed * 0.17f, 1.f);
            sf::Vector2f sm = {g.x + std::sin(t * 6.f + k) * 6.f, g.y - s * 0.6f - t * 34.f};
            int sa = static_cast<int>(130.f * (1.f - t));
            ui.circle(sm, 4.f + t * 8.f, col(28, 22, 24, sa));
            if (k == 0) ui.circle({g.x + 2.f, g.y - s * 0.55f - t * 14.f}, 2.2f, col(230, 96, 48, sa));
        }
    }

    // 3. Protected Sandbag / Shield indicator
    if (st == PROTECTED) {
        sf::Vector2f sp = {g.x + ringRx * 0.72f, g.y - s * 0.55f};
        ui.circle(sp, 8.f, col(18, 34, 48, 240), Theme::PROTECTED_CYAN, 1.5f);
        ui.icon(ICON_SHIELD, sp, 9.5f, Theme::LIGHT_GREY);
    }

    // 4. Compact floating Icon + Name + Population Pill
    float uiScale = std::clamp(1.f / std::sqrt(std::max(0.55f, zoom)), 0.75f, 1.15f);
    float badgeY = bTopY - 11.f * uiScale;
    float iconR = 8.5f * uiScale;
    ui.circle({g.x, badgeY}, iconR, (st == INFECTED) ? col(46, 16, 20, 245) : col(16, 20, 28, 245), ringCol, 1.5f);
    ui.icon(st == INFECTED ? ICON_BIOHAZARD : styleIcon(style), {g.x, badgeY}, 10.f * uiScale,
            st == INFECTED ? col(255, 110, 110) : (style == B_HOSPITAL ? Theme::BLOOD_RED : (type == HAVEN ? Theme::WARN_AMBER : ringCol)));

    float ly = g.y + ringRy + 4.f;
    std::string sub = (st == INFECTED) ? "INFECTED" : std::to_string(pop);
    unsigned nameSz = static_cast<unsigned>(std::clamp(11.f * uiScale, 9.f, 13.f));
    unsigned subSz  = static_cast<unsigned>(std::clamp(10.f * uiScale, 8.f, 11.f));
    float lw = std::max(ui.textWidth(name, nameSz, true), ui.textWidth(sub, subSz, true)) + 14.f;
    float lh = 26.f * uiScale;
    ui.rect(g.x - lw * 0.5f, ly, lw, lh, col(12, 15, 21, 226),
            selected ? Theme::LIGHT_GREY : col(ringCol.r, ringCol.g, ringCol.b, 145), selected ? 1.4f : 0.9f);
    ui.text(name, g.x, ly + 1.f, nameSz, Theme::LIGHT_GREY, true, 1);
    ui.text(sub, g.x, ly + 13.f * uiScale, subSz, st == INFECTED ? Theme::BLOOD_RED : ringCol, true, 1);
}

inline void drawBuildingPreview(Ui& ui, const std::string& name, LocType type, State st,
                                ThreatVisual tv, sf::FloatRect box, float time) {
    ui.rect(box.position.x, box.position.y, box.size.x, box.size.y, col(14, 18, 25));
    ui.gradRectV(box.position.x, box.position.y, box.size.x, box.size.y, col(20, 26, 36), col(14, 17, 23));
    for (float gx = box.position.x + 18.f; gx < box.position.x + box.size.x; gx += 28.f)
        ui.line({gx, box.position.y}, {gx, box.position.y + box.size.y}, 1.f, col(255, 255, 255, 7));

    sf::Vector2f c = {box.position.x + box.size.x * 0.5f, box.position.y + box.size.y * 0.62f};
    BStyle style = buildingStyle(name, type);
    sf::Color ringCol = threatColor(tv);
    ui.ellipse(c, 52.f, 22.f, col(16, 20, 28, 190), ringCol, 1.5f);

    sf::Color winLit = (st == INFECTED) ? col(212, 66, 48) : col(224, 178, 104);
    float s = 22.f;
    switch (style) {
        case B_HOSPITAL:
            Iso::isoBox(ui, {c.x - 10.f, c.y + 2.f}, 24.f, 15.f, 15.f, col(174, 180, 188), col(196, 202, 210), winLit, true, 1, st == INFECTED);
            {
                Iso::Face top = Iso::isoBox(ui, {c.x + 2.f, c.y - 2.f}, 28.f, 18.f, 22.f, col(180, 188, 198), col(206, 212, 220), winLit, true, 2, st == INFECTED, false);
                Iso::faceRect(ui, top, 0.40f, 0.15f, 0.60f, 0.85f, col(206, 40, 46));
                Iso::faceRect(ui, top, 0.15f, 0.40f, 0.85f, 0.60f, col(206, 40, 46));
            }
            break;
        case B_POWER:
            Iso::isoBox(ui, {c.x - 10.f, c.y + 3.f}, 24.f, 14.f, 13.f, col(94, 102, 114), col(118, 126, 138), winLit, true, 1, st == INFECTED);
            Iso::coolingTower(ui, {c.x + 6.f, c.y - 1.f}, 9.5f, 26.f, col(132, 136, 144), time, true, st == INFECTED, 1);
            Iso::coolingTower(ui, {c.x + 20.f, c.y + 4.f}, 8.5f, 22.f, col(132, 136, 144), time, true, st == INFECTED, 3);
            break;
        case B_TOWER:
            Iso::isoBox(ui, {c.x, c.y + 3.f}, 30.f, 18.f, 12.f, col(108, 116, 128), col(136, 144, 158), winLit, true, 1, st == INFECTED);
            ui.line({c.x - 5.f, c.y - 8.f}, {c.x, c.y - 44.f}, 2.f, col(174, 180, 190));
            ui.line({c.x + 5.f, c.y - 8.f}, {c.x, c.y - 44.f}, 2.f, col(132, 138, 148));
            ui.circle({c.x, c.y - 44.f}, 3.5f, Theme::WARN_AMBER);
            break;
        case B_AIRPORT:
            ui.line({c.x - 36.f, c.y + 8.f}, {c.x + 36.f, c.y - 10.f}, 8.f, col(28, 32, 40));
            ui.dashedLine({c.x - 32.f, c.y + 7.f}, {c.x + 32.f, c.y - 9.f}, 1.4f, Theme::LIGHT_GREY, 5.f, 4.f);
            Iso::isoBox(ui, {c.x - 10.f, c.y - 5.f}, 22.f, 13.f, 12.f, col(102, 110, 122), col(130, 140, 154), winLit, false, 1, st == INFECTED);
            Iso::isoBox(ui, {c.x + 12.f, c.y - 6.f}, 9.f, 8.f, 24.f, col(126, 134, 146), col(158, 166, 178), winLit, true, 2, st == INFECTED);
            break;
        case B_BRIDGE:
            ui.poly({{c.x - 16.f, c.y - 26.f}, {c.x + 4.f, c.y - 28.f}, {c.x + 16.f, c.y + 22.f}, {c.x - 4.f, c.y + 24.f}}, col(18, 36, 52));
            ui.line({c.x - 34.f, c.y + 6.f}, {c.x + 34.f, c.y - 10.f}, 8.f, col(76, 82, 94));
            ui.line({c.x - 12.f, c.y}, {c.x - 12.f, c.y - 22.f}, 2.5f, col(122, 130, 144));
            ui.line({c.x + 12.f, c.y - 6.f}, {c.x + 12.f, c.y - 28.f}, 2.5f, col(122, 130, 144));
            ui.line({c.x - 12.f, c.y - 22.f}, {c.x + 12.f, c.y - 28.f}, 2.f, col(122, 130, 144));
            break;
        case B_HOUSES:
            Iso::isoBox(ui, {c.x + 10.f, c.y - 4.f}, 18.f, 12.f, 20.f, col(128, 134, 144), col(94, 100, 112), winLit, true, 1, st == INFECTED);
            Iso::pitchedHouse(ui, {c.x - 10.f, c.y + 3.f}, 16.f, 11.f, 10.f, col(146, 130, 114), col(124, 66, 58), col(124, 66, 58), winLit, 2, st == INFECTED);
            break;
        default:
            Iso::isoBox(ui, {c.x, c.y + 2.f}, s * 1.2f, s * 0.72f, s * 0.9f, col(110, 118, 134), col(138, 146, 162), winLit, true, 1, st == INFECTED);
            break;
    }
    ui.rect(box.position.x, box.position.y, box.size.x, box.size.y, sf::Color::Transparent, Theme::BORDER_SUBTLE, 1.f);
}

#endif
