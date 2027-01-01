#pragma once
#include <filesystem>
#include <iosfwd>

namespace fs = std::filesystem;
enum class Build { Reference, EU, Other };
enum class Archives { Complete, Partial, Missing };

bool describe_exe(const fs::path& path, Build& build, std::ostream& out);
Archives describe_resources(const fs::path& dir, std::ostream& out);
