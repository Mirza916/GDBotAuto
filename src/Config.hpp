#pragma once

namespace mz {
    constexpr double kMinSpeed = 0.05;
    constexpr double kMaxSpeed = 10.0;

    // Hile ayarlari. Oyun kapaninca Geode'un saved value'larinda kalir.
    struct Config {
        bool noclip = false;
        bool speedhack = false;
        double speed = 0.5;
        bool speedAudio = true;
        bool tpsBypass = false;
        double tps = 480.0;
        bool safeMode = true;

        static Config& get();
        void load();
        void save() const;

        double activeSpeed() const { return speedhack ? speed : 1.0; }
    };
}
