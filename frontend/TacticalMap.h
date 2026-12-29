// ============================================================================
//  TacticalMap.h - Clipped Interactive City Diorama with Zoom, Pan & Mini-Map
//  Uses an sf::RenderTexture viewport so zooming/panning clips cleanly inside
//  the centre map area. Every visible road strictly matches City::roads(i).
// ============================================================================
#ifndef TACTICAL_MAP_H
#define TACTICAL_MAP_H

#include "Buildings.h"
#include "../backend/Game.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

struct MapFx {
    sf::Vector2f p;
    float t = 0.f;
    float maxT = 1.8f;
    bool broken = false;
};

struct InfectionWave {
    int from = -1;
    int to = -1;
    bool wasProtected = false;
};

class TacticalMapUI {
public:
    static constexpr float MAP_X = 260.f;
    static constexpr float MAP_Y = 64.f;
    static constexpr float MAP_W = 734.f;
    static constexpr float MAP_H = 572.f;

    static constexpr float WORLD_W = 1480.f;
    static constexpr float WORLD_H = 1080.f;

    // Camera state in world coordinates
    sf::Vector2f camCenter = {WORLD_W * 0.5f, WORLD_H * 0.5f};
    float camZoom = 0.62f;
    sf::Vector2f fitCenter = {WORLD_W * 0.5f, WORLD_H * 0.5f};
    float fitZoom = 0.62f;

    sf::RenderTexture mapRT;
    bool rtReady = false;

    void ensureRT() {
        if (rtReady) return;
        if (mapRT.resize({static_cast<unsigned>(MAP_W), static_cast<unsigned>(MAP_H)})) {
            mapRT.setSmooth(true);
            rtReady = true;
        }
    }

    // Map toolbar buttons overlaid inside map top-right / bottom-right
    static Button zoomInBtn()    { return makeButton(MAP_X + MAP_W - 104.f, MAP_Y + 40.f, 28.f, 26.f, "+"); }
    static Button zoomOutBtn()   { return makeButton(MAP_X + MAP_W - 72.f,  MAP_Y + 40.f, 28.f, 26.f, "-"); }
    static Button zoomResetBtn() { return makeButton(MAP_X + MAP_W - 40.f,  MAP_Y + 40.f, 30.f, 26.f, "FIT"); }

    static sf::FloatRect miniMapRect() {
        return sf::FloatRect({MAP_X + MAP_W - 140.f, MAP_Y + MAP_H - 126.f}, {130.f, 94.f});
    }

    static bool inMapViewport(sf::Vector2f screenPt) {
        return screenPt.x >= MAP_X && screenPt.x <= MAP_X + MAP_W &&
               screenPt.y >= MAP_Y && screenPt.y <= MAP_Y + MAP_H;
    }

    static bool overMapControls(sf::Vector2f m) {
        return zoomInBtn().rect.contains(m) || zoomOutBtn().rect.contains(m) ||
               zoomResetBtn().rect.contains(m) || miniMapRect().contains(m) ||
               makeButton(484.f, 74.f, 104.f, 24.f, "FIELD GUIDE").rect.contains(m);
    }

    sf::View currentView() const {
        return sf::View(camCenter, {MAP_W / camZoom, MAP_H / camZoom});
    }

    sf::Vector2f screenToWorld(sf::Vector2f screenPt) const {
        float lx = screenPt.x - MAP_X;
        float ly = screenPt.y - MAP_Y;
        float viewW = MAP_W / camZoom;
        float viewH = MAP_H / camZoom;
        return {
            camCenter.x - viewW * 0.5f + (lx / MAP_W) * viewW,
            camCenter.y - viewH * 0.5f + (ly / MAP_H) * viewH
        };
    }

    void clampCamera() {
        camZoom = std::clamp(camZoom, 0.45f, 2.30f);
        camCenter.x = std::clamp(camCenter.x, 120.f, WORLD_W - 120.f);
        camCenter.y = std::clamp(camCenter.y, 100.f, WORLD_H - 100.f);
    }

    void zoomAt(sf::Vector2f screenPt, float factor) {
        sf::Vector2f before = screenToWorld(screenPt);
        camZoom = std::clamp(camZoom * factor, 0.45f, 2.30f);
        sf::Vector2f after = screenToWorld(screenPt);
        camCenter += (before - after);
        clampCamera();
    }

    void panByScreenDelta(sf::Vector2f screenDelta) {
        camCenter.x -= screenDelta.x / camZoom;
        camCenter.y -= screenDelta.y / camZoom;
        clampCamera();
    }

