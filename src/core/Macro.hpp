#pragma once
// Oyundan bagimsiz veri tipleri. Geode/cocos include etmez, bu yuzden PC'de tek basina test edilebilir.
#include "Timeline.hpp"
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace mz {
    // 2.2'nin kendi fizik hizi. Bot bunun altina inmez: GJBaseGameLayer::update adim sayisini
    // max(1, round(dt*60 / min(timeWarp,1) * 4)) ile buluyor, yani 240 alti "TPS" zaten sahte olur.
    constexpr double kBaseTps = 240.0;
    constexpr double kMaxTps = 1920.0;

    struct Input {
        uint32_t tick = 0;
        uint8_t button = 1;   // PlayerButton: 1 = Jump, 2 = Left, 3 = Right
        bool player2 = false;
        bool down = false;

        bool operator==(Input const&) const = default;
    };

    // Makro sadece click tutar: hangi tick'te hangi tus basildi/birakildi. Konum kaydi yoktur.
    struct Macro {
        std::string name;
        std::string levelName;
        int levelID = 0;
        double tps = kBaseTps;
        uint64_t seed = 0;
        uint32_t start = 0;  // kaydin basladigi tick (StartPos'tan kaydedildiyse > 0)
        uint32_t length = 0; // kaydin bittigi tick
        bool legacy = false; // v1.1.2 ve oncesi: tick'ler nereden baslandiysa oradan sayilmis
        std::vector<Input> inputs;
        std::vector<TimeMark> timeline;

        bool empty() const { return length <= start; }
        size_t clicks() const {
            return static_cast<size_t>(std::ranges::count_if(inputs, [](Input const& i) { return i.down; }));
        }
        double seconds() const { return tps > 0 && length > start ? (length - start) / tps : 0; }
    };
}
