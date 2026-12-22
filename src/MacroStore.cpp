#include "MacroStore.hpp"
#include "core/MacroJson.hpp"
#include <Geode/Geode.hpp>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

namespace mz::store {
    static constexpr auto kExtension = "mzmacro";
    static constexpr uint64_t kMaxFileSize = 64ull * 1024 * 1024;

    asp::fs::Path directory() {
        auto dir = Mod::get()->getSaveDir() / "macros";
        if (auto res = file::createDirectoryAll(dir); res.isErr()) {
            log::error("Makro klasoru olusturulamadi: {}", res.unwrapErr());
        }
        return dir;
    }

    static asp::fs::Path pathFor(std::string const& name) {
        return directory() / fmt::format("{}.{}", safeFileName(name), kExtension);
    }

    std::vector<std::string> list() {
        std::vector<std::string> names;
        auto iterator = asp::fs::iterDir(directory());
        if (iterator.isErr()) return names;

        for (auto entry : iterator.unwrap()) {
            if (entry.isErr()) continue;
            auto const& item = entry.unwrap();
            auto const extension = item.path.extension();
            auto const stem = item.path.stem();
            if (item.isFile() && extension && *extension == kExtension && stem) {
                names.emplace_back(*stem);
            }
        }
        std::ranges::sort(names, [](std::string const& a, std::string const& b) {
            return std::ranges::lexicographical_compare(a, b, [](unsigned char x, unsigned char y) {
                return std::tolower(x) < std::tolower(y);
            });
        });
        return names;
    }

    bool exists(std::string const& name) {
        return pathFor(name).exists();
    }

    Result<> save(Macro const& macro) {
        if (macro.empty()) return Err("kaydedilecek makro yok");
        // Once gecici dosyaya yazar, yarida kesilirse eski makro bozulmaz.
        auto res = file::writeStringSafe(pathFor(macro.name), macroToJson(macro));
        if (res.isErr()) return Err(res.unwrapErr().toString());
        return Ok();
    }

    Result<Macro> load(std::string const& name) {
        auto const path = pathFor(name);
        auto const size = asp::fs::fileSize(path);
        if (size.isErr()) return Err("dosya bulunamadi");
        if (size.unwrap() > kMaxFileSize) return Err("dosya cok buyuk");

        auto text = file::readString(path);
        if (text.isErr()) return Err(text.unwrapErr().toString());

        GEODE_UNWRAP_INTO(auto macro, macroFromJson(text.unwrap()));
        macro.name = safeFileName(name); // dosya adi her zaman gecerli olan
        return Ok(std::move(macro));
    }

    Result<> remove(std::string const& name) {
        if (asp::fs::removeFile(pathFor(name)).isErr()) return Err("dosya silinemedi");
        return Ok();
    }
}
