// ============================================================================
//  Draw.h - SFML 3 tactical UI rendering primitives, multi-font typography,
//  texture aspect-cover drawing, vector icons, panels & buttons
// ============================================================================
#ifndef DRAW_H
#define DRAW_H
#include <array>

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include "Assets.h"
#include "Theme.h"

const float PI_F = 3.14159265f;

inline sf::Color col(int r, int g, int b, int a = 255) {
    return Theme::col(r, g, b, a);
}

// Legacy theme aliases kept so phased migration compiles cleanly
const sf::Color C_BG     = Theme::BG_NEAR_BLACK;
const sf::Color C_PANEL  = Theme::PANEL_BG;
const sf::Color C_PANEL2 = Theme::PANEL_ELEVATED;
const sf::Color C_TEXT   = Theme::LIGHT_GREY;
const sf::Color C_DIM    = Theme::MUTED_GREY;
const sf::Color C_GOLD   = Theme::WARN_AMBER;
const sf::Color C_GREEN  = Theme::SAFE_GREEN;
const sf::Color C_RED    = Theme::BLOOD_RED;
const sf::Color C_CYAN   = Theme::PROTECTED_CYAN;
const sf::Color C_ORANGE = Theme::HIGH_ORANGE;

enum FontRole {
    FONT_BODY = 0,
    FONT_MEDIUM,
    FONT_HEADING,
    FONT_DISPLAY,
    FONT_MONO
};

enum IconKind {
    ICON_NONE = 0,
    ICON_CAMPAIGN,
    ICON_ENDLESS,
    ICON_DAILY,
    ICON_CUSTOM,
    ICON_EDITOR,
    ICON_TROPHY,
    ICON_LEADERBOARD,
    ICON_SETTINGS,
    ICON_EXIT,
    ICON_SHIELD,
    ICON_BARRICADE,
    ICON_SOLDIER,
    ICON_SKULL,
    ICON_BIOHAZARD,
    ICON_HOSPITAL,
    ICON_MARKET,
    ICON_TOWER,
    ICON_AIRPORT,
    ICON_POWER,
    ICON_HOUSING,
    ICON_PEOPLE,
    ICON_RADIO,
    ICON_ALERT,
    ICON_LOCK,
    ICON_SUN,
    ICON_MOON,
    ICON_PLAY,
    ICON_UNDO,
    ICON_HINT,
    ICON_CHOKES
};

struct Button {
    sf::FloatRect rect;
    std::string label;
    bool enabled = true;
};

inline Button makeButton(float x, float y, float w, float h, const std::string& label, bool enabled = true) {
    Button b;
    b.rect = sf::FloatRect({x, y}, {w, h});
    b.label = label;
    b.enabled = enabled;
    return b;
}

class Ui {
public:
    sf::RenderWindow& win;
    sf::RenderTarget* target;
    AssetManager assets;
    sf::Font& font; // alias to body font for legacy callers

    explicit Ui(sf::RenderWindow& w) : win(w), target(&w), font(assets.fontBody) {}

    void setTarget(sf::RenderTarget& t) { target = &t; }
    void resetTarget() { target = &win; }

    bool loadFont() {
        return assets.loadAll();
    }

    const sf::Font& getFont(FontRole role) const {
        switch (role) {
            case FONT_MEDIUM:  return assets.fontMedium;
            case FONT_HEADING: return assets.fontHeading;
            case FONT_DISPLAY: return assets.fontDisplay;
            case FONT_MONO:    return assets.fontMono;
            default:           return assets.fontBody;
        }
    }

    float textWidth(const std::string& s, unsigned size, bool bold = false,
                    FontRole role = FONT_BODY, float letterSpacing = 1.0f) const {
        sf::Text t(getFont(role), s, size);
        if (bold) t.setStyle(sf::Text::Bold);
        t.setLetterSpacing(letterSpacing);
        return t.getLocalBounds().size.x;
    }

