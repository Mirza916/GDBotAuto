#include "Bot.hpp"
#include "Config.hpp"
#include "MacroStore.hpp"
#include "core/MacroJson.hpp"
#include "core/Seed.hpp"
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
        // Seed changer kapaliysa rastgele bir seed secilir ve bu kayit boyunca sabit kalir.
        meta.seed = Config::get().seedChanger ? Config::get().seed : GameToolbox::getfast_srand();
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

    bool Bot::macroDeleted(std::string const& name) {
        // Kayit sirasinda dokunma: ayni isimli eski dosyayi silmek yeni kaydi yok etmemeli.
        if (!engine.playing() || engine.macro().name != safeFileName(name)) return false;
        this->stop();
        engine.clear();
        return true;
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
        return engine.active() || Config::get().seedChanger || this->currentTps() != kBaseTps;
    }

    double Bot::currentTps() const {
        if (engine.active()) return engine.macro().tps;
        return Config::get().tpsBypass ? Config::get().tps : kBaseTps;
    }

    std::optional<uint64_t> Bot::activeSeed() const {
        if (engine.active()) return engine.macro().seed;
        if (Config::get().seedChanger) return Config::get().seed;
        return std::nullopt;
    }

    void Bot::seedTick() {
        if (auto seed = this->activeSeed()) GameToolbox::fast_srand(mixSeed(*seed, m_attemptTick));
        ++m_attemptTick;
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

    void Bot::beforeReset() {
        // Reset sirasinda da rastgele sayi cekilebiliyor.
        if (auto seed = this->activeSeed()) GameToolbox::fast_srand(*seed);
    }

    void Bot::afterReset() {
        auto const checkpoint = std::exchange(m_loadedCheckpoint, std::nullopt);
        m_attemptTick = checkpoint ? checkpoint->tick : 0;
        if (!engine.active()) return;

        if (!checkpoint) {
            engine.reset();
        }
        else if (checkpoint->inMacro) {
            engine.rewind(checkpoint->tick);
        }
        else {
            this->stop();
            Notification::create("Checkpoint makroda yok, bot durdu", NotificationIcon::Warning)->show();
        }
    }

    void Bot::checkpointCreated(CheckpointObject* checkpoint) {
        if (!checkpoint) return;
        // Bot calisirken engine.tick() ile m_attemptTick ayni ilerler. seedTick sayaci tick'in basinda
        // artirdigi icin, tick'in icinde olusan checkpoint kendiliginden bir sonraki tick'i gosterir.
        m_checkpoints[checkpoint] = { m_attemptTick, engine.active() };
    }

    void Bot::checkpointLoaded(CheckpointObject* checkpoint) {
        auto it = m_checkpoints.find(checkpoint);
        m_loadedCheckpoint = it != m_checkpoints.end() ? it->second : CheckpointInfo { 0, false };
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
        m_attemptTick = 0;
        inTick = tickArmed = skipVisuals = applying = resetting = cheatedAttempt = false;
    }

    bool Bot::cheating() const {
        auto const& config = Config::get();
        return config.noclip || config.seedChanger || config.activeSpeed() != 1.0 || this->currentTps() != kBaseTps || engine.playing();
    }

    std::string Bot::statusText() const {
        auto const& config = Config::get();
        std::string text;
        auto add = [&](std::string part) {
            if (!text.empty()) text += " | ";
            text += part;
        };
        // Kayit/oynatma durumu bilerek yazilmaz; sadece pause menusundeki ekranda gorunur.
        if (this->currentTps() != kBaseTps) add(fmt::format("{:g} TPS", this->currentTps()));
        if (config.activeSpeed() != 1.0) add(fmt::format("{:g}x", config.speed));
        if (config.seedChanger && !engine.playing()) add(fmt::format("Seed {}", config.seed));
        if (config.noclip) add("Noclip");
        return text;
    }
}
