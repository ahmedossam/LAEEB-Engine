#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

namespace engine::renderer {

class ShaderHotReload {
public:
    struct Program {
        std::string name;
        std::filesystem::path source;
        std::filesystem::path output;
        std::string entryPoint;
        std::string stage;
        std::string profile;
        std::filesystem::file_time_type sourceTime{};
        std::filesystem::file_time_type outputTime{};
    };

    explicit ShaderHotReload(std::filesystem::path compiler = {});
    void addProgram(std::string name, std::filesystem::path source,
                    std::filesystem::path output, std::string entryPoint,
                    std::string stage, std::string profile = "sm_6_6");
    std::size_t poll();
    const std::string& lastError() const { return lastError_; }

private:
    static std::string quote(const std::filesystem::path& path);
    bool compile(Program& program);
    bool changed(const Program& program) const;

    std::filesystem::path compiler_;
    std::vector<Program> programs_;
    std::string lastError_;
};

} // namespace engine::renderer
