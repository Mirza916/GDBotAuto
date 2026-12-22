#include "MacroPopup.hpp"
#include "Bot.hpp"
#include "Config.hpp"
#include "MacroStore.hpp"
#include "core/MacroJson.hpp"
#include <Geode/utils/cocos.hpp>
#include <algorithm>
#include <type_traits>

using namespace geode::prelude;

namespace mz {
    static constexpr CCSize kSize { 440.f, 280.f };
    static constexpr CCSize kListSize { 200.f, 196.f };
    static constexpr float kRowHeight = 30.f;
    static constexpr float kStopHeight = 22.f; // calan makronun satirinda Durdur icin eklenen yer
    static constexpr float kRightX = 226.f; // sag sutunun sol kenari

    static void notify(std::string const& text, NotificationIcon icon) {
        Notification::create(text, icon)->show();
    }

    MacroPopup* MacroPopup::create(PauseLayer* pauseLayer) {
        auto popup = new MacroPopup();
        if (popup->init(pauseLayer)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

    bool MacroPopup::init(PauseLayer* pauseLayer) {
        if (!Popup::init(kSize)) return false;
        m_pauseLayer = pauseLayer;
        this->setTitle("MZ Macro Bot");

        this->buildList();
        this->buildControls();
        this->refreshList();
        this->refreshStatus();
        return true;
    }

    void MacroPopup::buildList() {
        auto background = CCScale9Sprite::create("square02b_001.png");
        background->setColor({ 0, 0, 0 });
        background->setOpacity(90);
        background->setContentSize(kListSize);
        background->setAnchorPoint({ 0.f, 0.f });
        background->setPosition({ 16.f, 42.f });
        m_mainLayer->addChild(background);

        // Geode'un ScrollLayer'i anchor'i (0.5, 0.5) yapiyor: konum listenin MERKEZI.
        m_list = ScrollLayer::create(kListSize);
        m_list->setPosition(CCPoint { 16.f, 42.f } + kListSize / 2);
        m_mainLayer->addChild(m_list);

        m_emptyLabel = CCLabelBMFont::create("Makro yok", "bigFont.fnt");
        m_emptyLabel->setScale(0.4f);
        m_emptyLabel->setOpacity(120);
        m_emptyLabel->setPosition({ 16.f + kListSize.width / 2, 42.f + kListSize.height / 2 });
        m_mainLayer->addChild(m_emptyLabel);

        auto folder = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("Dosyalar", "bigFont.fnt", "GJ_button_04.png", 0.8f),
            [](auto) { file::openFolder(store::directory()); }
        );
        folder->setScale(0.55f);
        folder->m_baseScale = 0.55f;
        folder->setPosition({ 16.f + kListSize.width / 2, 24.f });
        m_buttonMenu->addChild(folder);
    }

    void MacroPopup::buildControls() {
        m_status = CCLabelBMFont::create("", "bigFont.fnt");
        m_status->setAnchorPoint({ 0.f, 0.5f });
        m_status->setPosition({ kRightX, 230.f });
        m_mainLayer->addChild(m_status);

        m_info = CCLabelBMFont::create("", "chatFont.fnt");
        m_info->setAnchorPoint({ 0.f, 0.5f });
        m_info->setPosition({ kRightX, 214.f });
        m_mainLayer->addChild(m_info);

        auto addButton = [this](char const* text, char const* texture, CCPoint position, auto callback) {
            auto button = CCMenuItemExt::createSpriteExtra(
                ButtonSprite::create(text, "goldFont.fnt", texture, 0.8f), callback
            );
            button->setScale(0.7f);
            button->m_baseScale = 0.7f;
            button->setPosition(position);
            m_buttonMenu->addChild(button);
            return button;
        };
        // Ayni yerde durur; hangisinin gorunecegine refreshStatus karar verir.
        m_recordButton = addButton("REC", "GJ_button_06.png", { kRightX + 34.f, 188.f }, [this](auto) { this->onRecord(); });
        m_finishButton = addButton("Bitir", "GJ_button_05.png", { kRightX + 34.f, 188.f }, [this](auto) { this->onFinishRecording(); });

        m_nameInput = TextInput::create(130.f, "Makro ismi");
        m_nameInput->setCommonFilter(CommonFilter::Name);
        m_nameInput->setMaxCharCount(48);
        m_nameInput->setScale(0.9f);
        m_nameInput->setPosition({ kRightX + 60.f, 154.f });
        m_nameInput->setString(Bot::get().engine.macro().name);
        m_mainLayer->addChild(m_nameInput);
        addButton("Kaydet", "GJ_button_01.png", { kRightX + 162.f, 154.f }, [this](auto) { this->onSave(); });

        auto& config = Config::get();
        this->addToggle("Speedhack", config.speedhack, { kRightX + 10.f, 124.f });
        this->addNumberInput(config.speed, kMinSpeed, kMaxSpeed, { kRightX + 160.f, 124.f });
        this->addToggle("TPS Bypass", config.tpsBypass, { kRightX + 10.f, 99.f });
        this->addNumberInput(config.tps, kBaseTps, kMaxTps, { kRightX + 160.f, 99.f });
        this->addToggle("Seed", config.seedChanger, { kRightX + 10.f, 74.f });
        this->addNumberInput<uint64_t>(config.seed, 0, kMaxSeed, { kRightX + 160.f, 74.f });
        this->addToggle("Noclip", config.noclip, { kRightX + 10.f, 49.f });
        this->addToggle("Speed ses", config.speedAudio, { kRightX + 106.f, 49.f });
        this->addToggle("Safe Mode", config.safeMode, { kRightX + 10.f, 24.f });
    }

    void MacroPopup::addToggle(char const* text, bool& value, CCPoint position) {
        // value Config singleton'ina ait, popup'tan uzun yasar.
        auto toggle = CCMenuItemExt::createTogglerWithStandardSprites(0.6f, [this, &value](CCMenuItemToggler* item) {
            value = !item->isToggled(); // callback, gorunum degismeden once cagrilir
            Config::get().save();
            this->refreshStatus();
        });
        toggle->toggle(value);
        toggle->setPosition(position);
        m_buttonMenu->addChild(toggle);

        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setAnchorPoint({ 0.f, 0.5f });
        label->setPosition(position + CCPoint { 14.f, 1.f });
        label->limitLabelWidth(84.f, 0.38f, 0.1f);
        m_mainLayer->addChild(label);
    }

    template <class T>
    void MacroPopup::addNumberInput(T& value, T min, T max, CCPoint position) {
        constexpr bool isInteger = std::is_integral_v<T>;
        auto toText = [](T number) {
            if constexpr (isInteger) return fmt::format("{}", number);
            else return fmt::format("{:g}", number);
        };

        auto input = TextInput::create(90.f, toText(min));
        input->setCommonFilter(isInteger ? CommonFilter::Uint : CommonFilter::UFloat);
        input->setNumericMode(true);
        input->setMaxCharCount(isInteger ? 10 : 7);
        input->setScale(0.7f);
        input->setPosition(position);
        input->setString(toText(value));
        // Yazarken aralik disi degeri uygulama ("0." ya da "4" gibi yarim sayilar normal)...
        input->setCallback([this, &value, min, max](std::string const& text) {
            auto number = numFromString<T>(text);
            if (number.isErr()) return;
            T const parsed = number.unwrap();
            if (!(parsed >= min && parsed <= max)) return; // NaN da burada elenir
            value = parsed;
            Config::get().save();
            this->refreshStatus();
        });
        // ...kutudan cikinca gercekten kullanilan degeri goster.
        input->setFocusCallback([input, &value, toText](TextInput::FocusState state) {
            if (state == TextInput::FocusState::Unfocused) input->setString(toText(value));
        });
        m_mainLayer->addChild(input);
    }

    void MacroPopup::refreshList() {
        auto const& engine = Bot::get().engine;
        auto isPlaying = [&](std::string const& name) {
            return engine.playing() && engine.macro().name == safeFileName(name);
        };

        float scroll = m_list->getScrollFromTop();
        auto content = m_list->m_contentLayer;
        content->removeAllChildrenWithCleanup(true);

        auto const names = store::list();
        m_emptyLabel->setVisible(names.empty());

        float total = kRowHeight * names.size();
        if (std::ranges::any_of(names, isPlaying)) total += kStopHeight;
        float const height = std::max(kListSize.height, total);
        content->setContentSize({ kListSize.width, height });

        float top = height;
        for (size_t i = 0; i < names.size(); ++i) {
            auto const& name = names[i];
            bool const macroPlaying = isPlaying(name);
            float const rowHeight = kRowHeight + (macroPlaying ? kStopHeight : 0.f);
            float const lineY = rowHeight - kRowHeight / 2; // isim, play ve silme ayni hizada
            if (macroPlaying) scroll = height - top; // calan makro listede asagidaysa ona kaydir
            top -= rowHeight;

            // Her makro tek bir dugum: icindekiler satira gore konumlanir, ekran disinda kalan satir komple gizlenir.
            auto row = CCNode::create();
            row->setContentSize({ kListSize.width, rowHeight });
            row->setAnchorPoint({ 0.f, 0.f });
            row->setPosition({ 0.f, top });
            content->addChild(row);

            if (macroPlaying || i % 2 == 0) {
                auto color = macroPlaying ? ccColor4B { 60, 200, 60, 60 } : ccColor4B { 0, 0, 0, 50 };
                auto stripe = CCLayerColor::create(color, kListSize.width, rowHeight);
                stripe->ignoreAnchorPointForPosition(false);
                stripe->setAnchorPoint({ 0.f, 0.f });
                stripe->setPosition({ 0.f, 0.f });
                row->addChild(stripe);
            }

            auto label = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
            label->setAnchorPoint({ 0.f, 0.5f });
            label->setPosition({ 8.f, lineY + 1.f });
            label->limitLabelWidth(128.f, 0.4f, 0.1f);
            row->addChild(label);

            auto menu = CCMenu::create();
            menu->ignoreAnchorPointForPosition(false);
            menu->setAnchorPoint({ 0.f, 0.f });
            menu->setContentSize(row->getContentSize());
            menu->setPosition({ 0.f, 0.f });
            row->addChild(menu);

            auto addIcon = [&](char const* frame, float size, float x, auto callback) {
                auto sprite = CCSprite::createWithSpriteFrameName(frame);
                limitNodeSize(sprite, { size, size }, 1.f, 0.1f);
                auto button = CCMenuItemExt::createSpriteExtra(sprite, callback);
                button->setPosition({ x, lineY });
                menu->addChild(button);
            };
            addIcon("GJ_playMusicBtn_001.png", 23.f, 154.f, [this, name](auto) { this->onPlay(name); });
            addIcon("GJ_trashBtn_001.png", 21.f, 182.f, [this, name](auto) { this->onDelete(name); });

            if (macroPlaying) {
                auto sprite = ButtonSprite::create("Durdur", "goldFont.fnt", "GJ_button_06.png", 0.8f);
                limitNodeSize(sprite, { 60.f, 18.f }, 1.f, 0.1f);
                auto button = CCMenuItemExt::createSpriteExtra(sprite, [this](auto) { this->onStopPlaying(); });
                button->setPosition({ 154.f, kStopHeight / 2 + 1.f });
                menu->addChild(button);
            }
        }
        m_list->scrollToFromTop(scroll);
    }

    void MacroPopup::refreshStatus() {
        auto const& engine = Bot::get().engine;
        auto const& macro = engine.macro();

        m_recordButton->setVisible(!engine.recording());
        m_finishButton->setVisible(engine.recording());

        char const* text = "Hazir";
        ccColor3B color { 255, 255, 255 };
        if (engine.recording()) {
            text = "Kayitta";
            color = { 255, 90, 90 };
        }
        else if (engine.playing()) {
            text = "Oynatiliyor";
            color = { 110, 255, 110 };
        }
        m_status->setString(text);
        m_status->setColor(color);
        m_status->limitLabelWidth(190.f, 0.5f, 0.1f);

        auto const info = macro.empty()
            ? std::string("Kayit icin REC'e bas, makro sec veya oynat")
            : fmt::format("{}: {} click, {:.1f} sn, {:g} TPS", macro.name, macro.clicks(), macro.seconds(), macro.tps);
        m_info->setString(info.c_str());
        m_info->limitLabelWidth(196.f, 0.6f, 0.1f);
    }

    void MacroPopup::onRecord() {
        auto layer = PlayLayer::get();
        if (!layer) return;
        Bot::get().stop();
        Bot::get().record(layer);
        this->closeAndRestart();
    }

    void MacroPopup::onStopPlaying() {
        if (!Bot::get().engine.playing()) return;
        Bot::get().stop();
        this->refreshStatus();
        // Basilan buton listeyle birlikte silinecek, o yuzden dokunma islemi bittikten sonra yenile.
        Loader::get()->queueInMainThread([self = Ref(this)] { self->refreshList(); });
    }

    void MacroPopup::onFinishRecording() {
        if (!Bot::get().engine.recording()) return;
        Bot::get().stop();
        if (!Bot::get().engine.macro().empty() && m_nameInput->getString().empty()) {
            m_nameInput->setString(Bot::get().engine.macro().name);
        }
        this->refreshStatus();
    }

    void MacroPopup::onSave() {
        auto& bot = Bot::get();
        if (bot.engine.macro().empty()) return notify("Kaydedilecek makro yok", NotificationIcon::Warning);

        auto const typed = m_nameInput->getString();
        auto const name = safeFileName(typed.empty() ? bot.engine.macro().name : typed);
        if (!store::exists(name)) return this->writeMacro(name);

        createQuickPopup(
            "Makro var", fmt::format("<cy>{}</c> zaten var. Ustune yazilsin mi?", name), "Hayir", "Evet",
            [self = Ref(this), name](auto, bool yes) {
                if (yes) self->writeMacro(name);
            }
        );
    }

    void MacroPopup::writeMacro(std::string const& name) {
        auto& bot = Bot::get();
        bot.stop(); // kaydetmek kaydi bitirir
        bot.engine.macro().name = name;
        if (auto res = store::save(bot.engine.macro()); res.isErr()) {
            log::error("Makro kaydedilemedi: {}", res.unwrapErr());
            notify("Makro kaydedilemedi", NotificationIcon::Error);
        }
        else {
            notify(fmt::format("Kaydedildi: {}", name), NotificationIcon::Success);
        }
        this->refreshList();
        this->refreshStatus();
    }

    void MacroPopup::onPlay(std::string const& name) {
        auto layer = PlayLayer::get();
        if (!layer) return;

        auto macro = store::load(name);
        if (macro.isErr()) {
            log::error("{} acilamadi: {}", name, macro.unwrapErr());
            return notify(fmt::format("Makro acilamadi: {}", macro.unwrapErr()), NotificationIcon::Error);
        }
        if (macro.unwrap().levelID != layer->m_level->m_levelID.value()) {
            notify(fmt::format("Dikkat: makro '{}' icin", macro.unwrap().levelName), NotificationIcon::Warning);
        }
        Bot::get().stop();
        Bot::get().play(std::move(macro).unwrap());
        this->closeAndRestart();
    }

    void MacroPopup::onDelete(std::string const& name) {
        createQuickPopup(
            "Makroyu sil", fmt::format("<cr>{}</c> silinsin mi?", name), "Hayir", "Sil",
            [self = Ref(this), name](auto, bool yes) {
                if (!yes) return;
                if (auto res = store::remove(name); res.isErr()) {
                    notify(res.unwrapErr(), NotificationIcon::Error);
                }
                else if (Bot::get().macroDeleted(name)) {
                    notify("Makro silindi, oynatma durdu", NotificationIcon::Info);
                }
                self->refreshList();
                self->refreshStatus();
            }
        );
    }

    void MacroPopup::closeAndRestart() {
        Ref<PauseLayer> pauseLayer = m_pauseLayer;
        this->onClose(nullptr); // bundan sonra this kullanilmaz

        auto layer = PlayLayer::get();
        if (!layer || !pauseLayer) return;
        // Deneme bastan (StartPos varsa oradan) baslar; practice ve platformer'da checkpoint'ten degil.
        if (layer->m_isPracticeMode || layer->m_isPlatformer) pauseLayer->onRestartFull(nullptr);
        else pauseLayer->onRestart(nullptr);
    }
}
