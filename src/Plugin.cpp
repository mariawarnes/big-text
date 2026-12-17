#include <RE/Skyrim.h>
#include <RE/S/SendHUDMessage.h>
#include <SKSE/SKSE.h>
#include <Windows.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <array>
#include <mutex>
#include <vector>
#include "Scale.h"
#include "AreaSizes.h"
#include "PersistSize.h"
#include "FontResize.h"
#include "CrashCapture.h"
#include "WidgetLayout.h"
#include "MapTraversal.h"
#include "MenuLayouts.h"
#include "NotificationLayout.h"
#include "CharacterLayout.h"
#include "CenteredListLayout.h"
#include "BookPages.h"
#include "BookRepagination.h"
#include "QuestPanel.h"
#include "QuestScroll.h"
#include "Subtitles.h"
#include "Runtime.h"
#include "SkyUIAdapter.h"

namespace {
struct Settings {
    bool enabled = true;
    bool repaginateBooks = true;
    bool scaleMainMenu = true;
    double scale = 1.25, step = 0.1;
    double subtitles = 1.0;
    bigtext::AreaSizes textSizes{};
    std::array<double, 9> menus{1,1,1,1,1,1,1,1,1};
    std::array<unsigned, 4> keys{64,65,66,68};
};
Settings settings;
std::mutex settingsMutex;
const std::filesystem::path ini = std::filesystem::absolute("Data/SKSE/Plugins/BigText.ini");
constexpr std::array<const char*, 9> menuNames{"HUD", "Dialogue", "Inventory", "Magic", "Barter", "Container", "Journal", "Book", "Other"};

double ReadNumber(const char* section, const char* key, double fallback, double low, double high)
{
    char buffer[128]{};
    GetPrivateProfileStringA(section, key, "", buffer, sizeof(buffer), ini.string().c_str());
    return bigtext::ParseNumber(buffer, fallback, low, high);
}
void Reload()
{
    Settings next;
    next.enabled = ReadNumber("General", "Enabled", 1, 0, 1) != 0;
    next.scale = ReadNumber("General", "Scale", 1.25, 1, 2.5);
    next.repaginateBooks = ReadNumber("General", "RepaginateBooks", 1, 0, 1) != 0;
    next.scaleMainMenu = ReadNumber("General", "ScaleMainMenu", 1, 0, 1) != 0;
    next.step = ReadNumber("General", "Step", .1, .05, .5);
    next.subtitles = ReadNumber("Menus", "Subtitles", 1, 0, 2.5);
    for (std::size_t i = 0; i < menuNames.size(); ++i)
        next.menus[i] = ReadNumber("Menus", menuNames[i], 1, 0, 2.5);
    for (std::size_t i = 0; i < bigtext::AreaNames.size(); ++i)
        next.textSizes[i] = ReadNumber("TextSizes", bigtext::AreaNames[i], 0, 0, 250);
    constexpr std::array names{"Smaller", "Larger", "Toggle", "Reload"};
    for (std::size_t i = 0; i < names.size(); ++i)
        next.keys[i] = static_cast<unsigned>(ReadNumber("Keys", names[i], next.keys[i], 0, 255));
    std::lock_guard lock(settingsMutex);
    settings = next;
    SKSE::log::info("Settings loaded: scale={}, enabled={}", next.scale, next.enabled);
}
Settings Snapshot() { std::lock_guard lock(settingsMutex); return settings; }

double ScaleFor(const Settings& config, bigtext::TextArea area)
{
    const auto index = bigtext::AreaIndex(area);
    const double legacy = area == bigtext::TextArea::Subtitles ? config.subtitles : config.menus[(std::min)(index, 8u)];
    return bigtext::AreaScale(config.enabled, config.scale, legacy, config.textSizes[index]);
}

// Each movie owns its frame callback and handler. No movie/field references survive
// its destruction. Field-local metadata preserves rich text and original sizes.
class ResizeTimer final : public RE::GFxFunctionHandler {
public:
    void Call(Params& args) override
    {
        RE::GFxValue root, url;
        if (!args.movie->GetVariable(&root, "_root") || !root.IsDisplayObject()) return;
        root.GetMember("_url", &url);
        if (!loggedMovie_) {
            SKSE::log::info("16ms resizing timer active: {}", url.IsString() ? url.GetString() : "unnamed movie");
            loggedMovie_ = true;
        }
        const auto config = Snapshot();
        const auto menu = bigtext::MovieArea(url.IsString() ? url.GetString() : "");
        // ScaleMainMenu=0: the start/title menu is never read or modified.
        if (menu == bigtext::TextArea::MainMenu && !config.scaleMainMenu) return;
        const auto factor = ScaleFor(config, menu);
        const auto subtitleFactor = ScaleFor(config, bigtext::TextArea::Subtitles);
        const double skyUIFactor = config.textSizes[bigtext::AreaIndex(bigtext::TextArea::SkyUI)] > 0 ?
            ScaleFor(config, bigtext::TextArea::SkyUI) : 0;
        if (menu == bigtext::TextArea::MessageBoxes) {
            bigtext::ResizeMessageBox(args.movie, factor);
            return; // Never enumerate transient dialog members.
        }
        if (menu == bigtext::TextArea::Map) {
            bigtext::VisitMapText<RE::GFxValue>(*args.movie,
                [&](RE::GFxValue& field) { Resize(field, args.movie, factor); },
                [&](RE::GFxValue& bottom) { bigtext::ResizeMapFooter(bottom, args.movie, factor); });
            return;
        }
        std::vector<RE::GFxValue> visited;
        visited.reserve(256);
        Walk(root, args.movie, factor, subtitleFactor, skyUIFactor, 0, visited);
    }
private:
    bool loggedMovie_ = false;
    static void Resize(RE::GFxValue& field, RE::GFxMovie* movie, double factor)
    {
        RE::GFxValue text, type;
        // TextField-only duck typing; input fields retain their original geometry.
        if (!field.GetMember("text", &text) || !text.IsString() || !field.HasMember("getTextFormat")) return;
        if (!field.GetMember("type", &type) || !type.IsString() || std::string_view(type.GetString()) != "dynamic") return;
        RE::GFxValue url, wrap;
        if (movie->GetVariable(&url, "_root._url") && url.IsString()) {
            std::string path = url.GetString();
            std::transform(path.begin(), path.end(), path.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (path.find("map") != std::string::npos &&
                (!field.GetMember("wordWrap", &wrap) || !wrap.IsBool() || !wrap.GetBool()))
                field.SetMember("__bigTextExpandable", RE::GFxValue(true));
        }
        RE::GFxValue state;
        if (!field.GetMember("__bigTextFontState", &state) || !state.IsObject()) {
            if (factor == 1.0) return;
            movie->CreateObject(&state);
            if (!field.SetMember("__bigTextFontState", state)) return;
        }
        const bool applied = bigtext::ResizeTextFonts(field, state, movie, factor);
        RE::GFxValue logged, format, size, length;
        if ((!state.GetMember("diagnosedFactor", &logged) || !logged.IsNumber() || logged.GetNumber() != factor) &&
            field.GetMember("length", &length) && length.IsNumber() && length.GetNumber() > 0) {
            const RE::GFxValue range[]{RE::GFxValue(0), RE::GFxValue(1)};
            field.Invoke("getTextFormat", &format, range, 2);
            if (format.IsObject()) format.GetMember("size", &size);
            SKSE::log::info("TextFormat resize: applied={}, requested={}, firstGlyphSize={}",
                applied, factor, size.IsNumber() ? size.GetNumber() : -1.0);
            state.SetMember("diagnosedFactor", RE::GFxValue(factor));
        }
    }
    static void Walk(RE::GFxValue node, RE::GFxMovie* movie, double factor, double subtitleFactor, double skyUIFactor, unsigned depth, std::vector<RE::GFxValue>& visited)
    {
        if (depth > 32 || visited.size() >= 4096 || !node.IsDisplayObject()) return;
        if (std::find(visited.begin(), visited.end(), node) != visited.end()) return;
        visited.push_back(node);
        if (skyUIFactor > 0 && bigtext::IsSkyUIMenu(node)) factor = skyUIFactor;
        bigtext::PrepareDialogueList(node, movie, factor, visited);

        if (bigtext::IsBookMenu(node)) {
            if (Snapshot().repaginateBooks) bigtext::PrepareBook(node, movie, factor);
            else bigtext::VisitBookPages(node, [&](const RE::GFxValue& page) {
                Walk(page, movie, factor, subtitleFactor, skyUIFactor, depth + 1, visited);
            });
            return;
        }
        if (bigtext::PrepareNotification(node, movie, factor, visited)) return;
        if (bigtext::PrepareCharacterMenu(node, movie, factor, visited)) return;
        if (bigtext::PrepareMainMenu(node, movie, factor, visited)) return;
        bigtext::PrepareScrollingPanels(node, movie, factor, visited);
        if (bigtext::ResizeCenteredList(node, movie, factor, visited)) return;
        bigtext::ResizeWidgets(node, movie, factor, visited);
        if (bigtext::ResizeSkyUIList(node, movie, skyUIFactor > 0 ? skyUIFactor : factor)) return;
        const bool journal = bigtext::PrepareQuestPanel(node, movie, factor);
        // Visit subtitle targets before general children. The shared visited set
        // prevents their aliases from receiving the HUD/dialogue scale afterwards.
        bigtext::ForEachSubtitle(node, [&](const RE::GFxValue& subtitle) {
            Walk(subtitle, movie, subtitleFactor, subtitleFactor, skyUIFactor, depth + 1, visited);
        });
        Resize(node, movie, factor);
        // Collect first, then mutate children outside the enumeration callback.
        std::vector<RE::GFxValue> children;
        node.VisitMembers([&](const char* name, const RE::GFxValue& value) {
            const std::string_view key(name ? name : "");
            if (value.IsDisplayObject() && !key.starts_with("__bigText") && key != "_parent" && key != "_root" && key != "_level0" && children.size() < 4096)
                children.push_back(value);
        });
        for (auto& child : children) Walk(child, movie, factor, subtitleFactor, skyUIFactor, depth + 1, visited);
        if (journal) bigtext::FinishQuestPanel(node, movie, factor);
    }
};

bool RegisterMovie(RE::GFxMovieView* movie, RE::GFxValue*)
{
    movie->SetVariable("_global.gfxExtensions", RE::GFxValue(true));
    RE::GFxValue callback, root, url, result;
    auto* handler = new ResizeTimer();
    movie->CreateFunction(&callback, handler);
    handler->Release(); // CreateFunction holds the ActionScript reference.
    // Do not inject a display-list clip into transient movies. Keep the fast
    // refresh without participating in their frame-handler teardown.
    const std::array args{callback, RE::GFxValue(16)};
    if (!movie->Invoke("_global.setInterval", &result, args.data(), 2) || !result.IsNumber())
        SKSE::log::error("Could not install 16ms resizing timer");
    return true;
}

class Input final : public RE::BSTEventSink<RE::InputEvent*> {
public:
    RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* events, RE::BSTEventSource<RE::InputEvent*>*) override
    {
        if (!events) return RE::BSEventNotifyControl::kContinue;
        for (auto* event = *events; event; event = event->next) {
            auto* button = event->AsButtonEvent();
            if (!button || !button->IsDown()) continue;
            if (button->GetDevice() == RE::INPUT_DEVICE::kMouse) {
                const auto code = button->GetIDCode();
                if (const double delta = bigtext::QuestWheelDelta(code); delta != 0) {
                    SKSE::GetTaskInterface()->AddUITask([delta] {
                        auto* ui = RE::UI::GetSingleton();
                        if (!ui) return;
                        auto movie = ui->GetMovieView(RE::JournalMenu::MENU_NAME);
                        if (!movie) return;
                        RE::GFxValue owner;
                        if (movie->GetVariable(&owner, "_root.__bigTextQuestOwner") && owner.IsDisplayObject()) {
                            const RE::GFxValue amount(delta);
                            owner.Invoke("__bigTextWheel", nullptr, &amount, 1);
                        }
                    });
                }
                continue;
            }
            if (button->GetDevice() != RE::INPUT_DEVICE::kKeyboard) continue;
            const auto key = button->GetIDCode();
            if (key == 0) continue;
            auto config = Snapshot();
            if (key == config.keys[3]) { Reload(); RE::SendHUDMessage::ShowHUDMessage("Big Text: settings reloaded"); continue; }
            if (key != config.keys[0] && key != config.keys[1] && key != config.keys[2]) continue;
            if (key == config.keys[2]) config.enabled = !config.enabled;
            else bigtext::AdjustScale(config.enabled, config.scale, config.step, key == config.keys[1]);
            { std::lock_guard lock(settingsMutex); settings = config; }
            if (!bigtext::PersistSize(ini, config.enabled, config.scale)) {
                SKSE::log::error("Could not save text size to {}", ini.string());
                RE::SendHUDMessage::ShowHUDMessage("Big Text: could not save text size");
            }
            const auto message = config.enabled ? std::format("Big Text: {:.0f}%", config.scale * 100) : "Big Text: original text size";
            RE::SendHUDMessage::ShowHUDMessage(message.c_str());
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};
Input input;
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    const auto version = skse->RuntimeVersion();
    if (skse->IsEditor()) return false;
    if (!bigtext::SupportedRuntime({version[0], version[1], version[2], version[3]})) {
        const auto message = std::format("Big Text 1.0.0 does not support runtime {}. Targets: 1.5.97, 1.6.x, 1.7.99 and 1.7.104.", version.string());
        MessageBoxA(nullptr, message.c_str(), "Big Text: unsupported runtime", MB_OK | MB_ICONERROR);
        return false;
    }
    SKSE::Init(skse);
    if (auto directory = SKSE::log::log_directory()) {
        auto logger = std::make_shared<spdlog::logger>("BigText", std::make_shared<spdlog::sinks::basic_file_sink_mt>((*directory / "BigText.log").string(), true));
        spdlog::set_default_logger(std::move(logger));
        spdlog::flush_on(spdlog::level::info);
#if BIGTEXT_ENABLE_CRASH_CAPTURE
        SKSE::log::info("Diagnostic access-violation capture installed={}", bigtext::InstallCrashCapture(*directory));
#else
        SKSE::log::info("Development crash-dump capture disabled");
#endif
    }
    Reload();
    SKSE::log::info("Big Text 1.0.0 loading on runtime {}", version.string());
    if (!SKSE::GetScaleformInterface()->Register(RegisterMovie, "BigText")) return false;
    const bool registered = SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message* message) {
        if (message->type == SKSE::MessagingInterface::kInputLoaded)
            if (auto* manager = RE::BSInputDeviceManager::GetSingleton()) manager->AddEventSink(&input);
    });
    SKSE::log::info("Initialization {}", registered ? "completed" : "failed: messaging registration");
    return registered;
}





















