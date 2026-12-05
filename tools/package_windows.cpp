#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static std::string quote(const fs::path& p) {
    return "\"" + p.string() + "\"";
}

static bool run(const std::string& command) {
    std::cout << "[package] " << command << '\n';
#ifdef _WIN32
    std::string winCmd = "\"" + command + "\"";
    return std::system(winCmd.c_str()) == 0;
#else
    return std::system(command.c_str()) == 0;
#endif
}

static void copyRequiredFile(const fs::path& source, const fs::path& destination) {
    std::error_code ec;
    if (!fs::is_regular_file(source, ec)) throw std::runtime_error("required file missing: " + source.string());
    fs::create_directories(destination.parent_path(), ec);
    fs::copy_file(source, destination, fs::copy_options::overwrite_existing, ec);
    if (ec) throw std::runtime_error("copy failed: " + source.string() + ": " + ec.message());
    std::cout << "[copy] " << source << " -> " << destination << '\n';
}

static void copyFileIfPresent(const fs::path& source, const fs::path& destination) {
    std::error_code ec;
    if (!fs::is_regular_file(source, ec)) return;
    fs::create_directories(destination.parent_path(), ec);
    fs::copy_file(source, destination, fs::copy_options::overwrite_existing, ec);
    if (ec) throw std::runtime_error("copy failed: " + source.string() + ": " + ec.message());
    std::cout << "[copy] " << source << " -> " << destination << '\n';
}

static void copyTree(const fs::path& source, const fs::path& destination) {
    std::error_code ec;
    if (!fs::exists(source, ec)) return;
    fs::create_directories(destination, ec);
    for (const auto& entry : fs::recursive_directory_iterator(source)) {
        const auto relative = fs::relative(entry.path(), source, ec);
        if (ec) throw std::runtime_error("cannot inspect " + entry.path().string());
        const auto target = destination / relative;
        if (entry.is_directory()) fs::create_directories(target, ec);
        else if (entry.is_regular_file()) copyFileIfPresent(entry.path(), target);
    }
}

static fs::path envPath(const char* name) {
    if (const char* value = std::getenv(name); value && *value) return fs::path(value);
    return {};
}

