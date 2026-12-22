#pragma once
#include "core/Macro.hpp"
#include <Geode/Result.hpp>
#include <asp/fs/fs.hpp>
#include <string>
#include <vector>

// Makrolar <mod save dir>/macros/<isim>.mzmacro olarak tutulur (icerik duz JSON).
namespace mz::store {
    asp::fs::Path directory();
    std::vector<std::string> list();
    bool exists(std::string const& name);
    geode::Result<> save(Macro const& macro);
    geode::Result<Macro> load(std::string const& name);
    geode::Result<> remove(std::string const& name);
}