    void textEx(const std::string& s, float x, float y, unsigned size, sf::Color c,
                FontRole role, bool bold = false, int align = 0,
                float letterSpacing = 1.0f, bool shadow = false) {
        if (s.empty()) return;
        const sf::Font& f = getFont(role);
        sf::Text t(f, s, size);
        if (bold) t.setStyle(sf::Text::Bold);
        t.setLetterSpacing(letterSpacing);
        sf::FloatRect b = t.getLocalBounds();
        float px = x;
        if (align == 1) px = x - b.size.x * 0.5f - b.position.x;
        else if (align == 2) px = x - b.size.x - b.position.x;

        if (shadow) {
            sf::Text sh = t;
            sh.setFillColor(col(4, 6, 10, static_cast<int>(c.a * 0.72f)));
            sh.setPosition({px + 1.5f, y + 2.f});
            target->draw(sh);
        }
        t.setFillColor(c);
        t.setPosition({px, y});
        target->draw(t);
    }

    // Standard text helper (backward compatible)
    void text(const std::string& s, float x, float y, unsigned size, sf::Color c,
              bool bold = false, int align = 0) {
        textEx(s, x, y, size, c, bold ? FONT_HEADING : FONT_BODY, bold, align, 1.0f, false);
    }

    void textCentered(const std::string& s, sf::FloatRect r, unsigned size, sf::Color c,
                      bool bold = false, FontRole role = FONT_HEADING, float letterSpacing = 1.0f) {
        if (s.empty()) return;
        sf::Text t(getFont(role), s, size);
        if (bold) t.setStyle(sf::Text::Bold);
        t.setLetterSpacing(letterSpacing);
        t.setFillColor(c);
        sf::FloatRect b = t.getLocalBounds();
        t.setPosition({
            r.position.x + (r.size.x - b.size.x) * 0.5f - b.position.x,
            r.position.y + (r.size.y - b.size.y) * 0.5f - b.position.y
        });
        target->draw(t);
    }

    std::vector<std::string> wrap(const std::string& s, unsigned size, float maxW,
                                  FontRole role = FONT_BODY, float letterSpacing = 1.0f) const {
        std::vector<std::string> lines;
        std::string para;
        for (size_t i = 0; i <= s.size(); i++) {
            if (i == s.size() || s[i] == '\n') {
                if (para.empty()) {
                    lines.push_back("");
                } else {
                    std::string cur, word;
                    for (size_t j = 0; j <= para.size(); j++) {
                        if (j == para.size() || para[j] == ' ') {
                            std::string test = cur.empty() ? word : cur + " " + word;
                            if (!cur.empty() && textWidth(test, size, false, role, letterSpacing) > maxW) {
                                lines.push_back(cur);
                                cur = word;
                            } else {
                                cur = test;
                            }
                            word.clear();
                        } else {
                            word += para[j];
                        }
                    }
                    if (!cur.empty()) lines.push_back(cur);
                }
                para.clear();
            } else {
                para += s[i];
            }
        }
        return lines;
    }

    // Aspect-fill texture renderer with optional slow pan/zoom offset
    void drawCoverTexture(const sf::Texture& tex, sf::FloatRect dest,
                          sf::Color tint = sf::Color::White, float zoom = 1.f, sf::Vector2f pan = {0.f, 0.f}) {
        auto ts = tex.getSize();
        if (ts.x == 0 || ts.y == 0) return;
        float tw = static_cast<float>(ts.x);
        float th = static_cast<float>(ts.y);
        float scale = std::max(dest.size.x / tw, dest.size.y / th) * zoom;

        float visW = dest.size.x / scale;
        float visH = dest.size.y / scale;
        float cx = tw * 0.5f + pan.x;
        float cy = th * 0.5f + pan.y;
        float rx = std::clamp(cx - visW * 0.5f, 0.f, std::max(0.f, tw - visW));
        float ry = std::clamp(cy - visH * 0.5f, 0.f, std::max(0.f, th - visH));

        sf::Sprite sp(tex);
        sp.setTextureRect(sf::IntRect({static_cast<int>(rx), static_cast<int>(ry)},
                                      {static_cast<int>(visW), static_cast<int>(visH)}));
        sp.setPosition(dest.position);
        sp.setScale({dest.size.x / visW, dest.size.y / visH});
        sp.setColor(tint);
        target->draw(sp);
    }

