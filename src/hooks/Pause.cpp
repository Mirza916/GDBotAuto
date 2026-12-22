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

        auto sprite = ButtonSprite::create("FPS Visuals", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        limitNodeWidth(sprite, 64.f, 0.65f, 0.1f); // yan sutuna sigsin
        auto button = CCMenuItemExt::createSpriteExtra(sprite, [this](auto) {
            if (auto popup = mz::MacroPopup::create(this)) popup->show();
        });
        button->setID("macro-button"_spr);

        if (auto menu = typeinfo_cast<CCMenu*>(this->getChildByID("left-button-menu"))) {
            menu->addChild(button);
            menu->updateLayout();
            return;
        }
        // node-ids yoksa kendi menumuz, ekranin sol ortasi.
        auto menu = CCMenu::create();
        menu->ignoreAnchorPointForPosition(false);
        menu->setAnchorPoint({ 0.5f, 0.5f });
        menu->setContentSize({ 64.f, 30.f });
        menu->setPosition({ 38.f, CCDirector::get()->getWinSize().height / 2 });
        menu->setID("macro-menu"_spr);
        button->setPosition(menu->getContentSize() / 2);
        menu->addChild(button);
        this->addChild(menu, 10);
    }
};
