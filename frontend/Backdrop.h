// ============================================================================
//  Backdrop.h - AAA Cinematic Ruined City Backdrop & Atmospheric FX
//  Uses assets/bg_menu_ruined_city.png with gentle camera drift,
//  moving fog/smoke layers, drifting dust/ember particles & readability scrims.
// ============================================================================
#ifndef BACKDROP_H
#define BACKDROP_H

#include "Draw.h"
#include <cmath>

class Backdrop {
public:
    static void drawRuinedCity(Ui& ui, float time, bool animate,
                               float leftScrim = 0.88f, sf::Color moodTint = Theme::BLOOD_RED) {
        if (ui.assets.hasMenuBg) {
            // Subtle slow breathing zoom & horizontal drift
            float zoom = animate ? (1.03f + 0.015f * std::sin(time * 0.18f)) : 1.02f;
            sf::Vector2f pan = animate
                ? sf::Vector2f(std::sin(time * 0.12f) * 14.f, std::cos(time * 0.09f) * 6.f)
                : sf::Vector2f(0.f, 0.f);
            ui.drawCoverTexture(ui.assets.texMenuBg, sf::FloatRect({0.f, 0.f}, {Theme::DESIGN_W, Theme::DESIGN_H}),
                                col(228, 230, 234), zoom, pan);

            // Subtle atmospheric lighting pulse over distant city glow
            float lightPulse = animate ? (0.85f + 0.15f * std::sin(time * 1.4f)) : 0.9f;
            ui.ellipse({760.f, 470.f}, 360.f, 120.f,
                       col(moodTint.r, moodTint.g, moodTint.b, static_cast<int>(18 * lightPulse)));
        } else {
            // Graceful fallback if image asset is missing
            ui.gradRectV(0.f, 0.f, Theme::DESIGN_W, 470.f, col(12, 16, 24), col(26, 34, 42));
            ui.gradRectV(0.f, 470.f, Theme::DESIGN_W, 250.f, col(22, 27, 34), Theme::BG_NEAR_BLACK);
        }

        // Slow drifting smoke & fog wisps across the skyline
        if (animate) {
            for (int i = 0; i < 5; ++i) {
                float drift = std::fmod(time * (7.5f + i * 1.8f) + i * 260.f, 1520.f) - 180.f;
                float fy = 330.f + (i % 3) * 64.f;
                ui.ellipse({drift, fy}, 240.f + (i % 2) * 70.f, 42.f, col(28, 34, 44, 24));
            }
            // Floating dust & distant ember particles
            for (int i = 0; i < 32; ++i) {
                float phase = std::fmod(time * (0.09f + (i % 5) * 0.025f) + i * 0.17f, 1.f);
                float px = 220.f + ((i * 89) % 980) + std::sin(time * 0.9f + i) * 20.f;
                float py = 690.f - phase * 520.f;
                int alpha = static_cast<int>(135.f * (1.f - phase) * std::sin(phase * PI_F));
                sf::Color pc = (i % 4 == 0)
                    ? col(220, 128, 60, alpha)
                    : ((i % 7 == 0) ? col(184, 60, 66, alpha) : col(210, 214, 220, alpha / 2));
                ui.circle({px, py}, (i % 5 == 0) ? 2.0f : 1.3f, pc);
            }
        }

        // Restrained directional dark vignettes so text sits directly over background cleanly
        ui.gradRectH(0.f, 0.f, 380.f, Theme::DESIGN_H,
                     col(10, 11, 16, static_cast<int>(242 * leftScrim)),
                     col(16, 17, 22, 18));
        ui.gradRectH(900.f, 0.f, 380.f, Theme::DESIGN_H,
                     col(16, 17, 22, 12),
                     col(10, 11, 16, 215));
        ui.gradRectV(0.f, 0.f, Theme::DESIGN_W, 130.f,
                     col(10, 11, 16, 155), col(16, 17, 22, 0));
        ui.gradRectV(0.f, 590.f, Theme::DESIGN_W, 130.f,
                     col(16, 17, 22, 0), col(10, 11, 16, 195));
    }
};

#endif
