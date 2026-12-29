// ============================================================================
//  AudioEngine.h - Procedural SFML 3 sound & ambient music synthesizer
//  Generates atmospheric post-apocalyptic drone, radio static, alarms,
//  clicks, barricade hits, zombie groans, and heartbeat cues without external assets.
// ============================================================================
#ifndef AUDIO_ENGINE_H
#define AUDIO_ENGINE_H

#include <SFML/Audio.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

class AudioEngine {
private:
    sf::SoundBuffer bufClick;
    sf::SoundBuffer bufConfirm;
    sf::SoundBuffer bufAlarm;
    sf::SoundBuffer bufStatic;
    sf::SoundBuffer bufBreak;
    sf::SoundBuffer bufGroan;
    sf::SoundBuffer bufHeartbeat;
    sf::SoundBuffer bufMusic;

    std::vector<sf::Sound> pool;
    sf::Sound* musicSound = nullptr;
    bool ready = false;
    int sfxVol = 70;
    int musVol = 45;

    static std::vector<std::int16_t> makeSamples(float seconds, unsigned sampleRate = 22050) {
        return std::vector<std::int16_t>(static_cast<size_t>(seconds * sampleRate), 0);
    }

    static std::int16_t clamp16(float v) {
        v = std::clamp(v, -1.f, 1.f);
        return static_cast<std::int16_t>(v * 30000.f);
    }

public:
    ~AudioEngine() {
        if (musicSound) {
            musicSound->stop();
            delete musicSound;
        }
        pool.clear();
    }

    void init() {
        if (ready) return;
        const unsigned sr = 22050;

        // 1. Tactical UI click
        {
            auto s = makeSamples(0.055f, sr);
            for (size_t i = 0; i < s.size(); ++i) {
                float t = static_cast<float>(i) / sr;
                float env = std::exp(-t * 85.f);
                s[i] = clamp16(0.35f * env * std::sin(2.f * 3.14159f * 920.f * t));
            }
            (void)bufClick.loadFromSamples(s.data(), s.size(), 1, sr, {sf::SoundChannel::Mono});
        }

        // 2. Order confirmed radio chirp
        {
            auto s = makeSamples(0.14f, sr);
            for (size_t i = 0; i < s.size(); ++i) {
                float t = static_cast<float>(i) / sr;
                float f = (t < 0.06f) ? 620.f : 880.f;
                float env = std::exp(-t * 18.f);
                s[i] = clamp16(0.32f * env * std::sin(2.f * 3.14159f * f * t));
            }
            (void)bufConfirm.loadFromSamples(s.data(), s.size(), 1, sr, {sf::SoundChannel::Mono});
        }

        // 3. Warning alarm pulse
        {
            auto s = makeSamples(0.45f, sr);
            for (size_t i = 0; i < s.size(); ++i) {
                float t = static_cast<float>(i) / sr;
                float mod = 540.f + 180.f * std::sin(2.f * 3.14159f * 5.f * t);
                float env = std::sin(3.14159f * (t / 0.45f));
                s[i] = clamp16(0.35f * env * std::sin(2.f * 3.14159f * mod * t));
            }
            (void)bufAlarm.loadFromSamples(s.data(), s.size(), 1, sr, {sf::SoundChannel::Mono});
        }

        // 4. Radio static burst
        {
            auto s = makeSamples(0.18f, sr);
            unsigned rng = 1337u;
            for (size_t i = 0; i < s.size(); ++i) {
                rng = rng * 1664525u + 1013904223u;
                float noise = (static_cast<float>(rng & 0xFFFF) / 32768.f) - 1.f;
                float t = static_cast<float>(i) / sr;
                float env = std::sin(3.14159f * (t / 0.18f));
                s[i] = clamp16(0.22f * env * noise);
            }
            (void)bufStatic.loadFromSamples(s.data(), s.size(), 1, sr, {sf::SoundChannel::Mono});
        }

        // 5. Barricade crack / destruction
        {
            auto s = makeSamples(0.32f, sr);
            unsigned rng = 98765u;
            for (size_t i = 0; i < s.size(); ++i) {
                rng = rng * 1664525u + 1013904223u;
                float noise = (static_cast<float>(rng & 0xFFFF) / 32768.f) - 1.f;
                float t = static_cast<float>(i) / sr;
                float env = std::exp(-t * 11.f);
                float thud = std::sin(2.f * 3.14159f * (120.f - 70.f * t) * t);
                s[i] = clamp16(0.45f * env * (0.6f * thud + 0.5f * noise));
            }
            (void)bufBreak.loadFromSamples(s.data(), s.size(), 1, sr, {sf::SoundChannel::Mono});
        }

        // 6. Distant zombie groan
        {
            auto s = makeSamples(0.65f, sr);
            for (size_t i = 0; i < s.size(); ++i) {
                float t = static_cast<float>(i) / sr;
                float env = std::sin(3.14159f * (t / 0.65f));
                float f = 98.f - 22.f * t + 6.f * std::sin(2.f * 3.14159f * 6.f * t);
                float wave = 0.6f * std::sin(2.f * 3.14159f * f * t) + 0.35f * std::sin(2.f * 3.14159f * f * 1.49f * t);
                s[i] = clamp16(0.32f * env * wave);
            }
            (void)bufGroan.loadFromSamples(s.data(), s.size(), 1, sr, {sf::SoundChannel::Mono});
        }

        // 7. Heartbeat double-thump
        {
            auto s = makeSamples(0.55f, sr);
            for (size_t i = 0; i < s.size(); ++i) {
                float t = static_cast<float>(i) / sr;
                float b1 = std::exp(-std::pow((t - 0.08f) * 26.f, 2.f));
                float b2 = 0.8f * std::exp(-std::pow((t - 0.25f) * 24.f, 2.f));
                float low = std::sin(2.f * 3.14159f * 58.f * t);
                s[i] = clamp16(0.55f * (b1 + b2) * low);
            }
            (void)bufHeartbeat.loadFromSamples(s.data(), s.size(), 1, sr, {sf::SoundChannel::Mono});
        }

        // 8. Dark ambient drone loop (4 seconds seamless)
        {
            const float dur = 4.0f;
            auto s = makeSamples(dur, sr);
            for (size_t i = 0; i < s.size(); ++i) {
                float t = static_cast<float>(i) / sr;
                float lfo = 0.55f + 0.45f * std::sin(2.f * 3.14159f * (t / dur));
                float w1 = std::sin(2.f * 3.14159f * 55.f * t);
                float w2 = std::sin(2.f * 3.14159f * 82.5f * t);
                float w3 = std::sin(2.f * 3.14159f * 110.f * t);
                s[i] = clamp16(0.18f * (0.55f * w1 + 0.25f * w2 + 0.20f * lfo * w3));
            }
            if (bufMusic.loadFromSamples(s.data(), s.size(), 1, sr, {sf::SoundChannel::Mono})) {
                musicSound = new sf::Sound(bufMusic);
                musicSound->setLooping(true);
                musicSound->setVolume(static_cast<float>(musVol) * 0.45f);
                if (musVol > 0) musicSound->play();
            }
        }
        ready = true;
    }

