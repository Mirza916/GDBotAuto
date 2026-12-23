#pragma once
#include "core/Engine.hpp"
#include <Geode/Geode.hpp>
#include <optional>
#include <string>
#include <unordered_map>

namespace mz {
    // Engine ile oyun arasindaki kopru. Tum hook'lar buradan gecer.
    class Bot {
    public:
        static Bot& get();

        Engine engine;

        // --- UI ---
        void record(PlayLayer* layer);
        void play(Macro macro);
        void stop();
        // Dosyasi silinen makro su an caliyorsa durdurup bellekten atar. Durdurduysa true doner.
        bool macroDeleted(std::string const& name);

        // --- hook'lar ---
        bool usesCustomLoop() const;
        double currentTps() const;
        // Makronun seed'i her zaman once gelir, yoksa seed changer; ikisi de yoksa oyun kendi haline kalir.
        std::optional<uint64_t> activeSeed() const;
        // Tus kuyrugunu oyundan once alir; boylece kayit ve oynatma ayni noktada calisir.
        void drainInputs(GJBaseGameLayer* layer);
        void applyTick(GJBaseGameLayer* layer);
        void beforeReset();
        void afterReset(PlayLayer* layer);
        void seedTick();
        void checkpointCreated(CheckpointObject* checkpoint);
        void checkpointLoaded(CheckpointObject* checkpoint);
        void levelCompleted();
        void leaveLevel();

        bool cheating() const;
        std::string statusText() const;

        // Fizik dongusunun anlik durumu
        bool inTick = false;       // orijinal update su an bizim tick'imizi calistiriyor
        double tickLength = 0;
        bool tickArmed = false;    // bu tick'in input'lari henuz uygulanmadi
        bool skipVisuals = false;  // karenin son tick'i degil, gorunurluk guncellemesini atla
        bool applying = false;     // handleButton'u bot cagiriyor
        bool resetting = false;    // resetLevel icindeyiz
        bool cheatedAttempt = false;

    private:
        struct CheckpointInfo {
            uint32_t tick;
            uint32_t session; // hangi kayit/oynatma sirasinda olustu, 0 = bot kapaliyken
        };

        void releaseAll();

        uint32_t m_attemptTick = 0;
        uint32_t m_session = 0; // her REC ve oynatmada artar

        std::unordered_map<CheckpointObject*, CheckpointInfo> m_checkpoints;
        std::optional<CheckpointInfo> m_loadedCheckpoint;
    };
}
