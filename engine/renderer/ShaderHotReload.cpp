#include "ShaderHotReload.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <system_error>

namespace engine::renderer {

ShaderHotReload::ShaderHotReload(std::filesystem::path compiler)
    : compiler_(compiler.empty() ? std::filesystem::path("slangc") : std::move(compiler)) {}

void ShaderHotReload::addProgram(std::string name, std::filesystem::path source,
                                 std::filesystem::path output, std::string entryPoint,
                                 std::string stage, std::string profile) {
    Program program{std::move(name), std::move(source), std::move(output),
                    std::move(entryPoint), std::move(stage), std::move(profile)};
    std::error_code ec;
    program.sourceTime = std::filesystem::last_write_time(program.source, ec);
    program.outputTime = std::filesystem::last_write_time(program.output, ec);
    programs_.push_back(std::move(program));
}

std::string ShaderHotReload::quote(const std::filesystem::path& path) {
    std::string value = path.string();
    std::string escaped;
    escaped.reserve(value.size() + 2);
    escaped.push_back('"');
    for (const char c : value) {
        if (c == '"') escaped.push_back('\\');
        escaped.push_back(c);
    }
    escaped.push_back('"');
    return escaped;
}

bool ShaderHotReload::changed(const Program& program) const {
    std::error_code ec;
    const auto sourceTime = std::filesystem::last_write_time(program.source, ec);
    if (ec) return false;
    const auto outputTime = std::filesystem::last_write_time(program.output, ec);
    return sourceTime != program.sourceTime || ec || outputTime < sourceTime;
}

bool ShaderHotReload::compile(Program& program) {
    const auto parent = program.output.parent_path();
    std::error_code ec;
    std::filesystem::create_directories(parent, ec);
    const auto temporary = program.output.string() + ".reload.tmp";
    const std::string command = quote(compiler_) + " " + quote(program.source) +
        " -target spirv -profile " + program.profile +
        " -entry " + program.entryPoint + " -stage " + program.stage +
        " -o " + quote(temporary);
    const int result = std::system(command.c_str());
    if (result != 0) {
        lastError_ = "Slang compilation failed for " + program.name +
                     " (exit code " + std::to_string(result) + ")";
        std::filesystem::remove(temporary, ec);
        return false;
    }
    std::filesystem::rename(temporary, program.output, ec);
    if (ec) {
        // Windows cannot replace an existing file with rename().
        std::filesystem::remove(program.output, ec);
        ec.clear();
        std::filesystem::rename(temporary, program.output, ec);
    }
    if (ec) {
        lastError_ = "Cannot publish reloaded SPIR-V for " + program.name +
                     ": " + ec.message();
        std::filesystem::remove(temporary, ec);
        return false;
    }
    program.sourceTime = std::filesystem::last_write_time(program.source, ec);
    program.outputTime = std::filesystem::last_write_time(program.output, ec);
    lastError_.clear();
    return true;
}

std::size_t ShaderHotReload::poll() {
    std::size_t rebuilt = 0;
    for (auto& program : programs_) {
        if (changed(program) && compile(program)) ++rebuilt;
    }
    return rebuilt;
}

} // namespace engine::renderer
