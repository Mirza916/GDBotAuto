#include "ui/MacroPopup.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

class $modify(MZPauseLayer, PauseLayer) {
    static void onModify(auto& self) {
        // node-ids kuruluysa menu isimleri hazir olduktan sonra calis.
        (void)self.setHookPriorityAfterPost("PauseLayer::customSetup", "geode.node-ids");
    }

    void customSetup() {
        PauseLayer::customSetup();

        auto button = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("Makro", "goldFont.fnt", "GJ_button_01.png", 0.8f),
            [this](auto) {
                if (auto popup = mz::MacroPopup::create(this)) popup->show();
            }
        );
        button->setID("macro-button"_spr);
        button->setScale(0.65f);
        button->m_baseScale = 0.65f;

        if (auto menu = typeinfo_cast<CCMenu*>(this->getChildByID("left-button-menu"))) {
            menu->addChild(button);
            menu->updateLayout();
            return;
        }
        // node-ids yoksa kendi menumuz, ekranin sol ortasi.
        auto menu = CCMenu::create();
        menu->setPosition({ 38.f, CCDirector::get()->getWinSize().height / 2 });
        menu->setID("macro-menu"_spr);
        menu->addChild(button);
        this->addChild(menu, 10);
    }
};
