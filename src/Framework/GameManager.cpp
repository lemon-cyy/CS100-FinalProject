#include "Framework/GameManager.hpp"
#include "Framework/ObjectBase.hpp"
#include "Framework/Resources.hpp"
#include "Framework/WorldBase.hpp"

#include <algorithm>
#include <charconv>
#include <climits>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>

#include "Framework/LinuxGpu.hpp"

namespace {
struct Binding { int primary, secondary; };
constexpr std::array<Binding, static_cast<std::size_t>(KeyCode::COUNT)> BINDINGS{{
    {MOUSE_BUTTON_LEFT, -1}, {MOUSE_BUTTON_RIGHT, -1}, {MOUSE_BUTTON_MIDDLE, -1},
    {KEY_LEFT, KEY_A}, {KEY_RIGHT, KEY_D}, {KEY_UP, KEY_W}, {KEY_DOWN, KEY_S},
    {KEY_ENTER, -1}, {KEY_SPACE, -1}, {KEY_ESCAPE, -1}, {KEY_P, -1}, {KEY_R, -1},
    {KEY_EQUAL, KEY_KP_ADD}, {KEY_MINUS, KEY_KP_SUBTRACT}, {KEY_F1, -1}, {KEY_F2, -1},
    {KEY_F3, -1}, {KEY_F4, -1}
}};

struct Options {
    std::string level, screenshot, plan;
    int frames = 0;
    std::uint32_t seed = DEFAULT_SEED;
    bool headless = false, mute = false, demo = false, replay = false, stateHash = false, help = false;
};

template<class T>
T Number(std::string_view text, std::string_view option) {
    T number{};
    const auto result = std::from_chars(text.data(), text.data() + text.size(), number);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size())
        throw std::runtime_error("invalid value for " + std::string(option));
    return number;
}

Options Parse(int argc, char **argv) {
    Options result;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        const auto value = [&]() -> std::string_view {
            if (++i == argc)
                throw std::runtime_error("missing value for " + std::string(arg));
            return argv[i];
        };
        if (arg == "--level") result.level = value();
        else if (arg == "--screenshot") result.screenshot = value();
        else if (arg == "--plan") result.plan = value();
        else if (arg == "--frames") {
            result.frames = Number<int>(value(), arg);
            if (result.frames <= 0) throw std::runtime_error("--frames must be positive");
        } else if (arg == "--seed") result.seed = Number<std::uint32_t>(value(), arg);
        else if (arg == "--headless") result.headless = true;
        else if (arg == "--mute") result.mute = true;
        else if (arg == "--demo") result.demo = true;
        else if (arg == "--replay") result.replay = true;
        else if (arg == "--state-hash") result.stateHash = true;
        else if (arg == "--help" || arg == "-h") result.help = true;
        else throw std::runtime_error("unknown option: " + std::string(arg));
    }
    if (result.headless && !result.frames && !result.demo && !result.replay && result.plan.empty())
        throw std::runtime_error("--headless requires --frames, --demo, --replay, or --plan");
    if (static_cast<int>(result.demo) + static_cast<int>(result.replay) + !result.plan.empty() > 1)
        throw std::runtime_error("choose at most one of --demo, --replay, and --plan");
    return result;
}

std::string FindAssets(const char *argv0) {
    namespace fs = std::filesystem;
    const auto executable = fs::weakly_canonical(fs::absolute(argv0)).parent_path();
    for (const auto &base : {fs::current_path(), executable, executable.parent_path()}) {
        const auto candidate = base / "assets";
        if (fs::is_directory(candidate / "levels")) return candidate.string() + '/';
    }
    throw std::runtime_error("assets/levels not found; keep assets beside or above build/");
}

Rectangle Viewport() {
    const auto w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const float scale = std::min(w / SCREEN_WIDTH, h / SCREEN_HEIGHT);
    const float width = SCREEN_WIDTH * scale, height = SCREEN_HEIGHT * scale;
    return {(w - width) / 2, (h - height) / 2, width, height};
}

void SaveScreenshot(RenderTexture2D target, const std::string &path) {
    auto image = LoadImageFromTexture(target.texture);
    if (!IsImageValid(image)) throw std::runtime_error("cannot read screenshot pixels");
    ImageFlipVertical(&image);
    const bool saved = ExportImage(image, path.c_str());
    UnloadImage(image);
    if (!saved) throw std::runtime_error("cannot save screenshot: " + path);
}
}

GameManager &GameManager::Instance() {
    static GameManager manager;
    return manager;
}

void GameManager::Register(const ObjectBase *object) {
    m_objects.push_back(object);
}

void GameManager::Unregister(const ObjectBase *object) {
    const auto it = std::find(m_objects.begin(), m_objects.end(), object);
    if (it != m_objects.end()) m_objects.erase(it);
}

bool GameManager::GetKey(KeyCode key) const { return m_held[static_cast<std::size_t>(key)]; }
bool GameManager::GetKeyDown(KeyCode key) const { return m_pressed[static_cast<std::size_t>(key)]; }
bool GameManager::GetKeyUp(KeyCode key) const { return m_released[static_cast<std::size_t>(key)]; }
Vector2 GameManager::GetMousePosition() const { return m_mouse; }
Vector2 GameManager::GetMouseDelta() const { return m_delta; }
float GameManager::GetMouseWheel() const { return m_wheel; }

