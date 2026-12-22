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
            m_macro.inputs.clear();
            m_macro.length = 0;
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

        // Bolum bastan basladi.
        void reset() {
            m_tick = 0;
            m_nextInput = 0;
            m_pending.clear();
            if (recording()) {
                m_macro.inputs.clear();
                m_macro.length = 0;
                // Tus basiliyken yeniden dogduysak tick 0'da basili say.
                this->pushHeld(m_physical, true);
            }
        }

        // Practice checkpoint'ine donuldu; siradaki tick `tick` olacak.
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
                // Makroda basili kalan tuslari birak, gercekten basili olanlari yeniden bas.
                this->pushHeld(held, false);
                this->pushHeld(m_physical, true);
            }
            else {
                m_nextInput = static_cast<size_t>(firstInput - m_macro.inputs.begin());
                this->pushHeld(held, true);
            }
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
        Held m_physical{};
    };
}