    void fitToNodes(const std::vector<sf::Vector2f>& npos) {
        if (npos.empty()) {
            fitCenter = camCenter = {WORLD_W * 0.5f, WORLD_H * 0.5f};
            fitZoom = camZoom = 0.62f;
            return;
        }
        float minX = npos[0].x, maxX = npos[0].x, minY = npos[0].y, maxY = npos[0].y;
        for (const auto& p : npos) {
            minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
        }
        float padX = 165.f, padY = 140.f;
        float spanW = std::max(300.f, (maxX - minX) + padX * 2.f);
        float spanH = std::max(240.f, (maxY - minY) + padY * 2.f);
        fitZoom = std::clamp(std::min(MAP_W / spanW, MAP_H / spanH), 0.46f, 1.08f);
        fitCenter = {(minX + maxX) * 0.5f, (minY + maxY) * 0.5f + 10.f};
        camZoom = fitZoom;
        camCenter = fitCenter;
        clampCamera();
    }

    void resetView() {
        camZoom = fitZoom;
        camCenter = fitCenter;
        clampCamera();
    }

    void focusOn(sf::Vector2f worldPt) {
        camCenter = worldPt;
        camZoom = std::max(camZoom, 0.92f);
        clampCamera();
    }

    // Generous non-overlapping world layout in [0..WORLD_W] x [0..WORLD_H]
    static std::vector<sf::Vector2f> computeLayout(const City& c) {
        int n = c.size();
        std::vector<sf::Vector2f> pos(n);
        if (n == 0) return pos;

        bool hasGrid = false;
        int maxR = 0, maxC = 0;
        for (int i = 0; i < n; i++) {
            if (c.loc(i).row != 0 || c.loc(i).col != 0) hasGrid = true;
            maxR = std::max(maxR, c.loc(i).row);
            maxC = std::max(maxC, c.loc(i).col);
        }
        float mx = 170.f, myTop = 160.f, myBot = 160.f;
        if (hasGrid) {
            for (int i = 0; i < n; i++) {
                float fx = maxC == 0 ? 0.5f : static_cast<float>(c.loc(i).col) / maxC;
                float fy = maxR == 0 ? 0.5f : static_cast<float>(c.loc(i).row) / maxR;
                pos[i] = {mx + fx * (WORLD_W - 2.f * mx), myTop + fy * (WORLD_H - myTop - myBot)};
            }
            return pos;
        }

        // Force-directed layout with wide spacing so buildings & labels never overlap
        std::vector<sf::Vector2f> p(n), disp(n);
        for (int i = 0; i < n; i++) {
            float a = 2.f * PI_F * i / n;
            p[i] = {std::cos(a) * 440.f + (i % 3) * 19.f, std::sin(a) * 320.f + (i % 5) * 13.f};
        }
        float k = std::sqrt(WORLD_W * WORLD_H / std::max(1, n)) * 0.80f;
        float temp = 120.f;
        for (int it = 0; it < 300; it++) {
            for (int i = 0; i < n; i++) disp[i] = {0.f, 0.f};
            for (int i = 0; i < n; i++) {
                for (int j = i + 1; j < n; j++) {
                    float dx = p[i].x - p[j].x, dy = p[i].y - p[j].y;
                    float d = std::max(std::sqrt(dx * dx + dy * dy), 0.01f);
                    float f = k * k / d;
                    disp[i].x += dx / d * f; disp[i].y += dy / d * f;
                    disp[j].x -= dx / d * f; disp[j].y -= dy / d * f;
                }
            }
            for (int i = 0; i < n; i++) {
                for (EdgeNode* e = c.roads(i); e != nullptr; e = e->next) {
                    if (e->to < i) continue;
                    int j = e->to;
                    float dx = p[i].x - p[j].x, dy = p[i].y - p[j].y;
                    float d = std::max(std::sqrt(dx * dx + dy * dy), 0.01f);
                    float f = d * d / k;
                    disp[i].x -= dx / d * f; disp[i].y -= dy / d * f;
                    disp[j].x += dx / d * f; disp[j].y += dy / d * f;
                }
            }
            for (int i = 0; i < n; i++) {
                float len = std::max(std::sqrt(disp[i].x * disp[i].x + disp[i].y * disp[i].y), 0.01f);
                float step = std::min(len, temp);
                p[i].x += disp[i].x / len * step;
                p[i].y += disp[i].y / len * step;
            }
            temp *= 0.97f;
        }
        float minX = p[0].x, maxX = p[0].x, minY = p[0].y, maxY = p[0].y;
        for (int i = 1; i < n; i++) {
            minX = std::min(minX, p[i].x); maxX = std::max(maxX, p[i].x);
            minY = std::min(minY, p[i].y); maxY = std::max(maxY, p[i].y);
        }
        float sx = (WORLD_W - 2.f * mx) / std::max(maxX - minX, 1.f);
        float sy = (WORLD_H - myTop - myBot) / std::max(maxY - minY, 1.f);
        for (int i = 0; i < n; i++)
            pos[i] = {mx + (p[i].x - minX) * sx, myTop + (p[i].y - minY) * sy};

        // Strict minimum separation pass (ellipse-weighted so wide labels don't collide)
        float x0 = 130.f, x1 = WORLD_W - 130.f, y0 = 130.f, y1 = WORLD_H - 130.f;
        const float minD = 152.f;
        for (int it = 0; it < 500; it++) {
            bool moved = false;
            for (int i = 0; i < n; i++) {
                for (int j = i + 1; j < n; j++) {
                    float ex = (pos[j].x - pos[i].x) * 0.72f, ey = pos[j].y - pos[i].y;
                    float d = std::sqrt(ex * ex + ey * ey);
                    if (d >= minD) continue;
                    moved = true;
                    if (d < 0.01f) { ex = 1.f; ey = 0.5f; d = std::sqrt(ex * ex + ey * ey); }
                    float push = (minD - d) * 0.5f;
                    float mvx = ex / d * push / 0.72f, mvy = ey / d * push;
                    pos[i].x -= mvx; pos[i].y -= mvy;
                    pos[j].x += mvx; pos[j].y += mvy;
                }
            }
            for (int i = 0; i < n; i++) {
                pos[i].x = std::max(x0, std::min(x1, pos[i].x));
                pos[i].y = std::max(y0, std::min(y1, pos[i].y));
            }
            if (!moved) break;
        }
        return pos;
    }

