#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace mz {
    // "Oyunun o noktaya bictigi sure (timeForPos) -> makronun tick'i" eslemesi. StartPos'tan baslarken
    // hangi tick'ten devam edilecegini bulmak icin kullanilir. Konum icermez.
    struct TimeMark {
        uint32_t tick = 0;
        double time = 0;

        bool operator==(TimeMark const&) const = default;
    };

    inline uint32_t toTick(double value) {
        if (!(value > 0)) return 0;
        return static_cast<uint32_t>(std::min(std::round(value), 4.0e9));
    }

    // Zamana karsilik gelen tick. Isaretlerin disinda kalan kisim normal hizda kabul edilir.
    inline uint32_t tickForTime(std::vector<TimeMark> const& marks, double time, double tps) {
        if (marks.empty()) return toTick(time * tps);
        if (time <= marks.front().time) return toTick(marks.front().tick - (marks.front().time - time) * tps);
        for (size_t i = 1; i < marks.size(); ++i) {
            auto const& a = marks[i - 1];
            auto const& b = marks[i];
            if (time < std::min(a.time, b.time) || time > std::max(a.time, b.time)) continue;
            if (a.time == b.time) return a.tick;
            return toTick(a.tick + (time - a.time) / (b.time - a.time) * (b.tick - a.tick));
        }
        return toTick(marks.back().tick + (time - marks.back().time) * tps);
    }

    // Ornekleri dogru parcalarina sikistirir (swinging door): sadece hiz gercekten degisince isaret
    // eklenir, yani sabit hizli bir bolumde birkac isaret yeter.
    class TimelineBuilder {
    public:
        void reset() { *this = {}; }

        void add(std::vector<TimeMark>& marks, TimeMark sample, double tps) {
            if (!std::isfinite(sample.time)) return;
            if (marks.empty()) {
                marks.push_back(sample);
                m_last = sample;
                return;
            }
            if (sample.tick <= marks.back().tick) return;

            double const tolerance = 0.15 / tps; // tick'in ~altida biri
            if (!this->fits(marks.back(), sample, tolerance)) {
                marks.push_back(m_last);
                m_low = -std::numeric_limits<double>::infinity();
                m_high = std::numeric_limits<double>::infinity();
                this->fits(marks.back(), sample, tolerance);
            }
            m_last = sample;
        }

        // Kayit bitince son ornegi de yaz.
        void finish(std::vector<TimeMark>& marks) {
            if (!marks.empty() && m_last.tick > marks.back().tick) marks.push_back(m_last);
            this->reset();
        }

        // Checkpoint'e donus: o tick'ten sonrasini at.
        void rewind(std::vector<TimeMark>& marks, uint32_t tick) {
            if (!marks.empty() && m_last.tick > marks.back().tick && m_last.tick < tick) marks.push_back(m_last);
            while (!marks.empty() && marks.back().tick >= tick) marks.pop_back();
            this->reset();
            if (!marks.empty()) m_last = marks.back();
        }

    private:
        bool fits(TimeMark const& anchor, TimeMark const& sample, double tolerance) {
            double const ticks = sample.tick - anchor.tick;
            double const low = std::max(m_low, (sample.time - tolerance - anchor.time) / ticks);
            double const high = std::min(m_high, (sample.time + tolerance - anchor.time) / ticks);
            if (low > high) return false;
            m_low = low;
            m_high = high;
            return true;
        }

        TimeMark m_last;
        double m_low = -std::numeric_limits<double>::infinity();
        double m_high = std::numeric_limits<double>::infinity();
    };
}
