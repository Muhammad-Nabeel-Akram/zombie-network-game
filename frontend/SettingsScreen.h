// ============================================================================
//  SettingsScreen.h - Functional Audio, Display, Animation & UI Scale settings
// ============================================================================
#ifndef SETTINGS_SCREEN_H
#define SETTINGS_SCREEN_H

#include "Backdrop.h"
#include "Draw.h"

struct SettingsResult {
    bool goBack = false;
    bool videoChanged = false;
    bool audioChanged = false;
    bool settingsSaved = false;
};

class SettingsScreenUI {
public:
    static Button musicMinus() { return makeButton(670.f, 162.f, 44.f, 36.f, "-"); }
    static Button musicPlus()  { return makeButton(930.f, 162.f, 44.f, 36.f, "+"); }
    static Button sfxMinus()   { return makeButton(670.f, 224.f, 44.f, 36.f, "-"); }
    static Button sfxPlus()    { return makeButton(930.f, 224.f, 44.f, 36.f, "+"); }

    static Button displayModeBtn() { return makeButton(670.f, 294.f, 304.f, 40.f, ""); }
    static Button resolutionBtn()  { return makeButton(670.f, 354.f, 304.f, 40.f, ""); }
    static Button animBtn()        { return makeButton(670.f, 414.f, 304.f, 40.f, ""); }
    static Button scaleBtn()       { return makeButton(670.f, 474.f, 304.f, 40.f, ""); }
    static Button unlockBtn()      { return makeButton(670.f, 534.f, 304.f, 40.f, ""); }

    static Button backBtn()        { return makeButton(306.f, 608.f, 280.f, 48.f, "RETURN TO MENU"); }
    static Button resetBtn()       { return makeButton(694.f, 608.f, 280.f, 48.f, "RESET DEFAULTS"); }

    void draw(Ui& ui, sf::Vector2f m, float time, const GameSettings& s) {
        Backdrop::drawRuinedCity(ui, time, s.animations, 0.94f);
        ui.glassPanel(266.f, 54.f, 748.f, 620.f, Theme::NEUTRAL_BLUE, col(18, 21, 29, 238));

        ui.text("SYSTEM CONFIGURATION", 306.f, 74.f, 11, Theme::NEUTRAL_BLUE, true);
        ui.text("SETTINGS", 306.f, 92.f, 28, Theme::LIGHT_GREY, true);
        ui.line({306.f, 134.f}, {974.f, 134.f}, 1.f, Theme::BORDER_SUBTLE);

        // Music Volume
        drawLabelRow(ui, 162.f, "AMBIENT MUSIC VOLUME", "Controls procedural soundtrack drone level");
        ui.tacticalButton(musicMinus(), musicMinus().rect.contains(m), Theme::NEUTRAL_BLUE, false, 16);
        ui.progressBar(726.f, 171.f, 192.f, 18.f, s.musicVolume / 100.f, Theme::SAFE_GREEN);
        ui.text(std::to_string(s.musicVolume) + "%", 822.f, 171.f, 12, Theme::LIGHT_GREY, true, 1);
        ui.tacticalButton(musicPlus(), musicPlus().rect.contains(m), Theme::NEUTRAL_BLUE, false, 16);

        // SFX Volume
        drawLabelRow(ui, 224.f, "TACTICAL SFX VOLUME", "Radio chirps, alarms, barricade hits & heartbeats");
        ui.tacticalButton(sfxMinus(), sfxMinus().rect.contains(m), Theme::NEUTRAL_BLUE, false, 16);
        ui.progressBar(726.f, 233.f, 192.f, 18.f, s.sfxVolume / 100.f, Theme::PROTECTED_CYAN);
        ui.text(std::to_string(s.sfxVolume) + "%", 822.f, 233.f, 12, Theme::LIGHT_GREY, true, 1);
        ui.tacticalButton(sfxPlus(), sfxPlus().rect.contains(m), Theme::NEUTRAL_BLUE, false, 16);

        // Display Mode
        drawLabelRow(ui, 294.f, "DISPLAY MODE", "Switch between Windowed and Fullscreen");
        Button dm = displayModeBtn();
        dm.label = s.fullscreen ? "FULLSCREEN" : "WINDOWED";
        ui.tacticalButton(dm, dm.rect.contains(m), s.fullscreen ? Theme::WARN_AMBER : Theme::MIL_GREEN, s.fullscreen, 13);

        // Resolution
        drawLabelRow(ui, 354.f, "RESOLUTION", "Supported tactical viewport dimensions");
        Button rb = resolutionBtn();
        rb.label = s.resolutionLabel();
        ui.tacticalButton(rb, rb.rect.contains(m), Theme::NEUTRAL_BLUE, false, 13);

        // Animations
        drawLabelRow(ui, 414.f, "ANIMATIONS & FX", "Particles, infection waves & night screen shake");
        Button ab = animBtn();
        ab.label = s.animations ? "ENABLED" : "REDUCED MOTION";
        ui.tacticalButton(ab, ab.rect.contains(m), s.animations ? Theme::SAFE_GREEN : Theme::MUTED_GREY, s.animations, 13);

        // UI Scaling
        drawLabelRow(ui, 474.f, "INTERFACE SCALE", "Adjust tactical panel zoom ratio");
        Button sb = scaleBtn();
        sb.label = (s.uiScaleIdx == 0) ? "COMPACT (96%)" : (s.uiScaleIdx == 2 ? "LARGE (104%)" : "STANDARD (100%)");
        ui.tacticalButton(sb, sb.rect.contains(m), Theme::NEUTRAL_BLUE, false, 13);

        // Mission unlock override
        drawLabelRow(ui, 534.f, "CAMPAIGN UNLOCK OVERRIDE", "Allow deploying to all 5 missions immediately");
        Button ub = unlockBtn();
        ub.label = s.unlockAllMissions ? "ALL MISSIONS UNLOCKED" : "PROGRESSION LOCKED";
        ui.tacticalButton(ub, ub.rect.contains(m), s.unlockAllMissions ? Theme::WARN_AMBER : Theme::MIL_GREEN, s.unlockAllMissions, 12);

        ui.line({306.f, 590.f}, {974.f, 590.f}, 1.f, Theme::BORDER_SUBTLE);
        ui.tacticalButton(backBtn(), backBtn().rect.contains(m), Theme::BLOOD_RED, false, 13);
        ui.tacticalButton(resetBtn(), resetBtn().rect.contains(m), Theme::MUTED_GREY, false, 13);
    }