    static float computeScale(const std::vector<sf::Vector2f>& npos) {
        int n = static_cast<int>(npos.size());
        if (n <= 1) return 1.15f;
        float sum = 0.f;
        for (int i = 0; i < n; ++i) {
            float best = 1e9f;
            for (int j = 0; j < n; ++j) {
                if (i != j) best = std::min(best, std::hypot(npos[i].x - npos[j].x, npos[i].y - npos[j].y));
            }
            sum += best;
        }
        return std::max(0.92f, std::min(1.28f, (sum / n) / 170.f));
    }

    static void classifyThreats(const City& c, const int dist[], ThreatVisual out[]) {
        for (int i = 0; i < c.size(); ++i) {
            State st = c.loc(i).state;
            if (st == INFECTED) {
                bool touchesSafe = false;
                for (EdgeNode* e = c.roads(i); e != nullptr; e = e->next) {
                    if (!e->blocked && c.loc(e->to).state != INFECTED) { touchesSafe = true; break; }
                }
                out[i] = touchesSafe ? TV_INFECTED : TV_LOST;
            } else if (st == PROTECTED) {
                out[i] = TV_PROTECTED;
            } else {
                if (dist[i] == 1) out[i] = TV_HIGH_RISK;
                else if (dist[i] == 2) out[i] = TV_THREATENED;
                else out[i] = TV_SAFE;
            }
        }
    }

    static float nodeRadius(const City& c, float bScale, int id) {
        return bScale * (24.f + std::min(11.f, std::sqrt(static_cast<float>(c.loc(id).population)) / 4.8f));
    }

    static bool overNode(sf::Vector2f worldPt, const City& c, const std::vector<sf::Vector2f>& npos,
                         float bScale, int id, float extra = 0.f) {
        float r = nodeRadius(c, bScale, id);
        float dx = worldPt.x - npos[id].x;
        float dy = worldPt.y - (npos[id].y - r * 0.25f);
        float rr = r * 1.48f + extra;
        return dx * dx + dy * dy <= rr * rr;
    }

