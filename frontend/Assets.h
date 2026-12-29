// ============================================================================
//  Assets.h - Asset loader for fonts, menu backdrop & mission illustrations
//  Resolves paths cleanly whether launched from Visual Studio ($(ProjectDir))
//  or directly from x64/Debug or x64/Release, with graceful fallback.
// ============================================================================
#ifndef ASSETS_H
#define ASSETS_H

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include <vector>

class AssetManager {
public:
    sf::Font fontDisplay;   // Condensed bold military display (Agency / Bahnschrift)
    sf::Font fontHeading;   // Condensed tactical heading (Bahnschrift)
    sf::Font fontMedium;    // Navigation & UI medium (Segoe UI Semibold)
    sf::Font fontBody;      // Clean readable body (Segoe UI)
    sf::Font fontMono;      // Telemetry numbers & tags (Cascadia Mono)

    sf::Texture texMenuBg;
    bool hasMenuBg = false;

    sf::Texture texMapBg;
    bool hasMapBg = false;

    sf::Texture texMissions[5];
    bool hasMissionTex[5] = {false, false, false, false, false};

    static std::string resolvePath(const std::string& rel) {
        namespace fs = std::filesystem;
        const std::string prefixes[] = {
            "",
            "assets/",
            "../assets/",
            "../../assets/",
            "../../../assets/"
        };
        for (const auto& pre : prefixes) {
            std::string candidate = pre + rel;
            std::error_code ec;
            if (fs::exists(candidate, ec)) return candidate;
        }
        return rel;
    }

    static bool loadFontWithFallbacks(sf::Font& f, const std::vector<std::string>& relOrAbs) {
        for (const auto& p : relOrAbs) {
            std::string resolved = (p.find(':') != std::string::npos || p[0] == '/') ? p : resolvePath(p);
            if (f.openFromFile(resolved)) return true;
        }
        return false;
    }

    bool loadAll() {
        bool okBody = loadFontWithFallbacks(fontBody, {
            "fonts/segoeui.ttf", "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
        });
        if (!okBody) return false;

        if (!loadFontWithFallbacks(fontHeading, {
            "fonts/bahnschrift.ttf", "C:/Windows/Fonts/bahnschrift.ttf",
            "fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf"
        })) fontHeading = fontBody;

        if (!loadFontWithFallbacks(fontDisplay, {
            "fonts/AGENCYB.TTF", "C:/Windows/Fonts/AGENCYB.TTF",
            "fonts/bahnschrift.ttf", "C:/Windows/Fonts/bahnschrift.ttf"
        })) fontDisplay = fontHeading;

        if (!loadFontWithFallbacks(fontMedium, {
            "fonts/seguisb.ttf", "C:/Windows/Fonts/seguisb.ttf",
            "fonts/segoeui.ttf", "C:/Windows/Fonts/segoeui.ttf"
        })) fontMedium = fontBody;

        if (!loadFontWithFallbacks(fontMono, {
            "fonts/CascadiaMono.ttf", "C:/Windows/Fonts/CascadiaMono.ttf",
            "C:/Windows/Fonts/consola.ttf"
        })) fontMono = fontBody;

        loadTextures();
        return true;
    }

    void loadTextures() {
        std::string bgPath = resolvePath("bg_menu_ruined_city.png");
        if (texMenuBg.loadFromFile(bgPath)) {
            texMenuBg.setSmooth(true);
            hasMenuBg = true;
        }
        std::string mapBgPath = resolvePath("map_apocalyptic_terrain.png");
        if (texMapBg.loadFromFile(mapBgPath)) {
            texMapBg.setSmooth(true);
            hasMapBg = true;
        }
        const char* missionFiles[5] = {
            "mission_01_first_night.png",
            "mission_02_hospital_hill.png",
            "mission_03_the_bridge.png",
            "mission_04_rain_fog.png",
            "mission_05_last_stand.png"
        };
        for (int i = 0; i < 5; ++i) {
            std::string mp = resolvePath(missionFiles[i]);
            if (texMissions[i].loadFromFile(mp)) {
                texMissions[i].setSmooth(true);
                hasMissionTex[i] = true;
            }
        }
    }
};

#endif
