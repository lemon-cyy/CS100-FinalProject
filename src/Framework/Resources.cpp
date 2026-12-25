#include "Framework/Resources.hpp"
#include "Framework/Json.hpp"

#include <filesystem>

Resources &Resources::Instance() {
    static Resources resources;
    return resources;
}

void Resources::Load(const std::string &root, bool audio) {
    m_root = root;
    const auto atlas = Json::Load(root + "sprites/atlas.json");
    for (const auto &[name, item] : atlas.AsObject()) {
        m_pivots.emplace(name, Vector2{static_cast<float>(item.At("pivotX").AsNumber()),
                                       static_cast<float>(item.At("pivotY").AsNumber())});
    }
    if (audio) {
        InitAudioDevice();
        m_audio = IsAudioDeviceReady();
        if (m_audio) {
            const auto aliases = Json::Load(root + "audio/aliases.json");
            for (const auto &[event, variants] : aliases.AsObject()) {
                auto &names = m_audioEvents[event];
                for (const auto &variant : variants.AsArray()) names.push_back(variant.AsString());
            }
        }
    }
}

void Resources::Unload() {
    for (auto &[name, texture] : m_textures)
        if (IsTextureValid(texture)) UnloadTexture(texture);
    m_textures.clear();
    m_pivots.clear();
    m_audioEvents.clear();
    if (m_audio) {
        MusicTrack({});
        for (auto &[name, sound] : m_sounds)
            if (IsSoundValid(sound)) UnloadSound(sound);
        m_sounds.clear();
        CloseAudioDevice();
        m_audio = false;
    }
    m_root.clear();
}

const Texture2D &Resources::Texture(std::string_view name) {
    if (const auto it = m_textures.find(name); it != m_textures.end()) return it->second;
    const std::string path = m_root + "sprites/" + std::string(name) + ".png";
    Texture2D texture{};
    if (std::filesystem::is_regular_file(path)) {
        texture = LoadTexture(path.c_str());
        if (IsTextureValid(texture)) {
            SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
            SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
        }
    }
    return m_textures.emplace(name, texture).first->second;
}

bool Resources::Draw(std::string_view name, Vector2 center, Vector2 size, float angle, Color tint, bool flip) {
    if (name.empty() || m_root.empty()) return false;
    const auto &texture = Texture(name);
    if (!IsTextureValid(texture)) return false;
    const auto w = static_cast<float>(texture.width), h = static_cast<float>(texture.height);
    DrawTexturePro(texture, {0, 0, flip ? -w : w, h}, {center.x, center.y, size.x, size.y},
                   {size.x / 2, size.y / 2}, angle, tint);
    return true;
}

bool Resources::DrawAnchored(std::string_view name, Vector2 anchor, float angle, Color tint) {
    if (name.empty() || m_root.empty()) return false;
    const auto &texture = Texture(name);
    if (!IsTextureValid(texture)) return false;
    const float w = static_cast<float>(texture.width), h = static_cast<float>(texture.height);
    const auto it = m_pivots.find(name);
    const Vector2 origin = it == m_pivots.end() ? Vector2{w / 2, h / 2} : it->second;
    DrawTexturePro(texture, {0, 0, w, h}, {anchor.x, anchor.y, w, h}, origin, angle, tint);
    return true;
}

Vector2 Resources::Size(std::string_view name) {
    if (name.empty() || m_root.empty()) return {};
    const auto &texture = Texture(name);
    return {static_cast<float>(texture.width), static_cast<float>(texture.height)};
}

void Resources::SoundEffect(std::string_view file, float volume) {
    if (!m_audio || file.empty()) return;
    if (const auto it = m_audioEvents.find(file); it != m_audioEvents.end() && !it->second.empty())
        file = it->second[m_soundVariant++ % it->second.size()];
    auto it = m_sounds.find(file);
    if (it == m_sounds.end()) {
        const std::string path = m_root + "audio/" + std::string(file);
        Sound sound{};
        if (std::filesystem::is_regular_file(path)) sound = LoadSound(path.c_str());
        it = m_sounds.emplace(file, sound).first;
    }
    if (!IsSoundValid(it->second)) return;
    SetSoundVolume(it->second, volume);
    PlaySound(it->second);
}

void Resources::MusicTrack(std::string_view file) {
    if (!m_audio || file == m_musicFile) return;
    if (IsMusicValid(m_music)) UnloadMusicStream(m_music);
    m_music = {};
    m_musicFile = file;
    if (file.empty()) return;
    const auto path = m_root + "audio/" + m_musicFile;
    if (!std::filesystem::is_regular_file(path)) return;
    m_music = LoadMusicStream(path.c_str());
    if (IsMusicValid(m_music)) {
        m_music.looping = true;
        SetMusicVolume(m_music, 0.55f);
        PlayMusicStream(m_music);
    }
}

void Resources::PauseMusic(bool paused) {
    if (!IsMusicValid(m_music)) return;
    if (paused) PauseMusicStream(m_music);
    else ResumeMusicStream(m_music);
}

void Resources::Update() {
    if (IsMusicValid(m_music)) UpdateMusicStream(m_music);
}