    void draw(Ui& ui, const Game& game, const std::vector<sf::Vector2f>& npos,
              float bScale, sf::Vector2f screenMouse, sf::Vector2f shakeOffset, float time, bool animate,
              int selected, int hoveredNode, int hoverA, int hoverB,
              bool showForecast, bool showChoke, const int chokeA[], const int chokeB[], int nChoke,
              bool hintShown, const Plan& hintPlan, bool convoyOpen,
              const float flash[], const std::vector<MapFx>& fx,
              float nightProgress, const std::vector<InfectionWave>& waves,
              int tipA, int tipB, bool selectDemolition, int previewA, int previewB,
              const DemolitionPreview* demolition) {
        ensureRT();
        const City& c = game.getCity();

        // Outer map frame on main window
        ui.glassPanel(MAP_X, MAP_Y, MAP_W, MAP_H, Theme::MIL_GREEN, col(14, 17, 23));

        int dist[MAXLOC];
        distanceFromInfection(c, dist);
        ThreatVisual tv[MAXLOC];
        classifyThreats(c, dist, tv);

        int riskRank[MAXLOC]{};
        if (showForecast) {
            RiskEntry top[MAXLOC];
            int k = game.riskReport(top, 3);
            for (int i = 0; i < k; ++i) riskRank[top[i].id] = i + 1;
        }

        int storm = game.stormWarning() ? STORM_BONUS : 0;

        // ---- 1. Render clipped world diorama inside mapRT ----
        if (rtReady) {
            mapRT.clear(col(15, 19, 25));
            sf::View cam = currentView();
            cam.move({-shakeOffset.x / camZoom, -shakeOffset.y / camZoom});
            mapRT.setView(cam);
            ui.setTarget(mapRT);

            drawCityTerrain(ui, c, npos, game.level().title, time, animate);

            // Outbreak atmospheric ground haze under infected sectors
            for (int i = 0; i < c.size(); ++i) {
                if (c.loc(i).state == INFECTED) {
                    float hp = animate ? (0.85f + 0.15f * std::sin(time * 2.2f + i)) : 0.9f;
                    ui.ellipse(npos[i], 130.f, 92.f, col(150, 28, 34, static_cast<int>(42 * hp)));
                    ui.ellipse(npos[i], 85.f, 60.f, col(184, 42, 46, static_cast<int>(38 * hp)));
                }
            }

            // Choke point highlight
            if (showChoke) {
                for (int k = 0; k < nChoke; ++k) {
                    ui.line(npos[chokeA[k]], npos[chokeB[k]], 20.f, col(180, 100, 225, 95));
                }
            }

            float pulse = animate ? (0.5f + 0.5f * std::sin(time * 5.2f)) : 0.7f;

            // Backend graph roads (ONLY real edges from City::roads)
            for (int i = 0; i < c.size(); ++i) {
                for (EdgeNode* e = c.roads(i); e != nullptr; e = e->next) {
                    if (e->to < i) continue;
                    int j = e->to;
                    sf::Vector2f pa = npos[i], pb = npos[j];

                    bool bothInf = (c.loc(i).state == INFECTED && c.loc(j).state == INFECTED);
                    bool oneInf = (c.loc(i).state == INFECTED || c.loc(j).state == INFECTED);
                    bool threatened = (tv[i] == TV_HIGH_RISK || tv[j] == TV_HIGH_RISK ||
                                       tv[i] == TV_THREATENED || tv[j] == TV_THREATENED);
                    bool isTip = (tipA == i && tipB == j) || (tipA == j && tipB == i);
                    bool isHover = (hoverA == i && hoverB == j) || (hoverA == j && hoverB == i);

                    // Multi-layered realistic road bed
                    ui.line(pa, pb, 16.f, col(10, 12, 16, 235));
                    ui.line(pa, pb, 11.f, col(32, 37, 46));

                    sf::Color laneCol = bothInf ? col(128, 36, 40, 200)
                                      : (oneInf ? col(205, 62, 68, 225)
                                      : (threatened ? col(205, 152, 62, 180) : col(86, 148, 108, 145)));

                    if (e->blocked) {
                        sf::Color bc = (e->strength >= 2) ? Theme::PROTECTED_CYAN
                                     : (oneInf ? Theme::lerpColor(Theme::WARN_AMBER, Theme::BLOOD_RED, pulse) : Theme::WARN_AMBER);
                        ui.line(pa, pb, 5.f, col(bc.r, bc.g, bc.b, 85));
                        if (e->strength >= 2) ui.line(pa, pb, 4.f, bc);
                        else ui.dashedLine(pa, pb, 4.f, bc, 11.f, 7.f);

                        sf::Vector2f mid = {(pa.x + pb.x) * 0.5f, (pa.y + pb.y) * 0.5f};
                        ui.chamferPanel(mid.x - 14.f, mid.y - 11.f, 28.f, 22.f, 4.f, col(18, 22, 30, 245), bc, 1.8f);
                        ui.text(e->strength >= 2 ? "II" : "I", mid.x, mid.y - 9.f, 12, bc, true, 1);
                        if (isHover) ui.line(pa, pb, 3.f, Theme::LIGHT_GREY);
                    } else {
                        ui.line(pa, pb, isHover ? 7.f : 4.2f, isHover ? Theme::LIGHT_GREY : (isTip ? Theme::WARN_AMBER : laneCol));
                        ui.dashedLine(pa, pb, 1.4f, col(225, 228, 232, 115), 10.f, 10.f);

                        if (oneInf && !bothInf) {
                            int src = (c.loc(i).state == INFECTED) ? i : j;
                            int dst = (src == i) ? j : i;
                            sf::Vector2f ps = npos[src], pd = npos[dst];
                            sf::Vector2f dir = {pd.x - ps.x, pd.y - ps.y};
                            float len = std::max(1.f, std::hypot(dir.x, dir.y));
                            sf::Vector2f u = {dir.x / len, dir.y / len};
                            sf::Vector2f a1 = {ps.x + u.x * 38.f, ps.y + u.y * 38.f};
                            sf::Vector2f a2 = {pd.x - u.x * 38.f, pd.y - u.y * 38.f};
                            if (showForecast) {
                                ui.arrow(a1, a2, 3.f, Theme::BLOOD_RED, 11.f);
                                sf::Vector2f mid = {(a1.x + a2.x) * 0.5f, (a1.y + a2.y) * 0.5f};
                                int effChance = std::min(95, e->spread + storm);
                                ui.rect(mid.x - 18.f, mid.y - 10.f, 36.f, 19.f, col(24, 14, 18, 235), Theme::BLOOD_RED, 1.2f);
                                ui.text(std::to_string(effChance) + "%", mid.x, mid.y - 8.f, 11, Theme::LIGHT_GREY, true, 1);
                            } else if (animate) {
                                for (int k = 0; k < 2; ++k) {
                                    float t = std::fmod(time * 0.55f + k * 0.5f, 1.f);
                                    ui.circle({ps.x + dir.x * t, ps.y + dir.y * t}, 4.5f,
                                              col(230, 72, 72, static_cast<int>(220 * (1.f - t))));
                                }
                            }
                        } else if (showForecast && dist[i] > 0 && dist[j] > 0 && std::abs(dist[i] - dist[j]) == 1) {
                            int src = (dist[i] < dist[j]) ? i : j;
                            int dst = (src == i) ? j : i;
                            if (dist[src] == 1 && c.loc(src).state == SAFE) {
                                sf::Vector2f ps = npos[src], pd = npos[dst];
                                float len = std::max(1.f, std::hypot(pd.x - ps.x, pd.y - ps.y));
                                sf::Vector2f u = {(pd.x - ps.x) / len, (pd.y - ps.y) / len};
                                ui.arrow({ps.x + u.x * 40.f, ps.y + u.y * 40.f},
                                         {pd.x - u.x * 40.f, pd.y - u.y * 40.f},
                                         2.2f, col(212, 163, 75, 190), 9.f);
                            }
                        }
                    }
                    if (selectDemolition)
                        ui.dashedLine(pa, pb, 2.f, Theme::WARN_AMBER, 7.f, 8.f);
                }
            }

            if (demolition && demolition->valid && c.valid(previewA) && c.valid(previewB)) {
                ui.dashedLine(npos[previewA], npos[previewB], 7.f, Theme::BLOOD_RED, 9.f, 7.f);
                for (int id : demolition->strandedLocations)
                    ui.circle(npos[id], 35.f, col(0, 0, 0, 0), Theme::WARN_AMBER, 3.f);
                for (int id : demolition->isolatedLocations)
                    if (c.loc(id).state == INFECTED)
                        ui.circle(npos[id], 32.f, col(0, 0, 0, 0), Theme::BLOOD_RED, 3.f);
                for (int id : demolition->protectedLocations)
                    ui.circle(npos[id], 32.f, col(0, 0, 0, 0), Theme::SAFE_GREEN, 3.f);
            }

            // Hint roads
            if (hintShown) {
                for (int k = 0; k < hintPlan.count; ++k) {
                    if (hintPlan.moves[k].type == ACTION_BLOCK) {
                        ui.dashedLine(npos[hintPlan.moves[k].a], npos[hintPlan.moves[k].b], 6.f, Theme::PROTECTED_CYAN, 10.f, 6.f);
                    }
                }
            }

            // Night infection wave particles
            if (nightProgress > 0.f && !waves.empty()) {
                float waveT = std::clamp(1.f - nightProgress, 0.f, 1.f);
                for (size_t wi = 0; wi < waves.size(); ++wi) {
                    if (waves[wi].from < 0 || waves[wi].to < 0) continue;
                    sf::Vector2f ps = npos[waves[wi].from], pd = npos[waves[wi].to];
                    float localT = std::clamp(waveT * 1.4f - static_cast<float>(wi) * 0.1f, 0.f, 1.f);
                    sf::Vector2f cur = {ps.x + (pd.x - ps.x) * localT, ps.y + (pd.y - ps.y) * localT};
                    ui.line(ps, cur, 5.f, Theme::BLOOD_RED);
                    ui.circle(cur, 8.f, col(255, 80, 80, 235), Theme::WARN_AMBER, 1.8f);
                }
            }

            // Barricade combat ripples
            for (size_t k = 0; k < fx.size(); ++k) {
                float f = std::clamp(fx[k].t / fx[k].maxT, 0.f, 1.f);
                float rad = 16.f + (1.f - f) * 58.f;
                ui.circle(fx[k].p, rad, sf::Color::Transparent,
                          fx[k].broken ? col(225, 70, 70, static_cast<int>(240 * f))
                                       : col(215, 167, 68, static_cast<int>(240 * f)), 3.2f);
            }

            // Draw landmark buildings back-to-front
            int order[MAXLOC];
            for (int i = 0; i < c.size(); ++i) order[i] = i;
            std::sort(order, order + c.size(), [&](int x, int y) { return npos[x].y < npos[y].y; });

            bool convoyUp = convoyOpen && game.hasConvoy();
            for (int k = 0; k < c.size(); ++k) {
                int i = order[k];
                const Location& L = c.loc(i);
                float r = nodeRadius(c, bScale, i);
                drawTacticalNode(ui, L.name, L.type, L.state, tv[i], L.population, i, npos[i], r,
                                 time, i == selected, i == hoveredNode, convoyUp && game.canSettle(i),
                                 animate, camZoom);

                if (flash[i] > 0.f) {
                    ui.ellipse(npos[i], r * 1.7f + (1.f - flash[i]) * 85.f, r * 1.1f + (1.f - flash[i]) * 50.f,
                               sf::Color::Transparent, col(230, 68, 68, static_cast<int>(255 * flash[i])), 3.5f);
                }
                if (riskRank[i] > 0) {
                    ui.rect(npos[i].x - 15.f, npos[i].y - r * 1.85f - 16.f, 30.f, 17.f, Theme::HIGH_ORANGE, Theme::BG_NEAR_BLACK, 1.f);
                    ui.text("#" + std::to_string(riskRank[i]), npos[i].x, npos[i].y - r * 1.85f - 15.f, 11, Theme::BG_NEAR_BLACK, true, 1);
                }
                if (hintShown) {
                    for (int hk = 0; hk < hintPlan.count; ++hk) {
                        if (hintPlan.moves[hk].type == ACTION_PROTECT && hintPlan.moves[hk].a == i) {
                            ui.ellipse(npos[i], r * 1.95f, r * 1.25f, sf::Color::Transparent, Theme::PROTECTED_CYAN, 2.8f);
                        }
                    }
                }
            }

            auto operationMarker = [&](int id, const std::string& label, sf::Color color) {
                if (!c.valid(id)) return;
                float r = nodeRadius(c, bScale, id);
                ui.ellipse(npos[id], r * 1.85f, r * 1.2f, sf::Color::Transparent, color, 3.f);
                ui.text(label, npos[id].x, npos[id].y - r * 1.8f - 20.f, 12, color, true, 1);
            };
            if (game.chapterMission() == CH_ESCORT) operationMarker(game.convoyPosition(), "CONVOY", Theme::PROTECTED_CYAN);
            if (game.chapterMission() == CH_POWER) operationMarker(game.poweredFacility(), "POWER", Theme::WARN_AMBER);
            if (game.chapterMission() == CH_EXTRACTION)
                for (int i = 0; i < c.size(); ++i)
                    if (game.siteRegistered(i)) operationMarker(i, "REGISTERED", Theme::SAFE_GREEN);

            // Drifting apocalyptic smoke & ember particles over city map
            if (animate) {
                for (int k = 0; k < 7; ++k) {
                    float fx0 = std::fmod(time * (14.f + k * 2.5f) + k * 230.f, WORLD_W + 300.f) - 150.f;
                    float fy0 = 140.f + (k % 4) * 230.f;
                    ui.ellipse({fx0, fy0}, 190.f, 75.f, col(24, 28, 34, 28));
                }
                for (int k = 0; k < 22; ++k) {
                    float ph = std::fmod(time * (0.08f + (k % 4) * 0.02f) + k * 0.13f, 1.f);
                    float ex = 90.f + ((k * 137) % static_cast<int>(WORLD_W - 180)) + std::sin(time + k) * 18.f;
                    float ey = WORLD_H - 60.f - ph * 820.f;
                    int ea = static_cast<int>(130.f * (1.f - ph) * std::sin(ph * PI_F));
                    ui.circle({ex, ey}, (k % 3 == 0) ? 2.6f : 1.7f,
                              (k % 2 == 0) ? col(220, 105, 48, ea) : col(195, 58, 62, ea));
                }
            }

            mapRT.display();
            ui.resetTarget();

            sf::Sprite mapSpr(mapRT.getTexture());
            mapSpr.setPosition({MAP_X + 1.f, MAP_Y + 2.f});
            mapSpr.setScale({(MAP_W - 2.f) / MAP_W, (MAP_H - 3.f) / MAP_H});
            ui.win.draw(mapSpr);
        }

        // ---- 2. Overlay HUD inside Map Viewport ----
        ui.rect(MAP_X + 10.f, MAP_Y + 10.f, 208.f, 24.f, col(14, 17, 24, 224), Theme::BORDER_SUBTLE, 1.f);
        ui.text("TACTICAL CITY NETWORK", MAP_X + 20.f, MAP_Y + 15.f, 10, Theme::MIL_GREEN, true);

        if (showForecast) {
            ui.rect(MAP_X + MAP_W - 182.f, MAP_Y + 10.f, 172.f, 24.f, col(42, 18, 22, 225), Theme::BLOOD_RED, 1.f);
            ui.text("FORECAST OVERLAY ON", MAP_X + MAP_W - 96.f, MAP_Y + 15.f, 10, Theme::WARN_AMBER, true, 1);
        }

        // Zoom + / - / FIT buttons
        Button zi = zoomInBtn(), zo = zoomOutBtn(), zr = zoomResetBtn();
        ui.tacticalButton(zi, zi.rect.contains(screenMouse), Theme::NEUTRAL_BLUE, false, 13);
        ui.tacticalButton(zo, zo.rect.contains(screenMouse), Theme::NEUTRAL_BLUE, false, 13);
        ui.tacticalButton(zr, zr.rect.contains(screenMouse), Theme::MIL_GREEN, false, 10);

        drawMiniMap(ui, c, npos, tv);
        drawLegend(ui);

        if (tipA != -1 && tipB != -1 && !overMapControls(screenMouse)) {
            drawRoadTip(ui, c, screenMouse, tipA, tipB, storm);
        }
    }