    SettingsResult handleClick(sf::Vector2f m, GameSettings& s) {
        SettingsResult res;
        if (musicMinus().rect.contains(m)) {
            s.musicVolume = std::max(0, s.musicVolume - 10);
            res.audioChanged = true; res.settingsSaved = true;
        } else if (musicPlus().rect.contains(m)) {
            s.musicVolume = std::min(100, s.musicVolume + 10);
            res.audioChanged = true; res.settingsSaved = true;
        } else if (sfxMinus().rect.contains(m)) {
            s.sfxVolume = std::max(0, s.sfxVolume - 10);
            res.audioChanged = true; res.settingsSaved = true;
        } else if (sfxPlus().rect.contains(m)) {
            s.sfxVolume = std::min(100, s.sfxVolume + 10);
            res.audioChanged = true; res.settingsSaved = true;
        } else if (displayModeBtn().rect.contains(m)) {
            s.fullscreen = !s.fullscreen;
            res.videoChanged = true; res.settingsSaved = true;
        } else if (resolutionBtn().rect.contains(m)) {
            s.resolutionIdx = (s.resolutionIdx + 1) % 4;
            res.videoChanged = true; res.settingsSaved = true;
        } else if (animBtn().rect.contains(m)) {
            s.animations = !s.animations;
            res.settingsSaved = true;
        } else if (scaleBtn().rect.contains(m)) {
            s.uiScaleIdx = (s.uiScaleIdx + 1) % 3;
            res.videoChanged = true; res.settingsSaved = true;
        } else if (unlockBtn().rect.contains(m)) {
            s.unlockAllMissions = !s.unlockAllMissions;
            res.settingsSaved = true;
        } else if (resetBtn().rect.contains(m)) {
            s = GameSettings();
            res.audioChanged = true; res.videoChanged = true; res.settingsSaved = true;
        } else if (backBtn().rect.contains(m)) {
            res.goBack = true;
        }
        if (res.settingsSaved) s.save();
        return res;
    }

private:
    static void drawLabelRow(Ui& ui, float y, const std::string& title, const std::string& sub) {
        ui.text(title, 306.f, y + 2.f, 14, Theme::LIGHT_GREY, true);
        ui.text(sub, 306.f, y + 22.f, 11, Theme::MUTED_GREY);
    }
};

#endif
