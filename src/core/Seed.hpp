#pragma once
#include <cstdint>

namespace mz {
    // Her tick'in rastgelelik durumu sadece (seed, tick) ikilisinden uretilir (splitmix64).
    // Oyunun RNG'si global: efektler de ayni diziden sayi cekiyor ve ne kadar cektikleri FPS'e bagli.
    // Seed'i bir kez vermek yetmez; tick basina vermek random trigger'lari her denemede ayni yapar.
    constexpr uint64_t mixSeed(uint64_t seed, uint32_t tick) {
        uint64_t z = seed + (static_cast<uint64_t>(tick) + 1) * 0x9E3779B97F4A7C15ull;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
}