    // Returns true if a map camera control (+/-/FIT or minimap) consumed the click
    bool handleOverlayClick(sf::Vector2f screenPt) {
        if (zoomInBtn().rect.contains(screenPt)) {
            zoomAt({MAP_X + MAP_W * 0.5f, MAP_Y + MAP_H * 0.5f}, 1.22f);
            return true;
        }
        if (zoomOutBtn().rect.contains(screenPt)) {
            zoomAt({MAP_X + MAP_W * 0.5f, MAP_Y + MAP_H * 0.5f}, 0.82f);
            return true;
        }
        if (zoomResetBtn().rect.contains(screenPt)) {
            resetView();
            return true;
        }
        sf::FloatRect mm = miniMapRect();
        if (mm.contains(screenPt)) {
            float fx = (screenPt.x - mm.position.x) / mm.size.x;
            float fy = (screenPt.y - mm.position.y) / mm.size.y;
            camCenter = {fx * WORLD_W, fy * WORLD_H};
            clampCamera();
            return true;
        }
        return false;
    }

private:
    static void drawCityTerrain(Ui& ui, const City& c, const std::vector<sf::Vector2f>& npos,
                                const std::string& title, float time, bool animate) {
        if (ui.assets.hasMapBg) {
            ui.drawCoverTexture(ui.assets.texMapBg, sf::FloatRect({0.f, 0.f}, {WORLD_W, WORLD_H}),
                                col(168, 174, 180));
            // Subtle dark tactical wash so roads & status rings stay crisp
            ui.rect(0.f, 0.f, WORLD_W, WORLD_H, col(12, 15, 20, 105));
        } else {
            for (int gx = 0; gx < 22; ++gx) {
                for (int gy = 0; gy < 16; ++gy) {
                    float bx = 36.f + gx * 65.f;
                    float by = 32.f + gy * 65.f;
                    int h = (gx * 13 + gy * 7) % 11;
                    if (h < 4) {
                        ui.rect(bx, by, 48.f, 48.f, col(22, 26, 35, 175), col(32, 38, 48, 105), 1.f);
                        ui.rect(bx + 10.f, by + 10.f, 28.f, 28.f, col(17, 20, 27, 160));
                    } else if (h == 5) {
                        ui.rect(bx + 2.f, by + 2.f, 44.f, 44.f, col(22, 34, 28, 125));
                    } else {
                        ui.rect(bx + 4.f, by + 4.f, 40.f, 40.f, col(19, 23, 31, 130));
                    }
                }
            }
        }
        (void)time; (void)animate;

        // Continuous river channel when level has river/bridge geography
        bool hasRiver = (title.find("Hospital") != std::string::npos || title.find("Bridge") != std::string::npos);
        for (int i = 0; i < c.size() && !hasRiver; ++i) {
            if (buildingStyle(c.loc(i).name, c.loc(i).type) == B_BRIDGE) hasRiver = true;
        }
        if (hasRiver) {
            float rx = WORLD_W * 0.46f;
            for (int i = 0; i < c.size(); ++i) {
                if (buildingStyle(c.loc(i).name, c.loc(i).type) == B_BRIDGE) {
                    rx = npos[i].x;
                    break;
                }
            }
            std::vector<sf::Vector2f> river = {
                {rx - 48.f, 0.f}, {rx + 38.f, 0.f},
                {rx + 58.f, WORLD_H * 0.5f}, {rx + 30.f, WORLD_H},
                {rx - 54.f, WORLD_H}, {rx - 24.f, WORLD_H * 0.5f}
            };
            ui.poly(river, col(14, 30, 46, 224), col(38, 66, 92, 165), 2.5f);
        }
    }