int main(int argc, char** argv) {
    try {
        const fs::path sourceRoot = argc > 1 ? fs::absolute(argv[1]) : fs::current_path();
        const fs::path outputRoot = argc > 2 ? fs::absolute(argv[2]) : sourceRoot / "dist/windows";
        const fs::path buildRoot = sourceRoot / "build-windows";
        std::string cmake = "cmake";
        if (std::getenv("CMAKE")) {
            cmake = std::getenv("CMAKE");
        } else if (fs::exists("C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe")) {
            cmake = "\"C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe\"";
        }

        const std::string generator = std::getenv("MINGW_GENERATOR") ? std::getenv("MINGW_GENERATOR") : "MinGW Makefiles";
        const std::string cxx = std::getenv("CXX") ? std::getenv("CXX") : "x86_64-w64-mingw32-g++";
        const std::string cc = std::getenv("CC") ? std::getenv("CC") : "x86_64-w64-mingw32-gcc";

        fs::path curr = sourceRoot;
        while (!curr.empty()) {
            std::error_code ec;
            if (fs::exists(outputRoot, ec) && fs::equivalent(curr, outputRoot, ec)) {
                throw std::runtime_error("outputRoot cannot be the source directory or its ancestor.");
            }
            if (!fs::exists(outputRoot, ec) && curr.lexically_normal() == outputRoot.lexically_normal()) {
                throw std::runtime_error("outputRoot cannot be the source directory or its ancestor.");
            }
            if (curr == curr.parent_path()) break;
            curr = curr.parent_path();
        }
        fs::remove_all(outputRoot);
        fs::create_directories(outputRoot / "bin");
        fs::create_directories(outputRoot / "assets");
        fs::create_directories(outputRoot / "shaders");
        fs::create_directories(outputRoot / "plugins");

        bool hasCache = fs::exists(buildRoot / "CMakeCache.txt");
        if (!hasCache) {
            std::string configure = cmake + " -S " + quote(sourceRoot) + " -B " + quote(buildRoot);
            if (std::getenv("MINGW_GENERATOR")) {
                configure += " -G \"" + generator + "\" -DCMAKE_C_COMPILER=" + cc + " -DCMAKE_CXX_COMPILER=" + cxx;
            }
            configure += " -DCMAKE_BUILD_TYPE=Release -DENGINE_BUILD_SANDBOX=ON";
            if (!run(configure)) return 2;
        }
        if (!run(cmake + " --build " + quote(buildRoot) + " --config Release")) return 3;

        fs::path exeSource = buildRoot / "LAEEB-Engine.exe";
        if (!fs::exists(exeSource)) exeSource = buildRoot / "Release" / "LAEEB-Engine.exe";
        if (!fs::exists(exeSource)) exeSource = buildRoot / "sandbox.exe";
        if (!fs::exists(exeSource)) exeSource = buildRoot / "Release" / "sandbox.exe";
        if (!fs::exists(exeSource)) exeSource = buildRoot / "Debug" / "LAEEB-Engine.exe";
        copyRequiredFile(exeSource, outputRoot / "bin/LAEEB-Engine.exe");
        copyFileIfPresent(exeSource, outputRoot / "bin/sandbox.exe");

        fs::path pluginSource = buildRoot / "asset_processor_plugin.dll";
        if (!fs::exists(pluginSource)) pluginSource = buildRoot / "Release" / "asset_processor_plugin.dll";
        if (!fs::exists(pluginSource)) pluginSource = buildRoot / "Debug" / "asset_processor_plugin.dll";
        if (fs::exists(pluginSource)) copyRequiredFile(pluginSource, outputRoot / "plugins/asset_processor_plugin.dll");

        copyFileIfPresent("C:/Users/Ahmed/Downloads/glfw/glfw-3.4.bin.WIN64/lib-vc2022/glfw3.dll", outputRoot / "bin/glfw3.dll");
        copyTree(sourceRoot / "assets", outputRoot / "assets");
        copyTree(buildRoot / "shaders", outputRoot / "shaders");

        // MinGW runtime DLLs are copied from the compiler's bin directory.
        const fs::path mingwBin = envPath("MINGW_BIN");
        for (const char* dll : {"libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll"})
            if (!mingwBin.empty()) copyFileIfPresent(mingwBin / dll, outputRoot / "bin" / dll);

        // Vulkan loader: point VULKAN_SDK at a Windows SDK installation or set VULKAN_LOADER_DLL.
        fs::path loader = envPath("VULKAN_LOADER_DLL");
        if (loader.empty()) {
            const fs::path sdk = envPath("VULKAN_SDK");
            if (!sdk.empty()) loader = sdk / "Bin" / "vulkan-1.dll";
        }
        if (!loader.empty()) copyFileIfPresent(loader, outputRoot / "bin/vulkan-1.dll");

        // Optional: include slangc.exe to allow source-level shader hot reload in the package.
        const fs::path slangBin = envPath("SLANG_WINDOWS_BIN");
        if (!slangBin.empty()) copyFileIfPresent(slangBin / "slangc.exe", outputRoot / "bin/slangc.exe");

        std::ofstream readme(outputRoot / "README.txt");
        readme << "Vulkan Engine Windows deployment\n"
               << "Run bin\\sandbox.exe from this folder.\n"
               << "Place Vulkan ICD drivers on the target system.\n"
               << "For Slang hot reload, set SLANGC_PATH to bin\\slangc.exe or keep slangc.exe beside sandbox.exe.\n";
        std::cout << "[package] deployment ready: " << outputRoot << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[package] error: " << error.what() << '\n';
        return 1;
    }
}
