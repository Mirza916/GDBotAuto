#pragma once
#include "Macro.hpp"
#include <Geode/Result.hpp>
#include <matjson.hpp>

namespace mz {
    std::string macroToJson(Macro const& macro);
    geode::Result<Macro> macroFromJson(std::string_view text);

    // Dosya adi olarak guvenli isim (klasor disina cikamaz, Windows'ta yasak karakter icermez).
    std::string safeFileName(std::string_view name);
}