    void drawMiniMap(Ui& ui, const City& c, const std::vector<sf::Vector2f>& npos, const ThreatVisual tv[]) const {
        sf::FloatRect mm = miniMapRect();
        ui.rect(mm.position.x, mm.position.y, mm.size.x, mm.size.y, col(12, 15, 21, 232), Theme::BORDER_STRONG, 1.f);
        ui.text("MINI-MAP", mm.position.x + 6.f, mm.position.y + 3.f, 8, Theme::MUTED_GREY, true);

        float sx = mm.size.x / WORLD_W;
        float sy = mm.size.y / WORLD_H;

        for (int i = 0; i < c.size(); ++i) {
            for (EdgeNode* e = c.roads(i); e != nullptr; e = e->next) {
                if (e->to < i) continue;
                ui.line({mm.position.x + npos[i].x * sx, mm.position.y + npos[i].y * sy},
                        {mm.position.x + npos[e->to].x * sx, mm.position.y + npos[e->to].y * sy},
                        1.f, e->blocked ? Theme::WARN_AMBER : col(75, 86, 102));
            }
        }
        for (int i = 0; i < c.size(); ++i) {
            ui.circle({mm.position.x + npos[i].x * sx, mm.position.y + npos[i].y * sy},
                      2.6f, threatColor(tv[i]));
        }

        // Current viewport rectangle on mini-map
        float vw = (MAP_W / camZoom) * sx;
        float vh = (MAP_H / camZoom) * sy;
        float vx = mm.position.x + camCenter.x * sx - vw * 0.5f;
        float vy = mm.position.y + camCenter.y * sy - vh * 0.5f;
        ui.rect(std::clamp(vx, mm.position.x, mm.position.x + mm.size.x - 8.f),
                std::clamp(vy, mm.position.y, mm.position.y + mm.size.y - 8.f),
                std::min(vw, mm.size.x), std::min(vh, mm.size.y),
                sf::Color::Transparent, Theme::LIGHT_GREY, 1.f);
    }

