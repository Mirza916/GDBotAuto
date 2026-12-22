#include "Bot.hpp"
#include "Config.hpp"
#include "MacroStore.hpp"
#include "core/MacroJson.hpp"
#include <cmath>
#include <utility>

using namespace geode::prelude;

namespace mz {
    Bot& Bot::get() {
        static Bot instance;
        return instance;
    }

    void Bot::record(PlayLayer* layer) {
        Macro meta;
        meta.levelName = layer->m_level->m_levelName;
        meta.levelID = layer->m_level->m_levelID.value();
        meta.name = safeFileName(meta.levelName);
        meta.tps = Config::get().tpsBypass ? Config::get().tps : kBaseTps;
        engine.startRecording(std::move(meta));
    }

    void Bot::play(Macro macro) {
        engine.startPlaying(std::move(macro));
    }

    void Bot::stop() {
        if (!engine.active()) return;
        bool const wasPlaying = engine.playing();
        engine.stop();
        // Makronun basili biraktigi tuslar oyunda takili kalmasin.
        if (wasPlaying) this->releaseAll();
    }

    void Bot::releaseAll() {
        auto layer = PlayLayer::get();
        if (!layer || !layer->m_player1) return;
        applying = true;
        for (int button = 1; button <= (layer->m_isPlatformer ? 3 : 1); ++button) {
            layer->handleButton(false, button, true);
            layer->handleButton(false, button, false);
        }
        applying = false;
    }

    bool Bot::usesCustomLoop() const {
        return engine.active() || this->currentTps() != kBaseTps;
    }

    double Bot::currentTps() const {
        if (engine.active()) return engine.macro().tps;
        return Config::get().tpsBypass ? Config::get().tps : kBaseTps;
    }

    void Bot::drainInputs(GJBaseGameLayer* layer) {
        if (!engine.active()) return;
        for (auto const& command : layer->m_queuedButtons) {
            engine.userInput(static_cast<int>(command.m_button), command.m_isPlayer2, command.m_isPush);
        }
        layer->m_queuedButtons.clear();
    }

    void Bot::applyTick(GJBaseGameLayer* layer) {
        applying = true;
        for (auto const& input : engine.beginTick()) {
            layer->handleButton(input.down, input.button, !input.player2);
        }
        applying = false;
    }

    void Bot::afterReset(PlayLayer* layer) {
        auto const checkpoint = std::exchange(m_loadedCheckpoint, std::nullopt);
        bool const unknown = std::exchange(m_unknownCheckpoint, false);
        if (!engine.active()) return;

        if (unknown) {
            this->stop();
            Notification::create("Checkpoint makroda yok, bot durdu", NotificationIcon::Warning)->show();
            return;
        }
        if (checkpoint) {
            layer->m_randomSeed = checkpoint->seed;
            engine.rewind(checkpoint->tick);
            return;
        }
        // Random trigger'lar da ayni ciksin.
        if (engine.recording()) engine.macro().seed = layer->m_randomSeed;
        else layer->m_randomSeed = engine.macro().seed;
        engine.reset();
    }

    void Bot::checkpointCreated(CheckpointObject* checkpoint, GJBaseGameLayer* layer) {
        if (!checkpoint || !engine.active()) return;
        // Tick'in icinde olustuysa o tick zaten islenmis demektir, donuste bir sonrakinden devam edilir.
        m_checkpoints[checkpoint] = { engine.tick() + (inTick ? 1u : 0u), layer->m_randomSeed };
    }

    void Bot::checkpointLoaded(CheckpointObject* checkpoint) {
        if (!engine.active()) return;
        if (auto it = m_checkpoints.find(checkpoint); it != m_checkpoints.end()) {
            m_loadedCheckpoint = it->second;
        }
        else {
            m_unknownCheckpoint = true;
        }
    }

    void Bot::levelCompleted() {
        if (!engine.recording()) return;
        engine.stop();

        // Bolum bitti: kayit kaybolmasin diye otomatik kaydet.
        auto macro = engine.macro();
        macro.name = safeFileName(macro.levelName) + " auto";
        if (auto res = store::save(macro); res.isErr()) {
            log::error("Otomatik kayit basarisiz: {}", res.unwrapErr());
            Notification::create("Makro kaydedilemedi", NotificationIcon::Error)->show();
        }
        else {
            Notification::create(fmt::format("Makro kaydedildi: {}", macro.name), NotificationIcon::Success)->show();
        }
    }

    void Bot::leaveLevel() {
        engine.stop();
        m_checkpoints.clear();
        m_loadedCheckpoint.reset();
        m_unknownCheckpoint = false;
        inTick = tickArmed = skipVisuals = applying = resetting = cheatedAttempt = false;
    }

    bool Bot::cheating() const {
        auto const& config = Config::get();
        return config.noclip || config.activeSpeed() != 1.0 || this->currentTps() != kBaseTps || engine.playing();
    }

    std::string Bot::statusText() const {
        auto const& config = Config::get();
        std::string text;
        auto add = [&](std::string part) {
            if (!text.empty()) text += " | ";
            text += part;
        };
        double const seconds = engine.tick() / this->currentTps();
        if (engine.recording()) add(fmt::format("REC {:.1f}s", seconds));
        if (engine.playing()) {
            add(engine.finished() ? "PLAY bitti" : fmt::format("PLAY {:.1f}/{:.1f}s", seconds, engine.macro().seconds()));
        }
        if (this->currentTps() != kBaseTps) add(fmt::format("{:g} TPS", this->currentTps()));
        if (config.activeSpeed() != 1.0) add(fmt::format("{:g}x", config.speed));
        if (config.noclip) add("Noclip");
        return text;
    }
}