void GameManager::PollInput(const Rectangle &viewport) {
    const auto previous = m_mouse;
    const auto mouse = ::GetMousePosition();
    const auto scale = SCREEN_WIDTH / viewport.width;
    m_mouse = {(mouse.x - viewport.x) * scale, (mouse.y - viewport.y) * scale};
    m_delta.x += m_mouse.x - previous.x;
    m_delta.y += m_mouse.y - previous.y;
    m_wheel += ::GetMouseWheelMove();
    for (std::size_t i = 0; i < KEY_COUNT; ++i) {
        const auto [primary, secondary] = BINDINGS[i];
        const bool mouseButton = i <= static_cast<std::size_t>(KeyCode::MOUSE_MIDDLE);
        const auto down = mouseButton ? IsMouseButtonDown : IsKeyDown;
        const auto pressed = mouseButton ? IsMouseButtonPressed : IsKeyPressed;
        const auto released = mouseButton ? IsMouseButtonReleased : IsKeyReleased;
        const bool wasDown = m_held[i];
        m_held[i] = down(primary) || (secondary >= 0 && down(secondary));
        m_pressed[i] |= !wasDown && (pressed(primary) || (secondary >= 0 && pressed(secondary)) || m_held[i]);
        m_released[i] |= !m_held[i] && (released(primary) || (secondary >= 0 && released(secondary)) || wasDown);
    }
}

void GameManager::ConsumeInput() {
    m_pressed.fill(false);
    m_released.fill(false);
    m_delta = {};
    m_wheel = 0;
}

void GameManager::Render(const WorldBase &world) const {
    ClearBackground(BLACK);
    BeginMode2D(world.Camera());
    world.DrawBackground();
    if (world.ShowObjects()) {
        for (const auto layer : {LayerID::STRUCTURE, LayerID::PIG, LayerID::BIRD}) {
            for (const auto *object : m_objects)
                if (object->Layer() == layer) object->Draw();
        }
    }
    EndMode2D();
    world.DrawForeground();
}

int GameManager::Play(int argc, char **argv, std::shared_ptr<WorldBase> world) {
    RenderTexture2D screen{};
    bool window = false;
    auto &resources = Resources::Instance();
    try {
        const auto options = Parse(argc, argv);
        if (options.help) {
            std::cout << "AngryBirds [--level ID] [--seed N] [--headless] [--mute] [--frames N]\n"
                         "           [--screenshot FILE.png] [--demo | --replay | --plan FILE] [--state-hash]\n";
            return 0;
        }
        m_assetRoot = FindAssets(argv[0]);
        m_level = options.level;
        m_seed = options.seed;
        m_demo = options.demo || options.replay;
        m_replay = options.replay;
        m_stateHash = options.stateHash;
        m_plan = options.plan;
        m_exit = false;
        m_exitCode = 0;
        window = !options.headless || !options.screenshot.empty();
        if (window) {
#ifdef __linux__
            // 仅在 WSLg 自动选卡，原生 Linux 保留默认渲染器。
            if (!LinuxGpu::PreferDiscreteGpu(false))
                throw std::runtime_error("无法创建 OpenGL 3.3 窗口；请检查显卡驱动和图形显示，"
                                         "无桌面时可用 xvfb-run。");
#endif
            SetTraceLogLevel(LOG_INFO);
            SetConfigFlags(FLAG_WINDOW_RESIZABLE | (options.headless ? FLAG_WINDOW_HIDDEN : 0));
            InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Angry Birds | CS100 HW7");
            SetTraceLogLevel(LOG_WARNING);
            if (!IsWindowReady()) throw std::runtime_error("cannot open graphics window");
            SetExitKey(KEY_NULL);
            SetWindowMinSize(384, 225);
            screen = LoadRenderTexture(SCREEN_WIDTH, SCREEN_HEIGHT);
            if (!IsRenderTextureValid(screen)) throw std::runtime_error("cannot create logical render target");
            SetTextureFilter(screen.texture, TEXTURE_FILTER_BILINEAR);
            resources.Load(m_assetRoot, !options.mute && !options.headless);
            if (!options.headless) SetTargetFPS(TICKS_PER_SECOND);
        }
        world->Init();
        int ticks = 0;
        double previous = window && !options.headless ? GetTime() : 0;
        double pending = FIXED_STEP;
        while (!m_exit && (!options.frames || ticks < options.frames) && (!window || !WindowShouldClose())) {
            const auto viewport = window ? Viewport() : Rectangle{};
            if (!options.headless) {
                PollInput(viewport);
                const double now = GetTime();
                pending += std::min(now - previous, 0.12);
                previous = now;
            } else {
                pending = FIXED_STEP;
            }
            while (pending >= FIXED_STEP && !m_exit && (!options.frames || ticks < options.frames)) {
                world->Update();
                ++ticks;
                pending -= FIXED_STEP;
                ConsumeInput();
            }
            if (window && !options.headless) {
                resources.Update();
                BeginTextureMode(screen);
                Render(*world);
                EndTextureMode();
                BeginDrawing();
                ClearBackground(BLACK);
                DrawTexturePro(screen.texture, {0, 0, SCREEN_WIDTH, -SCREEN_HEIGHT}, viewport, {}, 0, WHITE);
                EndDrawing();
            }
        }
        if (!options.screenshot.empty()) {
            BeginTextureMode(screen);
            Render(*world);
            EndTextureMode();
            SaveScreenshot(screen, options.screenshot);
        }
    } catch (const std::exception &error) {
        std::cerr << "AngryBirds: " << error.what() << '\n';
        m_exitCode = 1;
    }
    world->CleanUp();
    resources.Unload();
    if (IsRenderTextureValid(screen)) UnloadRenderTexture(screen);
    if (window && IsWindowReady()) CloseWindow();
    return m_exitCode;
}