    static void drawLegend(Ui& ui) {
        float ly = MAP_Y + MAP_H - 24.f;
        ui.rect(MAP_X + 1.f, ly - 4.f, MAP_W - 2.f, 27.f, col(12, 15, 21, 228));
        struct Leg { sf::Color c; const char* lbl; float x; };
        Leg legs[] = {
            {Theme::SAFE_GREEN, "SAFE", MAP_X + 14.f},
            {Theme::WARN_AMBER, "THREATENED", MAP_X + 74.f},
            {Theme::HIGH_ORANGE, "HIGH RISK", MAP_X + 174.f},
            {Theme::BLOOD_RED, "INFECTED", MAP_X + 266.f},
            {Theme::DARK_RED, "LOST", MAP_X + 348.f},
            {Theme::PROTECTED_CYAN, "PROTECTED", MAP_X + 408.f}
        };
        for (const auto& l : legs) {
            ui.circle({l.x, ly + 8.f}, 4.5f, l.c);
            ui.text(l.lbl, l.x + 9.f, ly + 1.f, 9, Theme::MUTED_GREY, true);
        }
        ui.text("Scroll: Zoom  |  Drag: Pan", MAP_X + MAP_W - 12.f, ly + 1.f, 9, Theme::MUTED_GREY, false, 2);
    }

