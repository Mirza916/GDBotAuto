#include "Bot.hpp"
#include "Config.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <optional>
#include <utility>

using namespace geode::prelude;
using namespace mz;

class $modify(MZPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_status = nullptr;
        std::string m_statusText;
        float m_skippedVisualTime = 0.f;
        std::optional<bool> m_realTestMode; // safe mode bitis ekrani icin actiysa eski deger
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        Bot::get().leaveLevel();
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        if (m_uiLayer) {
            auto label = CCLabelBMFont::create("", "bigFont.fnt");
            label->setAnchorPoint({ 0.f, 0.f });
            label->setPosition({ 4.f, 3.f });
            label->setScale(0.3f);
            label->setOpacity(150);
            label->setID("status-label"_spr);
            m_uiLayer->addChild(label, 100);
            m_fields->m_status = label;
        }
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto& bot = Bot::get();
        if (bot.cheating()) bot.cheatedAttempt = true;
        if (bot.skipVisuals) return;

        auto fields = m_fields.self();
        if (!fields->m_status) return;
        if (auto text = bot.statusText(); text != fields->m_statusText) {
            fields->m_status->setString(text.c_str());
            fields->m_statusText = std::move(text);
        }
    }

    // Karede birden fazla tick varsa gorunurluk sadece sonuncusunda hesaplanir (vanilla da kare basina bir).
    void updateVisibility(float dt) {
        auto fields = m_fields.self();
        if (Bot::get().skipVisuals) {
            fields->m_skippedVisualTime += dt;
            return;
        }
        PlayLayer::updateVisibility(dt + std::exchange(fields->m_skippedVisualTime, 0.f));
    }

    void resetLevel() {
        auto& bot = Bot::get();
        if (auto real = std::exchange(m_fields->m_realTestMode, std::nullopt)) m_isTestMode = *real;
        bot.drainInputs(this); // olum aninda birakilan tuslari kacirma
        bot.cheatedAttempt = bot.cheating();
        bot.beforeReset();
        bot.resetting = true;
        PlayLayer::resetLevel();
        bot.resetting = false;
        bot.afterReset(this);
    }

    CheckpointObject* createCheckpoint() {
        auto checkpoint = PlayLayer::createCheckpoint();
        Bot::get().checkpointCreated(checkpoint);
        return checkpoint;
    }

    void loadFromCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::loadFromCheckpoint(checkpoint);
        Bot::get().checkpointLoaded(checkpoint);
    }

    bool shouldProtectSave() {
        auto const& bot = Bot::get();
        return Config::get().safeMode && (bot.cheatedAttempt || bot.cheating());
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // m_anticheatSpike oyunun kendi hasar testi, onu engellersek oyun bozulur.
        if (Config::get().noclip && object != m_anticheatSpike) return;

        // m_isTestMode acikken oyun yuzde/yildiz kaydetmez (StartPos ile ayni davranis).
        bool const previous = m_isTestMode;
        if (this->shouldProtectSave()) m_isTestMode = true;
        PlayLayer::destroyPlayer(player, object);
        m_isTestMode = previous;
    }

    void levelComplete() {
        // Bitis animasyonu ve sonuc ekrani sonradan calistigi icin bir sonraki reset'e kadar acik kalir.
        if (this->shouldProtectSave() && !m_fields->m_realTestMode) {
            m_fields->m_realTestMode = m_isTestMode;
            m_isTestMode = true;
        }
        PlayLayer::levelComplete();
        Bot::get().levelCompleted();
    }

    void onQuit() {
        Bot::get().leaveLevel();
        PlayLayer::onQuit();
    }
};
