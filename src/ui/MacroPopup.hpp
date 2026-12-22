#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <string>

namespace mz {
    // Pause menusunden acilan ekran: solda kayitli makrolar, sagda kayit ve hile ayarlari.
    class MacroPopup : public geode::Popup {
    public:
        static MacroPopup* create(PauseLayer* pauseLayer);

    protected:
        bool init(PauseLayer* pauseLayer);

        void buildList();
        void buildControls();
        void refreshList();
        void refreshStatus();

        void onRecord();
        void onStopPlaying();
        void onFinishRecording();
        void onSave();
        void onPlay(std::string const& name);
        void onDelete(std::string const& name);

        void writeMacro(std::string const& name);
        // Popup'i kapatip bolumu bastan baslatir.
        void closeAndRestart();

        void addToggle(char const* text, bool& value, cocos2d::CCPoint position);
        template <class T>
        void addNumberInput(T& value, T min, T max, cocos2d::CCPoint position);

        geode::Ref<PauseLayer> m_pauseLayer;
        geode::ScrollLayer* m_list = nullptr;
        geode::TextInput* m_nameInput = nullptr;
        cocos2d::CCLabelBMFont* m_status = nullptr;
        CCMenuItemSpriteExtra* m_recordButton = nullptr;
        CCMenuItemSpriteExtra* m_finishButton = nullptr;
        cocos2d::CCLabelBMFont* m_info = nullptr;
        cocos2d::CCLabelBMFont* m_emptyLabel = nullptr;
    };
}