    static void drawRoadTip(Ui& ui, const City& c, sf::Vector2f m, int a, int b, int storm) {
        std::string t = c.loc(a).name + "  <->  " + c.loc(b).name;
        std::string t2;
        sf::Color tc = Theme::HIGH_ORANGE;
        if (c.isBlocked(a, b)) {
            t2 = "Barricade Strength: " + std::to_string(c.strength(a, b)) + " / 2";
            tc = Theme::WARN_AMBER;
        } else {
            int eff = std::min(95, c.spread(a, b) + storm);
            t2 = "Spread Risk / Night: " + std::to_string(eff) + "%";
            if (storm > 0) t2 += " (Storm +" + std::to_string(storm) + "%)";
        }
        float w = std::max(ui.textWidth(t, 12, true), ui.textWidth(t2, 11, true)) + 22.f;
        float x = std::min(m.x + 14.f, Theme::DESIGN_W - w - 12.f);
        float y = std::min(m.y + 16.f, Theme::DESIGN_H - 56.f);
        ui.glassPanel(x, y, w, 44.f, tc, col(14, 17, 24, 242));
        ui.text(t, x + 10.f, y + 6.f, 12, Theme::LIGHT_GREY, true);
        ui.text(t2, x + 10.f, y + 24.f, 11, tc, true);
    }
};

#endif