    void rect(float x, float y, float w, float h, sf::Color fill,
              sf::Color outline = sf::Color::Transparent, float th = 0.f) {
        sf::RectangleShape r({w, h});
        r.setPosition({x, y});
        r.setFillColor(fill);
        if (th > 0.f) {
            r.setOutlineColor(outline);
            r.setOutlineThickness(th);
        }
        target->draw(r);
    }

    void gradRectH(float x, float y, float w, float h, sf::Color left, sf::Color right) {
        sf::Vertex v[4] = {
            sf::Vertex{{x, y}, left},
            sf::Vertex{{x + w, y}, right},
            sf::Vertex{{x + w, y + h}, right},
            sf::Vertex{{x, y + h}, left}
        };
        sf::Vertex tris[6] = {v[0], v[1], v[2], v[0], v[2], v[3]};
        target->draw(tris, 6, sf::PrimitiveType::Triangles);
    }

    void gradRectV(float x, float y, float w, float h, sf::Color top, sf::Color bottom) {
        sf::Vertex v[4] = {
            sf::Vertex{{x, y}, top},
            sf::Vertex{{x + w, y}, top},
            sf::Vertex{{x + w, y + h}, bottom},
            sf::Vertex{{x, y + h}, bottom}
        };
        sf::Vertex tris[6] = {v[0], v[1], v[2], v[0], v[2], v[3]};
        target->draw(tris, 6, sf::PrimitiveType::Triangles);
    }

    void circle(sf::Vector2f c, float r, sf::Color fill,
                sf::Color outline = sf::Color::Transparent, float th = 0.f) {
        sf::CircleShape s(r);
        s.setOrigin({r, r});
        s.setPosition(c);
        s.setFillColor(fill);
        if (th > 0.f) {
            s.setOutlineColor(outline);
            s.setOutlineThickness(th);
        }
        target->draw(s);
    }

    void poly(const std::vector<sf::Vector2f>& pts, sf::Color fill,
              sf::Color outline = sf::Color::Transparent, float th = 0.f) {
        sf::ConvexShape s;
        s.setPointCount(pts.size());
        for (size_t i = 0; i < pts.size(); i++) s.setPoint(i, pts[i]);
        s.setFillColor(fill);
        if (th > 0.f) {
            s.setOutlineColor(outline);
            s.setOutlineThickness(th);
        }
        target->draw(s);
    }

    void chamferPanel(float x, float y, float w, float h, float cut,
                      sf::Color fill, sf::Color outline = Theme::BORDER_SUBTLE, float th = 1.f) {
        std::vector<sf::Vector2f> pts = {
            {x + cut, y},
            {x + w, y},
            {x + w, y + h - cut},
            {x + w - cut, y + h},
            {x, y + h},
            {x, y + cut}
        };
        poly(pts, fill, outline, th);
    }

    void glassPanel(float x, float y, float w, float h, sf::Color accent = Theme::BORDER_STRONG,
                    sf::Color fill = Theme::PANEL_GLASS) {
        // Subtle drop shadow
        rect(x + 4.f, y + 6.f, w, h, col(4, 5, 8, 95));
        rect(x, y, w, h, fill, Theme::BORDER_SUBTLE, 1.f);
        rect(x, y, w, 2.f, accent);
    }

    void ellipse(sf::Vector2f c, float rx, float ry, sf::Color fill,
                 sf::Color outline = sf::Color::Transparent, float th = 0.f) {
        static const auto unit = [] {
            std::array<sf::Vector2f, 32> points{};
            for (int i = 0; i < 32; ++i) {
                float a = i * 2.f * PI_F / 32.f;
                points[i] = {std::cos(a), std::sin(a)};
            }
            return points;
        }();
        sf::ConvexShape shape;
        shape.setPointCount(unit.size());
        for (size_t i = 0; i < unit.size(); ++i) {
            shape.setPoint(i, {c.x + rx * unit[i].x, c.y + ry * unit[i].y});
        }
        shape.setFillColor(fill);
        if (th > 0.f) {
            shape.setOutlineColor(outline);
            shape.setOutlineThickness(th);
        }
        target->draw(shape);
    }

