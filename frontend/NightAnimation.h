// ============================================================================
//  NightAnimation.h - Night Phase Simulation Effects & Infection Wave Tracker
//  Uses real backend spread results & RoadHit events without altering rules.
// ============================================================================
#ifndef NIGHT_ANIMATION_H
#define NIGHT_ANIMATION_H

#include "TacticalMap.h"
#include "AudioEngine.h"
#include "../backend/Game.h"
#include <cmath>
#include <string>
#include <vector>

class NightAnimationController {
public:
    float nightTimer = 0.f;
    static constexpr float NIGHT_DURATION = 2.6f;
    std::string nightLabel;
    float shakeTimer = 0.f;
    float shakeIntensity = 0.f;
    float heartbeatCooldown = 0.f;
    std::vector<InfectionWave> waves;

    void reset() {
        nightTimer = 0.f;
        shakeTimer = 0.f;
        shakeIntensity = 0.f;
        heartbeatCooldown = 0.f;
        waves.clear();
        nightLabel.clear();
    }

    void beginNight(int dayNum, const City& c, const int beforeState[],
                    const std::vector<RoadHit>& hits, AudioEngine& audio, bool animationsOn) {
        waves.clear();
        int newlyInfected = 0;
        int overruns = 0;

        for (int i = 0; i < c.size(); ++i) {
            if (beforeState[i] != INFECTED && c.loc(i).state == INFECTED) {
                newlyInfected++;
                if (beforeState[i] == PROTECTED) overruns++;
                // Find an already-infected neighbor along an open road for the spread visual
                int src = -1;
                for (EdgeNode* e = c.roads(i); e != nullptr; e = e->next) {
                    if (!e->blocked && beforeState[e->to] == INFECTED) {
                        src = e->to;
                        break;
                    }
                }
                if (src >= 0) {
                    waves.push_back({src, i, beforeState[i] == PROTECTED});
                }
            }
        }

        nightLabel = "NIGHT " + std::to_string(dayNum);
        nightTimer = animationsOn ? NIGHT_DURATION : 0.9f;

        bool anyBroken = false;
        for (const auto& h : hits) if (h.broken) { anyBroken = true; break; }

        if (newlyInfected > 0) audio.playGroan();
        if (anyBroken) audio.playBreak();
        else if (!hits.empty()) audio.playStatic();

        bool havenFell = (c.havenId() >= 0 && c.loc(c.havenId()).state == INFECTED);
        if (animationsOn && (overruns > 0 || anyBroken || havenFell || newlyInfected >= 2)) {
            shakeTimer = 0.55f;
            shakeIntensity = (c.loc(c.havenId()).state == INFECTED || overruns > 0) ? 7.f : 4.f;
        }
    }

    void update(float dt, const Game* game, AudioEngine& audio) {
        if (nightTimer > 0.f) nightTimer = std::max(0.f, nightTimer - dt);
        if (shakeTimer > 0.f) shakeTimer = std::max(0.f, shakeTimer - dt);
        if (heartbeatCooldown > 0.f) heartbeatCooldown = std::max(0.f, heartbeatCooldown - dt);

        if (game && !game->isOver()) {
            const City& c = game->getCity();
            int h = c.havenId();
            if (h >= 0 && c.loc(h).state != INFECTED) {
                bool towerThreat = false;
                for (EdgeNode* e = c.roads(h); e != nullptr; e = e->next) {
                    if (!e->blocked && c.loc(e->to).state == INFECTED) { towerThreat = true; break; }
                }
                if (towerThreat && heartbeatCooldown <= 0.f) {
                    audio.playHeartbeat();
                    heartbeatCooldown = 3.2f;
                }
            }
        }
    }

    sf::Vector2f shakeOffset(float time) const {
        if (shakeTimer <= 0.f) return {0.f, 0.f};
        float k = (shakeTimer / 0.55f) * shakeIntensity;
        return {std::sin(time * 58.f) * k, std::cos(time * 47.f) * k * 0.75f};
    }

    float progress() const {
        return std::clamp(nightTimer / NIGHT_DURATION, 0.f, 1.f);
    }

    static void drawNightOverlay(Ui& ui, const Game& g, float progress, const std::string& label) {
        if (progress <= 0.f) return;
        int darkAlpha = static_cast<int>(135.f * progress);
        int redAlpha = static_cast<int>(38.f * progress);
        ui.rect(TacticalMapUI::MAP_X, TacticalMapUI::MAP_Y, TacticalMapUI::MAP_W, TacticalMapUI::MAP_H,
                col(8, 10, 18, darkAlpha));
        ui.rect(TacticalMapUI::MAP_X, TacticalMapUI::MAP_Y, TacticalMapUI::MAP_W, TacticalMapUI::MAP_H,
                col(170, 32, 38, redAlpha));

        // Subtle banner at top-center of map so waves below remain visible
        float bx = TacticalMapUI::MAP_X + TacticalMapUI::MAP_W * 0.5f - 140.f;
        float by = TacticalMapUI::MAP_Y + 42.f;
        ui.glassPanel(bx, by, 280.f, 44.f, Theme::BLOOD_RED, col(18, 12, 16, static_cast<int>(230 * progress)));
        ui.text(label, bx + 140.f, by + 6.f, 16, col(235, 85, 85, static_cast<int>(255 * progress)), true, 1);
        ui.text(g.stormWarning() ? "STORM SURGE ACTIVE" : "SIMULATING INFECTION SPREAD...",
                bx + 140.f, by + 25.f, 9, col(215, 167, 68, static_cast<int>(235 * progress)), true, 1);
    }
};

#endif