    void applyVolumes(int music, int sfx) {
        musVol = std::clamp(music, 0, 100);
        sfxVol = std::clamp(sfx, 0, 100);
        if (musicSound) {
            musicSound->setVolume(static_cast<float>(musVol) * 0.45f);
            if (musVol == 0 && musicSound->getStatus() == sf::SoundSource::Status::Playing)
                musicSound->pause();
            else if (musVol > 0 && musicSound->getStatus() != sf::SoundSource::Status::Playing)
                musicSound->play();
        }
    }

    void playBuffer(const sf::SoundBuffer& buf, float gain = 1.f) {
        if (!ready || sfxVol <= 0) return;
        pool.erase(std::remove_if(pool.begin(), pool.end(), [](const sf::Sound& s) {
            return s.getStatus() == sf::SoundSource::Status::Stopped;
        }), pool.end());
        if (pool.size() >= 12) return;
        pool.emplace_back(buf);
        pool.back().setVolume(std::clamp(static_cast<float>(sfxVol) * gain, 0.f, 100.f));
        pool.back().play();
    }

    void playClick()     { playBuffer(bufClick, 0.65f); }
    void playConfirm()   { playBuffer(bufConfirm, 0.85f); }
    void playAlarm()     { playBuffer(bufAlarm, 0.85f); }
    void playStatic()    { playBuffer(bufStatic, 0.60f); }
    void playBreak()     { playBuffer(bufBreak, 0.95f); }
    void playGroan()     { playBuffer(bufGroan, 0.75f); }
    void playHeartbeat() { playBuffer(bufHeartbeat, 0.90f); }
};

#endif
