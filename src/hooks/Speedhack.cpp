#include "Config.hpp"
#include <Geode/Geode.hpp>
#include <Geode/fmod/fmod.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;
using namespace mz;

static void setMusicPitch(float pitch) {
    static float s_current = 1.f;
    if (s_current == pitch) return;

    auto engine = FMODAudioEngine::sharedEngine();
    if (!engine || !engine->m_system) return;
    FMOD::ChannelGroup* master = nullptr;
    if (engine->m_system->getMasterChannelGroup(&master) != FMOD_OK || !master) return;
    if (master->setPitch(pitch) == FMOD_OK) s_current = pitch;
}

// Sadece bolum oynanirken calisir; menuler ve pause ekrani normal hizda kalir.
class $modify(CCScheduler) {
    void update(float dt) {
        auto const& config = Config::get();
        auto layer = PlayLayer::get();
        bool const active = config.speedhack && layer && !layer->m_isPaused;
        auto const speed = active ? static_cast<float>(config.speed) : 1.f;

        setMusicPitch(config.speedAudio ? speed : 1.f);
        CCScheduler::update(dt * speed);
    }
};
