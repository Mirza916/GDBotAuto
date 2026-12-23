#pragma once
#include "Macro.hpp"
#include <algorithm>
#include <array>
#include <utility>

namespace mz {
    enum class Mode { Idle, Recording, Playing };

    // Kayit/oynatma durum makinesi.
    //
    // Determinizmin temeli: kayitta da oynatmada da input'lar AYNI noktada (tick basinda, beginTick
    // ile) uygulanir. Kayitta oyuncunun input'u oyuna direkt gitmez, once buradan gecer.
    class Engine {
    public:
        using Held = std::array<std::array<bool, 4>, 2>; // [player2][button]

        Mode mode() const { return m_mode; }
        bool active() const { return m_mode != Mode::Idle; }
        bool recording() const { return m_mode == Mode::Recording; }
        bool playing() const { return m_mode == Mode::Playing; }
        uint32_t tick() const { return m_tick; }
        Macro const& macro() const { return m_macro; }
        Macro& macro() { return m_macro; }

        // Oynatma bitti: ne input ne de kayitli sure kaldi.
        bool finished() const {
            return playing() && m_nextInput >= m_macro.inputs.size() && m_tick >= m_macro.length;
        }

        void startRecording(Macro meta) {
            m_macro = std::move(meta);
            m_mode = Mode::Recording;
            m_physical = {};
            this->reset();
        }

        void startPlaying(Macro macro) {
            m_macro = std::move(macro);
            m_mode = Mode::Playing;
            m_physical = {};
            this->reset();
        }

        // Makro bellekte kalir, boylece durdurduktan sonra kaydedilebilir.
        void stop() {
            if (recording()) m_timeline.finish(m_macro.timeline);
            m_mode = Mode::Idle;
            m_pending.clear();
        }

        // Durdurur ve makroyu bellekten de atar.
        void clear() {
            this->stop();
            m_macro = {};
            m_tick = 0;
            m_nextInput = 0;
        }

        // StartPos'un suresine karsilik gelen tick. Sure 0 ise bolumun basi.
        uint32_t tickAt(double time) const {
            if (recording()) return toTick(time * m_macro.tps);
            uint32_t const tick = tickForTime(m_macro.timeline, time, m_macro.tps);
            // Eski bir makro bu StartPos'a varmadan bitiyorsa zaten StartPos'tan kaydedilmistir.
            return m_macro.legacy && tick >= m_macro.length ? 0 : tick;
        }

        // Yeni deneme basladi; siradaki tick `start` olacak (StartPos yoksa 0).
        void reset(uint32_t start = 0) {
            if (playing()) return this->rewind(start);

            m_tick = start;
            m_nextInput = 0;
            m_pending.clear();
            if (recording()) {
                m_macro.inputs.clear();
                m_macro.timeline.clear();
                m_timeline.reset();
                m_macro.start = start;
                m_macro.length = start;
                // Tus basiliyken yeniden dogduysak ilk tick'te basili say.
                this->pushHeld(m_physical, true);
            }
        }

        // Makronun ortasindan devam et (practice checkpoint'i veya StartPos); siradaki tick `tick` olacak.
        void rewind(uint32_t tick) {
            m_tick = tick;
            m_pending.clear();

            auto const firstInput = std::lower_bound(
                m_macro.inputs.begin(), m_macro.inputs.end(), tick,
                [](Input const& i, uint32_t t) { return i.tick < t; }
            );

            Held held{};
            for (auto it = m_macro.inputs.begin(); it != firstInput; ++it) {
                held[it->player2][it->button] = it->down;
            }

            if (recording()) {
                m_macro.inputs.erase(firstInput, m_macro.inputs.end());
                m_macro.length = std::min(m_macro.length, tick);
                m_timeline.rewind(m_macro.timeline, tick);
                // Makroda basili kalan tuslari birak, gercekten basili olanlari yeniden bas.
                this->pushHeld(held, false);
                this->pushHeld(m_physical, true);
            }
            else {
                m_nextInput = static_cast<size_t>(firstInput - m_macro.inputs.begin());
                this->pushHeld(held, true);
            }
        }

        // Bu kayit/oynatmada olusmamis bir checkpoint'e donuldu: tick'i sureden bul, durmadan devam et.
        void resync(double time) {
            uint32_t const tick = tickForTime(m_macro.timeline, time, m_macro.tps);
            // Kayitta olmayan bir yerse kayit oradan baslar, arada bosluk birakilmaz.
            if (recording() && (m_macro.empty() || tick < m_macro.start || tick > m_macro.length)) {
                return this->reset(tick);
            }
            this->rewind(tick);
        }

        // Oyuncudan gelen input. Kayitta siraya girer, oynatmada yok sayilir.
        void userInput(int button, bool player2, bool down) {
            if (button < 1 || button > 3) return;
            m_physical[player2][button] = down;
            if (recording()) {
                m_pending.push_back({ 0, static_cast<uint8_t>(button), player2, down });
            }
        }

        // Bu tick'te oyuna uygulanacak input'lar.
        std::vector<Input> beginTick() {
            std::vector<Input> out = std::exchange(m_pending, {});
            for (auto& input : out) input.tick = m_tick;

            if (recording()) {
                m_macro.inputs.insert(m_macro.inputs.end(), out.begin(), out.end());
            }
            else if (playing()) {
                while (m_nextInput < m_macro.inputs.size() && m_macro.inputs[m_nextInput].tick <= m_tick) {
                    out.push_back(m_macro.inputs[m_nextInput++]);
                }
            }
            return out;
        }

        // Saniyede ~60 ornek yeterli.
        bool wantsTime() const {
            auto const interval = std::max<uint32_t>(1, static_cast<uint32_t>(m_macro.tps / 60.0));
            return recording() && (m_tick - m_macro.start) % interval == 0;
        }

        void addTime(double time) {
            m_timeline.add(m_macro.timeline, { m_tick, time }, m_macro.tps);
        }

        void endTick() {
            ++m_tick;
            if (recording()) m_macro.length = m_tick;
        }

    private:
        void pushHeld(Held const& held, bool down) {
            for (int p = 0; p < 2; ++p) {
                for (int b = 1; b <= 3; ++b) {
                    if (held[p][b]) m_pending.push_back({ 0, static_cast<uint8_t>(b), p == 1, down });
                }
            }
        }

        Mode m_mode = Mode::Idle;
        Macro m_macro;
        uint32_t m_tick = 0;
        size_t m_nextInput = 0;
        std::vector<Input> m_pending;
        TimelineBuilder m_timeline;
        Held m_physical{};
    };
}