    void line(sf::Vector2f a, sf::Vector2f b, float th, sf::Color c) {
        float dx = b.x - a.x, dy = b.y - a.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.01f) return;
        sf::RectangleShape r({len, th});
        r.setOrigin({0.f, th * 0.5f});
        r.setPosition(a);
        r.setRotation(sf::degrees(std::atan2(dy, dx) * 180.f / PI_F));
        r.setFillColor(c);
        target->draw(r);
    }

    void arrow(sf::Vector2f a, sf::Vector2f b, float th, sf::Color c, float headSize = 8.f) {
        line(a, b, th, c);
        float dx = b.x - a.x, dy = b.y - a.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1.f) return;
        float ux = dx / len, uy = dy / len;
        float px = -uy, py = ux;
        sf::Vector2f base = {b.x - ux * headSize, b.y - uy * headSize};
        poly({b, {base.x + px * headSize * 0.55f, base.y + py * headSize * 0.55f},
                 {base.x - px * headSize * 0.55f, base.y - py * headSize * 0.55f}}, c);
    }

    void dashedLine(sf::Vector2f a, sf::Vector2f b, float th, sf::Color c, float dash = 10.f, float gap = 7.f) {
        float dx = b.x - a.x, dy = b.y - a.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1.f) return;
        float ux = dx / len, uy = dy / len;
        for (float t = 0.f; t < len; t += dash + gap) {
            float e = std::min(t + dash, len);
            line({a.x + ux * t, a.y + uy * t}, {a.x + ux * e, a.y + uy * e}, th, c);
        }
    }

    void star(sf::Vector2f c, float r, sf::Color fill) {
        sf::ConvexShape s;
        s.setPointCount(10);
        for (int i = 0; i < 10; i++) {
            float ang = -PI_F / 2.f + i * PI_F / 5.f;
            float rad = (i % 2 == 0) ? r : r * 0.45f;
            s.setPoint(i, {c.x + std::cos(ang) * rad, c.y + std::sin(ang) * rad});
        }
        s.setFillColor(fill);
        target->draw(s);
    }

    void stars(sf::Vector2f c, int filled, float r) {
        for (int i = 0; i < 3; i++)
            star({c.x + (i - 1) * r * 2.4f, c.y}, r, i < filled ? Theme::WARN_AMBER : col(58, 63, 78));
    }

    void progressBar(float x, float y, float w, float h, float pct, sf::Color fill,
                     sf::Color bg = col(16, 18, 24, 210)) {
        pct = std::clamp(pct, 0.f, 1.f);
        rect(x, y, w, h, bg, Theme::BORDER_SUBTLE, 1.f);
        if (pct > 0.f) rect(x + 1.f, y + 1.f, std::max(0.f, (w - 2.f) * pct), h - 2.f, fill);
    }

    void icon(IconKind kind, sf::Vector2f c, float s, sf::Color color) {
        switch (kind) {
            case ICON_CAMPAIGN:
            case ICON_PLAY: {
                poly({{c.x - s * 0.35f, c.y - s * 0.5f},
                      {c.x + s * 0.55f, c.y},
                      {c.x - s * 0.35f, c.y + s * 0.5f}}, color);
                break;
            }
            case ICON_ENDLESS: {
                circle({c.x - s * 0.28f, c.y}, s * 0.30f, sf::Color::Transparent, color, 1.7f);
                circle({c.x + s * 0.28f, c.y}, s * 0.30f, sf::Color::Transparent, color, 1.7f);
                break;
            }
            case ICON_DAILY: {
                rect(c.x - s * 0.46f, c.y - s * 0.40f, s * 0.92f, s * 0.84f, sf::Color::Transparent, color, 1.5f);
                line({c.x - s * 0.46f, c.y - s * 0.14f}, {c.x + s * 0.46f, c.y - s * 0.14f}, 1.4f, color);
                circle({c.x, c.y + s * 0.16f}, s * 0.13f, color);
                break;
            }
            case ICON_CUSTOM:
            case ICON_TOWER:
            case ICON_RADIO: {
                line({c.x, c.y - s * 0.50f}, {c.x - s * 0.30f, c.y + s * 0.50f}, 1.7f, color);
                line({c.x, c.y - s * 0.50f}, {c.x + s * 0.30f, c.y + s * 0.50f}, 1.7f, color);
                line({c.x - s * 0.18f, c.y + s * 0.12f}, {c.x + s * 0.18f, c.y + s * 0.12f}, 1.4f, color);
                circle({c.x, c.y - s * 0.54f}, s * 0.13f, color);
                break;
            }
            case ICON_EDITOR: {
                rect(c.x - s * 0.44f, c.y - s * 0.44f, s * 0.88f, s * 0.88f, sf::Color::Transparent, color, 1.4f);
                circle({c.x - s * 0.18f, c.y - s * 0.14f}, s * 0.12f, color);
                circle({c.x + s * 0.20f, c.y + s * 0.18f}, s * 0.12f, color);
                line({c.x - s * 0.18f, c.y - s * 0.14f}, {c.x + s * 0.20f, c.y + s * 0.18f}, 1.4f, color);
                break;
            }
            case ICON_TROPHY: {
                poly({{c.x - s * 0.38f, c.y - s * 0.44f}, {c.x + s * 0.38f, c.y - s * 0.44f},
                      {c.x + s * 0.24f, c.y + s * 0.1f}, {c.x - s * 0.24f, c.y + s * 0.1f}}, color);
                line({c.x, c.y + s * 0.1f}, {c.x, c.y + s * 0.44f}, 1.8f, color);
                line({c.x - s * 0.28f, c.y + s * 0.44f}, {c.x + s * 0.28f, c.y + s * 0.44f}, 1.8f, color);
                break;
            }
            case ICON_LEADERBOARD: {
                rect(c.x - s * 0.44f, c.y + s * 0.05f, s * 0.22f, s * 0.38f, color);
                rect(c.x - s * 0.11f, c.y - s * 0.44f, s * 0.22f, s * 0.87f, color);
                rect(c.x + s * 0.22f, c.y - s * 0.15f, s * 0.22f, s * 0.58f, color);
                break;
            }
            case ICON_SETTINGS: {
                circle(c, s * 0.22f, sf::Color::Transparent, color, 1.8f);
                for (int i = 0; i < 6; ++i) {
                    float a = i * PI_F / 3.f;
                    line({c.x + std::cos(a) * s * 0.26f, c.y + std::sin(a) * s * 0.26f},
                         {c.x + std::cos(a) * s * 0.46f, c.y + std::sin(a) * s * 0.46f}, 1.8f, color);
                }
                break;
            }
            case ICON_EXIT: {
                line({c.x - s * 0.34f, c.y - s * 0.34f}, {c.x + s * 0.34f, c.y + s * 0.34f}, 2.f, color);
                line({c.x + s * 0.34f, c.y - s * 0.34f}, {c.x - s * 0.34f, c.y + s * 0.34f}, 2.f, color);
                break;
            }
            case ICON_SHIELD:
            case ICON_SOLDIER: {
                poly({{c.x, c.y - s * 0.52f}, {c.x + s * 0.42f, c.y - s * 0.3f},
                      {c.x + s * 0.32f, c.y + s * 0.22f}, {c.x, c.y + s * 0.52f},
                      {c.x - s * 0.32f, c.y + s * 0.22f}, {c.x - s * 0.42f, c.y - s * 0.3f}},
                     sf::Color::Transparent, color, 1.8f);
                break;
            }
            case ICON_BARRICADE: {
                rect(c.x - s * 0.46f, c.y - s * 0.22f, s * 0.92f, s * 0.44f, sf::Color::Transparent, color, 1.7f);
                line({c.x - s * 0.28f, c.y - s * 0.22f}, {c.x + s * 0.05f, c.y + s * 0.22f}, 1.8f, color);
                line({c.x + s * 0.05f, c.y - s * 0.22f}, {c.x + s * 0.35f, c.y + s * 0.22f}, 1.8f, color);
                break;
            }
            case ICON_HOSPITAL: {
                rect(c.x - s * 0.14f, c.y - s * 0.45f, s * 0.28f, s * 0.90f, color);
                rect(c.x - s * 0.45f, c.y - s * 0.14f, s * 0.90f, s * 0.28f, color);
                break;
            }
            case ICON_MARKET: {
                rect(c.x - s * 0.42f, c.y - s * 0.15f, s * 0.84f, s * 0.56f, sf::Color::Transparent, color, 1.6f);
                poly({{c.x - s * 0.5f, c.y - s * 0.15f}, {c.x - s * 0.35f, c.y - s * 0.48f},
                      {c.x + s * 0.35f, c.y - s * 0.48f}, {c.x + s * 0.5f, c.y - s * 0.15f}}, color);
                break;
            }
            case ICON_AIRPORT: {
                line({c.x, c.y - s * 0.5f}, {c.x, c.y + s * 0.5f}, 2.2f, color);
                line({c.x - s * 0.48f, c.y - s * 0.05f}, {c.x + s * 0.48f, c.y - s * 0.05f}, 2.4f, color);
                line({c.x - s * 0.22f, c.y + s * 0.36f}, {c.x + s * 0.22f, c.y + s * 0.36f}, 2.f, color);
                break;
            }
            case ICON_POWER: {
                poly({{c.x + s * 0.1f, c.y - s * 0.52f}, {c.x - s * 0.3f, c.y + s * 0.05f},
                      {c.x + s * 0.02f, c.y + s * 0.05f}, {c.x - s * 0.12f, c.y + s * 0.52f},
                      {c.x + s * 0.3f, c.y - s * 0.06f}, {c.x - s * 0.02f, c.y - s * 0.06f}}, color);
                break;
            }
            case ICON_HOUSING: {
                poly({{c.x, c.y - s * 0.48f}, {c.x + s * 0.48f, c.y - s * 0.05f},
                      {c.x - s * 0.48f, c.y - s * 0.05f}}, color);
                rect(c.x - s * 0.34f, c.y - s * 0.05f, s * 0.68f, s * 0.48f, color);
                break;
            }
            case ICON_PEOPLE: {
                circle({c.x - s * 0.16f, c.y - s * 0.22f}, s * 0.18f, color);
                circle({c.x + s * 0.20f, c.y - s * 0.16f}, s * 0.15f, color);
                rect(c.x - s * 0.36f, c.y + s * 0.04f, s * 0.40f, s * 0.36f, color);
                rect(c.x + s * 0.04f, c.y + s * 0.08f, s * 0.32f, s * 0.32f, color);
                break;
            }
            case ICON_BIOHAZARD:
            case ICON_SKULL: {
                circle(c, s * 0.22f, sf::Color::Transparent, color, 1.8f);
                for (int i = 0; i < 3; ++i) {
                    float a = -PI_F / 2.f + i * 2.f * PI_F / 3.f;
                    circle({c.x + std::cos(a) * s * 0.30f, c.y + std::sin(a) * s * 0.30f},
                           s * 0.20f, sf::Color::Transparent, color, 1.6f);
                }
                break;
            }
            case ICON_ALERT: {
                poly({{c.x, c.y - s * 0.48f}, {c.x + s * 0.46f, c.y + s * 0.42f},
                      {c.x - s * 0.46f, c.y + s * 0.42f}}, sf::Color::Transparent, color, 1.8f);
                line({c.x, c.y - s * 0.18f}, {c.x, c.y + s * 0.14f}, 2.f, color);
                circle({c.x, c.y + s * 0.28f}, s * 0.08f, color);
                break;
            }
            case ICON_LOCK: {
                rect(c.x - s * 0.34f, c.y - s * 0.08f, s * 0.68f, s * 0.52f, color);
                circle({c.x, c.y - s * 0.18f}, s * 0.24f, sf::Color::Transparent, color, 2.f);
                break;
            }
            case ICON_SUN: {
                circle(c, s * 0.24f, color);
                for (int i = 0; i < 8; ++i) {
                    float a = i * PI_F / 4.f;
                    line({c.x + std::cos(a) * s * 0.34f, c.y + std::sin(a) * s * 0.34f},
                         {c.x + std::cos(a) * s * 0.50f, c.y + std::sin(a) * s * 0.50f}, 1.6f, color);
                }
                break;
            }
            case ICON_MOON: {
                circle(c, s * 0.38f, color);
                circle({c.x + s * 0.16f, c.y - s * 0.10f}, s * 0.30f, Theme::BG_NEAR_BLACK);
                break;
            }
            case ICON_UNDO: {
                line({c.x + s * 0.35f, c.y + s * 0.2f}, {c.x - s * 0.25f, c.y - s * 0.15f}, 2.f, color);
                poly({{c.x - s * 0.42f, c.y - s * 0.2f}, {c.x - s * 0.08f, c.y - s * 0.36f},
                      {c.x - s * 0.14f, c.y + s * 0.02f}}, color);
                break;
            }
            case ICON_HINT: {
                circle({c.x, c.y - s * 0.12f}, s * 0.28f, sf::Color::Transparent, color, 1.8f);
                line({c.x - s * 0.14f, c.y + s * 0.24f}, {c.x + s * 0.14f, c.y + s * 0.24f}, 2.f, color);
                line({c.x - s * 0.10f, c.y + s * 0.38f}, {c.x + s * 0.10f, c.y + s * 0.38f}, 2.f, color);
                break;
            }
            case ICON_CHOKES: {
                circle({c.x - s * 0.34f, c.y}, s * 0.15f, color);
                circle({c.x + s * 0.34f, c.y}, s * 0.15f, color);
                line({c.x - s * 0.22f, c.y}, {c.x + s * 0.22f, c.y}, 2.f, color);
                line({c.x, c.y - s * 0.24f}, {c.x, c.y + s * 0.24f}, 2.f, Theme::BLOOD_RED);
                break;
            }
            default: break;
        }
    }

    void panel(float x, float y, float w, float h, sf::Color fill = Theme::PANEL_BG) {
        glassPanel(x, y, w, h, Theme::BORDER_STRONG, fill);
    }

    void tacticalButton(const Button& b, bool hover, sf::Color accent,
                        bool active = false, unsigned size = 14, IconKind ic = ICON_NONE) {
        sf::Color fill = !b.enabled
            ? col(20, 23, 30, 190)
            : active
                ? Theme::lerpColor(Theme::BG_CHARCOAL, accent, 0.34f)
                : (hover ? Theme::lerpColor(Theme::BG_CHARCOAL, accent, 0.22f) : col(23, 27, 34, 224));
        sf::Color border = !b.enabled
            ? col(46, 52, 64, 150)
            : (active ? accent : (hover ? Theme::lerpColor(accent, Theme::LIGHT_GREY, 0.30f) : Theme::BORDER_SUBTLE));

        chamferPanel(b.rect.position.x, b.rect.position.y, b.rect.size.x, b.rect.size.y,
                     5.f, fill, border, active ? 1.5f : 1.0f);

        if (b.enabled && (active || hover)) {
            rect(b.rect.position.x, b.rect.position.y + 5.f, 3.f, b.rect.size.y - 10.f, accent);
        }

        sf::Color fg = b.enabled ? Theme::LIGHT_GREY : col(96, 102, 114);
        if (ic != ICON_NONE) {
            float ix = b.rect.position.x + 18.f;
            float iy = b.rect.position.y + b.rect.size.y * 0.5f;
            icon(ic, {ix, iy}, 12.f, b.enabled ? (active || hover ? Theme::LIGHT_GREY : accent) : fg);
            sf::FloatRect tr({b.rect.position.x + 30.f, b.rect.position.y},
                             {b.rect.size.x - 36.f, b.rect.size.y});
            textCentered(b.label, tr, size, fg, false, FONT_MEDIUM, 1.08f);
        } else {
            textCentered(b.label, b.rect, size, fg, false, FONT_MEDIUM, 1.08f);
        }
    }

    void button(const Button& b, bool hover, sf::Color accent, bool active = false, unsigned size = 14) {
        tacticalButton(b, hover, accent, active, size, ICON_NONE);
    }
};

inline float distToSegment(sf::Vector2f p, sf::Vector2f a, sf::Vector2f b) {
    float dx = b.x - a.x, dy = b.y - a.y;
    float len2 = dx * dx + dy * dy;
    float t = len2 == 0.f ? 0.f : ((p.x - a.x) * dx + (p.y - a.y) * dy) / len2;
    t = std::max(0.f, std::min(1.f, t));
    float cx = a.x + t * dx, cy = a.y + t * dy;
    return std::sqrt((p.x - cx) * (p.x - cx) + (p.y - cy) * (p.y - cy));
}

#endif
