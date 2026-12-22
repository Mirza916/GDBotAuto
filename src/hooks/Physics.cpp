#include "Bot.hpp"
#include "Config.hpp"
#include "core/TickClock.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <utility>

using namespace geode::prelude;
using namespace mz;

// TPS bypass + bot dongusu.
//
// Oyun kare basina update(dt) cagirip icinde N fizik adimi atiyor. Biz bunun yerine orijinal
// update'i her tick icin ayri ayri, tam bir tick uzunlugunda cagiriyoruz. 240 TPS ve ustunde oyunun
// kendi formulu bu sureden her zaman 1 adim cikariyor, yani adres patch'lemeye gerek kalmiyor.
class $modify(MZPhysics, GJBaseGameLayer) {
    bool isPlayLayer() {
        return static_cast<GJBaseGameLayer*>(PlayLayer::get()) == this;
    }

    void update(float dt) {
        auto& bot = Bot::get();
        if (!this->isPlayLayer() || !bot.usesCustomLoop()) return GJBaseGameLayer::update(dt);

        bot.drainInputs(this);
        if (!m_started) return GJBaseGameLayer::update(dt);

        // Orijinal getModifiedDelta'nin yaptigi: devam ettikten sonraki ilk karelerin suresini sayma.
        if (m_resumeTimer > 0) {
            --m_resumeTimer;
            dt = 0.f;
        }

        double const tps = bot.currentTps();
        double accumulator = m_extraDelta + dt;

        runTicks(
            accumulator, maxTicksPerFrame(tps, Config::get().activeSpeed()),
            [&] { return tickStep(m_gameState.m_timeWarp, tps); },
            [&](double step, bool isLast) {
                this->runTick(step, isLast);
                // Tick sirasinda oyun duraklatilmis ya da bot durdurulmus olabilir.
                auto layer = PlayLayer::get();
                return layer && !layer->m_isPaused && bot.currentTps() == tps;
            }
        );
        m_extraDelta = accumulator;
    }

    void runTick(double step, bool isLast) {
        auto& bot = Bot::get();
        bot.inTick = true;
        bot.tickLength = step;
        bot.tickArmed = bot.engine.active();
        bot.skipVisuals = !isLast;
        bot.seedTick();

        GJBaseGameLayer::update(static_cast<float>(step));

        bot.skipVisuals = false;
        bot.tickArmed = false;
        bot.inTick = false;
        if (bot.engine.active()) bot.engine.endTick();
    }

    double getModifiedDelta(float dt) {
        auto& bot = Bot::get();
        return bot.inTick ? bot.tickLength : GJBaseGameLayer::getModifiedDelta(dt);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

        auto& bot = Bot::get();
        if (bot.inTick && std::exchange(bot.tickArmed, false)) bot.applyTick(this);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        auto& bot = Bot::get();
        if (!bot.engine.active() || bot.applying || !this->isPlayLayer()) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
        // Reset sirasinda oyunun kendi bastigi tuslar: Engine basili tuslari zaten biliyor.
        if (bot.resetting) return;
        // Baska bir modun direkt bastigi tus: kayitta siradaki tick'e alinir, oynatmada yok sayilir.
        bot.engine.userInput(button, !isPlayer1, down);
    }
};
