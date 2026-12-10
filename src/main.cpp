#include "PCH.h"
#include "LockCodec.h"
#include "SKSEMenuFramework.h"

namespace KS {
// base = inventory object, owner + unique = the engine's persistent instance tag.
std::mutex stateMutex;
std::set<Key> locks;
std::atomic<int> hotkey{37}; // K, DirectInput scan code
std::atomic<bool> protectDrop{true}, protectSale{true}, protectStore{true}, showIcons{true};
constexpr auto configPath = L"Data\\SKSE\\Plugins\\KeepsakesNG.ini";
constexpr std::uint32_t serialID = 0x4B534E47, recordID = 0x4C4F434B;

void SaveConfig() {
    auto write = [](const wchar_t* key, int value) {
        auto text = std::to_wstring(value);
        WritePrivateProfileStringW(L"Settings", key, text.c_str(), configPath);
    };
    write(L"ToggleKey", hotkey); write(L"ProtectDrop", protectDrop);
    write(L"ProtectSale", protectSale); write(L"ProtectStore", protectStore);
    write(L"ShowIcons", showIcons);
}
void LoadConfig() {
    hotkey = std::clamp<int>(GetPrivateProfileIntW(L"Settings", L"ToggleKey", 37, configPath), 1, 255);
    protectDrop = GetPrivateProfileIntW(L"Settings", L"ProtectDrop", 1, configPath) != 0;
    protectSale = GetPrivateProfileIntW(L"Settings", L"ProtectSale", 1, configPath) != 0;
    protectStore = GetPrivateProfileIntW(L"Settings", L"ProtectStore", 1, configPath) != 0;
    showIcons = GetPrivateProfileIntW(L"Settings", L"ShowIcons", 1, configPath) != 0;
}
std::optional<Key> GetKey(RE::TESBoundObject* base, RE::ExtraDataList* extra) {
    if (!base || !extra) return {};
    auto* id = extra->GetByType<RE::ExtraUniqueID>();
    if (!id || !id->uniqueID) return {};
    return Key{base->GetFormID(), id->baseID, id->uniqueID};
}
bool IsLocked(RE::TESBoundObject* base, RE::ExtraDataList* extra) {
    auto key = GetKey(base, extra);
    if (!key) return false;
    std::scoped_lock guard(stateMutex);
    return locks.contains(*key);
}
bool IsLocked(RE::InventoryEntryData* entry) {
    if (!entry || !entry->extraLists) return false;
    for (auto* extra : *entry->extraLists)
        if (IsLocked(entry->object, extra)) return true;
    return false;
}
void Notify(const char* message) {
    SKSE::GetTaskInterface()->AddTask([text = std::string(message)] {
        RE::SendHUDMessage::ShowHUDMessage(text.c_str());
    });
}

struct MenuContext {
    RE::GPtr<RE::IMenu> menu;
    RE::ItemList* list{};
    bool playerSide{};
};
RE::ItemList::Item* SelectedItem(RE::ItemList* list) {
    if (!list || list->updatePending) return nullptr;
    // SkyUI's selectedIndex is a filtered/sorted display index. itemIndex is
    // the native inventory index; using selectedIndex can lock the wrong sword.
    RE::GFxValue selected, index, form;
    if (!list->root.GetMember("selectedEntry", &selected) || !selected.IsObject() ||
        !selected.GetMember("itemIndex", &index) || !index.IsNumber()) return nullptr;
    auto value = index.GetNumber();
    if (value < 0 || value >= list->items.size() || std::floor(value) != value) return nullptr;
    auto* item = list->items[static_cast<std::uint32_t>(value)];
    if (!item || !item->data.objDesc || !item->data.objDesc->object) return nullptr;
    if (selected.GetMember("formId", &form) && form.IsNumber() &&
        static_cast<RE::FormID>(form.GetNumber()) != item->data.objDesc->object->GetFormID()) return nullptr;
    return item;
}
MenuContext GetContext(RE::GFxMovieView* movie = nullptr) {
    auto* ui = RE::UI::GetSingleton();
    if (!ui || ui->IsMenuOpen(RE::Console::MENU_NAME)) return {};
    if (auto m = ui->GetMenu<RE::InventoryMenu>(); m && (!movie || m->uiMovie.get() == movie))
        return {m, m->GetRuntimeData().itemList, true};
    if (auto m = ui->GetMenu<RE::BarterMenu>(); m && (!movie || m->uiMovie.get() == movie))
        return {m, m->GetRuntimeData().itemList, !m->IsViewingVendorItems()};
    if (auto m = ui->GetMenu<RE::ContainerMenu>(); m && (!movie || m->uiMovie.get() == movie)) {
        RE::GFxValue viewing;
        bool player = m->uiMovie && m->uiMovie->Invoke("_root.Menu_mc.isViewingContainer", &viewing, nullptr, 0)
            && viewing.IsBool() && !viewing.GetBool();
        return {m, m->GetRuntimeData().itemList, player};
    }
    return {};
}

// Resolve a UI-selected extra-list back to the engine-owned inventory before mutation.
// Never retain a raw UI entry or extra-list pointer across a queued task.
struct Selection { RE::FormID base{}; std::optional<Key> key; std::uintptr_t extraAddress{}; };
std::optional<Selection> ReadSelection() {
    auto ctx = GetContext();
    if (!ctx.menu || !ctx.list || !ctx.playerSide) return {};
    auto* item = SelectedItem(ctx.list);
    auto* entry = item ? item->data.objDesc : nullptr;
    if (!entry || !entry->object) return {};
    RE::ExtraDataList* chosen = nullptr;
    if (entry->extraLists) {
        for (auto* extra : *entry->extraLists) {
            if (extra && !chosen) chosen = extra;
            if (IsLocked(entry->object, extra)) { chosen = extra; break; }
        }
    }
    return Selection{entry->object->GetFormID(), GetKey(entry->object, chosen), reinterpret_cast<std::uintptr_t>(chosen)};
}

void RefreshMenus(std::optional<Key> newlyLocked = {}) {
    SKSE::GetTaskInterface()->AddUITask([newlyLocked] {
        auto ctx = GetContext();
        if (!ctx.list) return;
        ctx.list->Update();
        // Some inventory replacements may merge uniquely-tagged instances.
        // Refuse that lock rather than treating every copy in a merged row as protected.
        if (newlyLocked) for (auto* item : ctx.list->items) {
            auto* entry = item ? item->data.objDesc : nullptr;
            if (!entry || !entry->extraLists) continue;
            bool contains = false;
            for (auto* extra : *entry->extraLists)
                if (GetKey(entry->object, extra) == newlyLocked) contains = true;
            if (contains && item->data.GetCount() > 1) {
                { std::scoped_lock guard(stateMutex); locks.erase(*newlyLocked); }
                SKSE::log::error("Menu merged locked instance {:08X}:{:04X} with other copies; lock cancelled", newlyLocked->base, newlyLocked->unique);
                Notify("Item Lock: this menu merged the copies; lock cancelled.");
                break;
            }
        }
    });
}

void Toggle(Selection selection) {
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* base = RE::TESForm::LookupByID<RE::TESBoundObject>(selection.base);
    if (!player || !base) return;
    // Match the original's exclusions. Consuming a protected stack needs separate semantics.
    if (base->Is(RE::FormType::AlchemyItem, RE::FormType::Ingredient) || base->GetFormID() == 0xF) {
        Notify("Item Lock: gold and consumables cannot be locked."); return;
    }
    auto* changes = player->GetInventoryChanges();
    if (!changes) return;
    RE::InventoryEntryData* entry = nullptr;
    if (changes->entryList) for (auto* e : *changes->entryList)
        if (e && e->object == base) { entry = e; break; }
    RE::ExtraDataList* extra = nullptr;
    if (entry && entry->extraLists) for (auto* x : *entry->extraLists) {
        if (!x) continue;
        if ((selection.key && GetKey(base, x) == selection.key) ||
            (!selection.key && reinterpret_cast<std::uintptr_t>(x) == selection.extraAddress)) { extra = x; break; }
    }
    if ((selection.key || selection.extraAddress) && !extra) {
        Notify("Item Lock: selection changed; select the item again."); return;
    }
    if (IsLocked(base, extra)) {
        auto key = GetKey(base, extra);
        { std::scoped_lock guard(stateMutex); locks.erase(*key); }
        Notify("Item Lock: item unlocked."); RefreshMenus(); return;
    }
    if (player->GetItemCount(base) <= 0) return;
    // Split ONE instance out of a stack, preserving its enchantment, tempering,
    // ownership, custom name and other extra data through the engine's deep copy.
    if (extra && extra->GetCount() > 1) {
        const auto count = extra->GetCount();
        RE::InventoryEntryData source(base, 1), copy;
        source.AddExtraList(extra);
        copy.DeepCopy(source);
        auto* cloned = copy.extraLists ? copy.extraLists->front() : nullptr;
        if (!cloned || cloned == extra) { Notify("Item Lock: unable to split this stack."); return; }
        cloned->SetCount(1);
        cloned->RemoveByType(RE::ExtraDataType::kUniqueID);
        cloned->RemoveByType(RE::ExtraDataType::kWorn);
        cloned->RemoveByType(RE::ExtraDataType::kWornLeft);
        extra->SetCount(static_cast<std::uint16_t>(count - 1));
        entry->AddExtraList(cloned);
        extra = cloned;
    } else if (!extra) {
        extra = new RE::ExtraDataList();
        if (!entry) { entry = new RE::InventoryEntryData(base, 0); changes->AddEntryData(entry); }
        entry->AddExtraList(extra);
    }
    if (!GetKey(base, extra)) {
        std::uint16_t unique = changes->GetNextUniqueID();
        if (!unique) unique = changes->GetNextUniqueID();
        if (!unique) { Notify("Item Lock: unable to allocate item identity."); return; }
        extra->Add(new RE::ExtraUniqueID(player->GetFormID(), unique));
    }
    auto key = GetKey(base, extra);
    if (!key) return;
    { std::scoped_lock guard(stateMutex); locks.insert(*key); }
    SKSE::log::info("Locked instance {:08X}:{:08X}:{:04X}, extra count {}", key->base, key->owner, key->unique, extra->GetCount());
    changes->changed = true;
    player->AddChange(RE::TESObjectREFR::ChangeFlags::kInventory);
    Notify("Item Lock: one item locked.");
    RefreshMenus(key);
}

class Input final : public RE::BSTEventSink<RE::InputEvent*> {
public:
    RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* events, RE::BSTEventSource<RE::InputEvent*>*) override {
        if (!events) return RE::BSEventNotifyControl::kContinue;
        if (auto* controls = RE::ControlMap::GetSingleton(); controls && controls->GetRuntimeData().textEntryCount > 0)
            return RE::BSEventNotifyControl::kContinue;
        for (auto* event = *events; event; event = event->next) {
            auto* button = event->AsButtonEvent();
            if (!button || button->GetDevice() != RE::INPUT_DEVICE::kKeyboard || !button->IsDown() ||
                button->GetIDCode() != static_cast<std::uint32_t>(hotkey.load())) continue;
            if (GetMenuFrameworkModule() && SKSEMenuFramework::IsAnyBlockingWindowOpened()) continue;
            if (auto selection = ReadSelection())
                SKSE::GetTaskInterface()->AddTask([selected = *selection] { Toggle(selected); });
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};
Input input;

// Intercept the menu transaction BEFORE the engine removes an item or exchanges gold.
// Inventory equip/use callbacks are deliberately left alone.
struct DelegateHook {
    static inline REL::Relocation<decltype(&RE::FxDelegate::Callback)> original;
    static void Callback(RE::FxDelegate* self, RE::GFxMovieView* movie, const char* method,
        const RE::GFxValue* args, std::uint32_t count) {
        auto ctx = GetContext(movie);
        bool action = false;
        if (ctx.menu && ctx.playerSide && method) {
            auto* ui = RE::UI::GetSingleton();
            if (ui->GetMenu<RE::InventoryMenu>().get() == ctx.menu.get())
                action = protectDrop && std::string_view(method) == "ItemDrop";
            else if (ui->GetMenu<RE::BarterMenu>().get() == ctx.menu.get())
                action = protectSale && std::string_view(method) == "ItemSelect";
            else action = protectStore && std::string_view(method) == "ItemTransfer";
        }
        if (action && ctx.list) {
            auto* item = SelectedItem(ctx.list);
            if (item && IsLocked(item->data.objDesc)) {
                Notify("Item Lock: unlock this item first."); return;
            }
        }
        original(self, movie, method, args, count);
    }
    static void Install() {
        REL::Relocation<std::uintptr_t> table{RE::FxDelegate::VTABLE[0]};
        original = table.write_vfunc(1, Callback);
    }
};

// Draw a small padlock on each SkyUI row using the existing movie's drawing API.
// No inventorymenu.swf replacement: Vel'dun UI keeps ownership of its layout.
void DrawLock(RE::GFxValue& row, bool locked) {
    RE::GFxValue icon;
    if (!row.GetMember("keepsakesLock_mc", &icon) || !icon.IsDisplayObject()) {
        if (!locked) return;
        RE::GFxValue depth;
        if (!row.Invoke("getNextHighestDepth", &depth) || !depth.IsNumber()) return;
        std::array<RE::GFxValue, 2> args{RE::GFxValue("keepsakesLock_mc"), depth};
        if (!row.Invoke("createEmptyMovieClip", &icon, args) || !icon.IsDisplayObject()) return;
        auto call = [&](const char* name, std::initializer_list<RE::GFxValue> values) {
            icon.Invoke(name, nullptr, values.begin(), static_cast<RE::UPInt>(values.size()));
        };
        call("lineStyle", {RE::GFxValue(1.5), RE::GFxValue(0xE7BD60), RE::GFxValue(100)});
        call("moveTo", {RE::GFxValue(3), RE::GFxValue(6)});
        call("lineTo", {RE::GFxValue(3), RE::GFxValue(3)});
        call("curveTo", {RE::GFxValue(3), RE::GFxValue(-1), RE::GFxValue(7), RE::GFxValue(-1)});
        call("curveTo", {RE::GFxValue(11), RE::GFxValue(-1), RE::GFxValue(11), RE::GFxValue(3)});
        call("lineTo", {RE::GFxValue(11), RE::GFxValue(6)});
        call("beginFill", {RE::GFxValue(0xE7BD60), RE::GFxValue(100)});
        call("moveTo", {RE::GFxValue(1), RE::GFxValue(6)});
        call("lineTo", {RE::GFxValue(13), RE::GFxValue(6)});
        call("lineTo", {RE::GFxValue(13), RE::GFxValue(14)});
        call("lineTo", {RE::GFxValue(1), RE::GFxValue(14)});
        call("lineTo", {RE::GFxValue(1), RE::GFxValue(6)});
        call("endFill", {});
    }
    RE::GFxValue name, x, width, height;
    double position = 2.0, y = 3.0;
    if (row.GetMember("textField0", &name) && name.IsObject() &&
        name.GetMember("_x", &x) && x.IsNumber() && name.GetMember("_width", &width) && width.IsNumber())
        position = x.GetNumber() + width.GetNumber() + 5.0;
    // Follow the existing badge cluster. Hidden badges are ignored by their
    // current frame (SkyUI uses a 'hide' frame rather than _visible = false).
    for (auto badgeName : {"bestIcon", "favoriteIcon", "poisonIcon", "stolenIcon", "enchIcon", "readIcon"}) {
        RE::GFxValue badge, frame;
        if (!row.GetMember(badgeName, &badge) || !badge.IsObject() ||
            !badge.GetMember("_currentframe", &frame) || !frame.IsNumber() || frame.GetNumber() <= 1) continue;
        if (badge.GetMember("_x", &x) && x.IsNumber() && badge.GetMember("_width", &width) && width.IsNumber())
            position = std::max(position, x.GetNumber() + width.GetNumber() + 4.0);
    }
    icon.SetMember("_x", RE::GFxValue(position));
    icon.SetMember("_y", RE::GFxValue(y));
    icon.SetMember("_visible", RE::GFxValue(locked));
}
void UpdateIcons(RE::IMenu* menu) {
    auto ctx = GetContext(menu->uiMovie.get());
    if (!ctx.list || ctx.list->updatePending) return;
    RE::GFxValue manager, pool;
    if (!ctx.list->root.GetMember("_entryClipManager", &manager) || !manager.IsObject() ||
        !manager.GetMember("_clipPool", &pool) || !pool.IsArray()) return;
    for (std::uint32_t i = 0; i < std::min<std::uint32_t>(pool.GetArraySize(), 256); ++i) {
        RE::GFxValue row, index;
        if (!pool.GetElement(i, &row) || !row.IsDisplayObject()) continue;
        bool locked = false;
        if (showIcons && ctx.playerSide && row.GetMember("itemIndex", &index) && index.IsNumber()) {
            auto value = index.GetNumber();
            if (value >= 0 && value < ctx.list->items.size() && std::floor(value) == value) {
                auto* item = ctx.list->items[static_cast<std::uint32_t>(value)];
                locked = item && IsLocked(item->data.objDesc);
            }
        }
        DrawLock(row, locked);
    }
}
template<class Menu> struct AdvanceHook {
    using Fn = void(*)(Menu*, float, std::uint32_t);
    static inline REL::Relocation<Fn> original;
    static void Advance(Menu* menu, float interval, std::uint32_t time) {
        original(menu, interval, time);
        if (menu->uiMovie) UpdateIcons(menu);
    }
    static void Install() {
        REL::Relocation<std::uintptr_t> table{Menu::VTABLE[0]};
        original = table.write_vfunc(5, Advance);
    }
};

void Save(SKSE::SerializationInterface* ser) {
    std::vector<Key> snapshot;
    { std::scoped_lock guard(stateMutex); snapshot.assign(locks.begin(), locks.end()); }
    if (!ser->OpenRecord(recordID, 1)) return;
    auto bytes = EncodeLocks(snapshot);
    if (!ser->WriteRecordData(bytes.data(), static_cast<std::uint32_t>(bytes.size())))
        SKSE::log::error("Failed writing lock record");
}
void Revert(SKSE::SerializationInterface*) { std::scoped_lock guard(stateMutex); locks.clear(); }
void Load(SKSE::SerializationInterface* ser) {
    std::set<Key> loaded;
    std::uint32_t type, version, length;
    while (ser->GetNextRecordInfo(type, version, length)) {
        if (type != recordID || version != 1) continue;
        if (length < 4 || length > 4 + 65535 * 10) {
            SKSE::log::error("Rejected malformed lock record"); continue;
        }
        std::vector<std::uint8_t> bytes(length);
        if (ser->ReadRecordData(bytes.data(), length) != length) continue;
        auto chunk = DecodeLocks(bytes, [ser](std::uint32_t old) -> std::optional<std::uint32_t> {
            RE::FormID resolved;
            if (ser->ResolveFormID(old, resolved)) return resolved;
            return {};
        });
        if (chunk) loaded.insert(chunk->begin(), chunk->end());
        else SKSE::log::error("Rejected malformed lock record");
    }
    { std::scoped_lock guard(stateMutex); locks = std::move(loaded); }
}
void __stdcall RenderSettings() {
    ImGuiMCP::Text("Item Lock - individual item protection");
    ImGuiMCP::Text("Select an item in inventory and press the toggle key. L is not used.");
    bool changed = false;
    auto checkbox = [&](const char* label, std::atomic<bool>& setting) {
        bool value = setting;
        if (ImGuiMCP::Checkbox(label, &value)) { setting = value; changed = true; }
    };
    checkbox("Prevent dropping locked items", protectDrop);
    checkbox("Prevent selling locked items", protectSale);
    checkbox("Prevent storing locked items", protectStore);
    checkbox("Show inventory lock icons", showIcons);
    int code = hotkey;
    if (ImGuiMCP::InputInt("Toggle key (DirectInput scan code; K = 37)", &code)) {
        hotkey = std::clamp(code, 1, 255); changed = true;
    }
    std::size_t size;
    { std::scoped_lock guard(stateMutex); size = locks.size(); }
    ImGuiMCP::Text("Protected item instances: %u", static_cast<unsigned>(size));
    ImGuiMCP::Text("Unlock an item before giving it away. Equipment use stays available.");
    if (changed) SaveConfig();
}
void Message(SKSE::MessagingInterface::Message* message) {
    if (!message) return;
    if (message->type == SKSE::MessagingInterface::kDataLoaded) {
        if (RE::TESDataHandler::GetSingleton()->LookupLoadedModByName("Keepsakes.esp")) {
            SKSE::log::error("Keepsakes.esp is active. Disable it to use Item Lock.");
            return;
        }
        if (auto* manager = RE::BSInputDeviceManager::GetSingleton()) manager->AddEventSink(&input);
        DelegateHook::Install();
        AdvanceHook<RE::InventoryMenu>::Install();
        AdvanceHook<RE::BarterMenu>::Install();
        AdvanceHook<RE::ContainerMenu>::Install();
        if (GetMenuFrameworkModule()) {
            SKSEMenuFramework::SetSection("Item Lock");
            SKSEMenuFramework::AddSectionItem("Settings", RenderSettings);
            SKSE::log::info("SKSE Menu Framework settings registered");
        } else SKSE::log::error("SKSE Menu Framework not loaded; INI settings remain available");
    }
}
}

SKSEPluginVersion = [] {
    SKSE::PluginVersionData version;
    version.PluginVersion({ITEMLOCK_VERSION_MAJOR, ITEMLOCK_VERSION_MINOR, ITEMLOCK_VERSION_PATCH, 0});
    version.PluginName("KeepsakesNG"sv);
    version.AuthorName("Ank164"sv);
    version.UsesAddressLibrary();
    version.UsesUpdatedStructs();
    return version;
}();
SKSE_EXPORT bool SKSEPlugin_Query(const SKSE::QueryInterface* skse, SKSE::PluginInfo* info) {
    info->infoVersion = SKSE::PluginInfo::kVersion;
    info->name = "KeepsakesNG"; info->version = SKSEPlugin_Version.pluginVersion;
    return !skse->IsEditor() && skse->RuntimeVersion() >= REL::Version{1,6,629,0};
}
SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    if (auto path = SKSE::log::log_directory()) {
        *path /= "KeepsakesNG.log";
        auto logger = std::make_shared<spdlog::logger>("KeepsakesNG", std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true));
        logger->flush_on(spdlog::level::info); spdlog::set_default_logger(logger);
    }
    if (skse->IsEditor() || skse->RuntimeVersion() < REL::Version{1,6,629,0}) return false;
    SKSE::Init(skse, false);
    KS::LoadConfig();
    auto* serialization = SKSE::GetSerializationInterface();
    if (!serialization) return false;
    serialization->SetUniqueID(KS::serialID);
    serialization->SetSaveCallback(KS::Save);
    serialization->SetLoadCallback(KS::Load);
    serialization->SetRevertCallback(KS::Revert);
    SKSE::log::info("Item Lock " ITEMLOCK_VERSION_STRING " loaded on {}", skse->RuntimeVersion().string());
    return SKSE::GetMessagingInterface()->RegisterListener(KS::Message);
}
