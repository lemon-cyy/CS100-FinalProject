#pragma once

#include "utils.hpp"

#include <map>
#include <string>
#include <string_view>
#include <vector>

class Resources {
public:
    static Resources &Instance();
    void Load(const std::string &root, bool audio);
    void Unload();
    bool Draw(std::string_view name, Vector2 center, Vector2 size, float angle = 0, Color tint = WHITE,
              bool flip = false);
    bool DrawAnchored(std::string_view name, Vector2 anchor, float angle = 0, Color tint = WHITE);
    Vector2 Size(std::string_view name);
    void SoundEffect(std::string_view event, float volume = 1);
    void MusicTrack(std::string_view file);
    void PauseMusic(bool paused);
    void Update();

private:
    Resources() = default;
    const Texture2D &Texture(std::string_view name);
    std::map<std::string, Texture2D, std::less<>> m_textures;
    std::map<std::string, Vector2, std::less<>> m_pivots;
    std::map<std::string, std::vector<std::string>, std::less<>> m_audioEvents;
    std::map<std::string, Sound, std::less<>> m_sounds;
    std::string m_root, m_musicFile;
    Music m_music{};
    std::size_t m_soundVariant = 0;
    bool m_audio = false;
};
