#pragma once

#ifdef __linux__

#include "raylib.h"
#define GLFW_INCLUDE_NONE
#include "external/glfw/include/GLFW/glfw3.h"
#ifndef GL_RENDERER
#include <GL/gl.h>
#endif

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <sys/wait.h>
#include <unistd.h>

namespace LinuxGpu {
namespace Detail {

// 在 raylib 初始化、图形或工作线程启动前调用。子进程隔离加载器缓存和驱动崩溃。
inline bool CanCreateGlContext(bool requireHardware) {
    const pid_t child = fork();
    if (child < 0)
        return false;
    if (child == 0) {
        if (glfwInit() != GLFW_TRUE)
            _exit(1);
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        GLFWwindow *probe = glfwCreateWindow(1, 1, "", nullptr, nullptr);
        if (!probe)
            _exit(1);
        glfwMakeContextCurrent(probe);
        bool usable = glfwGetCurrentContext() == probe;
        if (usable && requireHardware) {
            using GetString = const GLubyte *(*)(GLenum);
            const auto getString = reinterpret_cast<GetString>(glfwGetProcAddress("glGetString"));
            const auto *renderer =
                getString ? reinterpret_cast<const char *>(getString(GL_RENDERER)) : nullptr;
            usable = renderer && !std::strstr(renderer, "llvmpipe") &&
                     !std::strstr(renderer, "softpipe") &&
                     !std::strstr(renderer, "Software Rasterizer") &&
                     !std::strstr(renderer, "swrast") &&
                     !std::strstr(renderer, "Microsoft Basic Render Driver") &&
                     !std::strstr(renderer, "WARP");
        }
        // _exit 释放子进程的显示连接和探测资源，不调用从游戏进程继承的清理函数。
        _exit(usable ? 0 : 1);
    }
    int status = 0;
    pid_t result;
    do {
        result = waitpid(child, &status, 0);
    } while (result < 0 && errno == EINTR);
    return result == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

inline bool HasMultipleMesaGpus() {
    namespace fs = std::filesystem;
    std::error_code error;
    int count = 0;
    for (fs::directory_iterator node("/sys/class/drm", error), end; !error && node != end;
         node.increment(error)) {
        if (node->path().filename().native().compare(0, 7, "renderD") != 0)
            continue;
        std::error_code linkError;
        const auto driver = fs::read_symlink(node->path() / "device/driver", linkError);
        // NVIDIA 专有驱动使用单独的渲染卸载机制。
        if (!linkError && driver.filename() == "nvidia")
            continue;
        if (++count == 2)
            return true;
    }
    return false;
}

inline bool TryOffload(const char *key, const char *value, const char *extraKey = nullptr,
                       const char *extraValue = nullptr) {
    if (setenv(key, value, 0) != 0)
        return false;
    const bool extraSet = extraKey && setenv(extraKey, extraValue, 0) == 0;
    if ((!extraKey || extraSet) && CanCreateGlContext(true))
        return true;
    if (extraSet)
        unsetenv(extraKey);
    unsetenv(key);
    return false;
}

} // namespace Detail

inline bool PreferDiscreteGpu(bool tryNativeOffload = true) {
    using namespace Detail;
    // 优先尊重用户显式指定的驱动或显卡，包括软件渲染。
    if (std::getenv("DRI_PRIME") || std::getenv("MESA_D3D12_DEFAULT_ADAPTER_NAME") ||
        std::getenv("__NV_PRIME_RENDER_OFFLOAD") ||
        std::getenv("__NV_PRIME_RENDER_OFFLOAD_PROVIDER") ||
        std::getenv("__GLX_VENDOR_LIBRARY_NAME") || std::getenv("LIBGL_ALWAYS_SOFTWARE") ||
        std::getenv("MESA_LOADER_DRIVER_OVERRIDE") || std::getenv("GALLIUM_DRIVER"))
        return CanCreateGlContext(false);

    std::error_code error;
    if (std::filesystem::exists("/dev/dxg", error)) {
        // WSLg: Mesa 有时默认走 llvmpipe。仅选适配器不会启用 D3D12。
        // 每次失败都会撤回本次设置，最后仍可用系统默认驱动（包括软件渲染）。
        if (TryOffload("GALLIUM_DRIVER", "d3d12", "MESA_D3D12_DEFAULT_ADAPTER_NAME", "NVIDIA") ||
            TryOffload("GALLIUM_DRIVER", "d3d12"))
            return true;
        TraceLog(LOG_WARNING, "GPU: WSLg D3D12 不可用，改用系统默认渲染器");
    } else if (tryNativeOffload) {
        if (std::filesystem::exists("/proc/driver/nvidia/version", error)) {
            // GLFW 使用 X11 构建，原生 X11 和经 XWayland 的会话都走 GLX。
            if (TryOffload("__NV_PRIME_RENDER_OFFLOAD", "1", "__GLX_VENDOR_LIBRARY_NAME", "nvidia"))
                return true;
            TraceLog(LOG_WARNING, "GPU: 当前显示不支持 NVIDIA 渲染卸载，尝试其他可用显卡");
        }
        if (HasMultipleMesaGpus()) {
            if (TryOffload("DRI_PRIME", "1"))
                return true;
            TraceLog(LOG_WARNING, "GPU: Mesa PRIME 独显不可用，改用默认显卡");
        }
    }
    return CanCreateGlContext(false);
}

} // namespace LinuxGpu

#endif
