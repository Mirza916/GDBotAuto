#include "Config.hpp"
#include "core/Macro.hpp"
#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace mz {
    Config& Config::get() {
        static Config instance;
        return instance;
    }

    static double sane(double value, double min, double max, double fallback) {
        return std::isfinite(value) ? std::clamp(value, min, max) : fallback;
    }

    void Config::load() {
        auto mod = Mod::get();
        noclip = mod->getSavedValue<bool>("noclip", noclip);
        speedhack = mod->getSavedValue<bool>("speedhack", speedhack);
        speed = sane(mod->getSavedValue<double>("speed", speed), kMinSpeed, kMaxSpeed, 0.5);
        speedAudio = mod->getSavedValue<bool>("speed-audio", speedAudio);
        tpsBypass = mod->getSavedValue<bool>("tps-bypass", tpsBypass);
        tps = sane(mod->getSavedValue<double>("tps", tps), kBaseTps, kMaxTps, 480.0);
        seedChanger = mod->getSavedValue<bool>("seed-changer", seedChanger);
        seed = std::min(mod->getSavedValue<uint64_t>("seed", seed), kMaxSeed);
        safeMode = mod->getSavedValue<bool>("safe-mode", safeMode);
    }

    void Config::save() const {
        auto mod = Mod::get();
        mod->setSavedValue("noclip", noclip);
        mod->setSavedValue("speedhack", speedhack);
        mod->setSavedValue("speed", speed);
        mod->setSavedValue("speed-audio", speedAudio);
        mod->setSavedValue("tps-bypass", tpsBypass);
        mod->setSavedValue("tps", tps);
        mod->setSavedValue("seed-changer", seedChanger);
        mod->setSavedValue("seed", seed);
        mod->setSavedValue("safe-mode", safeMode);
    }
}

$on_mod(Loaded) {
    mz::Config::get().load();
}
