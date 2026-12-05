#define NOMINMAX

#include "ship/window/gui/Gui.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstring>
#include <string_view>
#include "ship/controller/controldeck/ControlDeck.h"
#include "ship/controller/physicaldevice/ConnectedPhysicalDeviceManager.h"
#include <utility>
#include <string>
#include <vector>

#include "ship/config/Config.h"
#include "ship/Context.h"
#include "ship/config/ConsoleVariable.h"
#include "ship/resource/File.h"
#include <stb_image.h>
#include "ship/window/gui/Fonts.h"
#include "ship/window/gui/resource/GuiTextureFactory.h"
#include "ship/window/gui/resource/GuiTexture.h"

namespace Ship {
#define TOGGLE_BTN ImGuiKey_F1
namespace {
using ShortcutDevice = Gui::MenuShortcutDevice;

constexpr int LeftTrigger = 100;
constexpr int RightTrigger = 101;
constexpr std::array<int, 4> ShortcutModifiers{ ImGuiMod_Ctrl, ImGuiMod_Shift, ImGuiMod_Alt, ImGuiMod_Super };
constexpr std::array<int, 16> LegacyGamepadButtons{
    SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_B,
    SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_DPAD_LEFT,
    SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN,
    SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, LeftTrigger, RightTrigger,
    SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK,
};

const char* ShortcutCVar(ShortcutDevice device) {
    return device == ShortcutDevice::Keyboard ? "gSettings.Menu.KeyboardCombination"
                                              : "gSettings.Menu.ControllerCombination";
}

bool IsOrdinaryShortcutKey(int input) {
    return input >= ImGuiKey_Tab && input <= ImGuiKey_Oem102 &&
           (input < ImGuiKey_LeftCtrl || input > ImGuiKey_RightSuper);
}

bool IsShortcutInput(ShortcutDevice device, int input) {
    if (device == ShortcutDevice::Keyboard) {
        return IsOrdinaryShortcutKey(input) ||
               std::find(ShortcutModifiers.begin(), ShortcutModifiers.end(), input) != ShortcutModifiers.end();
    }
    return (input >= 0 && input < SDL_CONTROLLER_BUTTON_MAX) || input == LeftTrigger || input == RightTrigger;
}

bool IsControllerShortcutDown(SDL_GameController* gamepad, int input) {
    if (input == LeftTrigger || input == RightTrigger) {
        const auto axis = input == LeftTrigger ? SDL_CONTROLLER_AXIS_TRIGGERLEFT : SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
        return SDL_GameControllerGetAxis(gamepad, axis) > 16384;
    }
    return SDL_GameControllerGetButton(gamepad, static_cast<SDL_GameControllerButton>(input)) != 0;
}

bool IsKeyboardShortcutDown(int input) {
    const auto& io = ImGui::GetIO();
    switch (input) {
        case ImGuiMod_Ctrl: return io.KeyCtrl;
        case ImGuiMod_Shift: return io.KeyShift;
        case ImGuiMod_Alt: return io.KeyAlt;
        case ImGuiMod_Super: return io.KeySuper;
        default: return ImGui::IsKeyDown(static_cast<ImGuiKey>(input));
    }
}
} // namespace

std::vector<int> Gui::DefaultMenuShortcut(MenuShortcutDevice device) {
    return device == ShortcutDevice::Keyboard ? std::vector<int>{ ImGuiKey_Escape } : std::vector<int>{};
}

std::vector<int> Gui::MenuShortcutInputs(MenuShortcutDevice device) {
    if (device == ShortcutDevice::Keyboard) {
        std::vector<int> inputs(ShortcutModifiers.begin(), ShortcutModifiers.end());
        for (int input = ImGuiKey_Tab; input <= ImGuiKey_Oem102; ++input) {
            if (IsOrdinaryShortcutKey(input)) {
                inputs.push_back(input);
            }
        }
        return inputs;
    }
    std::vector<int> inputs;
    for (int input = 0; input < SDL_CONTROLLER_BUTTON_MAX; ++input) {
        inputs.push_back(input);
    }
    inputs.push_back(LeftTrigger);
    inputs.push_back(RightTrigger);
    return inputs;
}

const char* Gui::MenuShortcutInputName(MenuShortcutDevice device, int input) {
    if (device == ShortcutDevice::Keyboard) {
        switch (input) {
            case ImGuiMod_Ctrl: return "Ctrl";
            case ImGuiMod_Shift: return "Shift";
            case ImGuiMod_Alt: return "Alt";
            case ImGuiMod_Super: return "Super";
            case ImGuiKey_Escape: return "Esc";
            default: return ImGui::GetKeyName(static_cast<ImGuiKey>(input));
        }
    }
    switch (input) {
        case SDL_CONTROLLER_BUTTON_START: return "Start";
        case SDL_CONTROLLER_BUTTON_BACK: return "Back";
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return "L";
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return "R";
        case LeftTrigger: return "Z / LT";
        case RightTrigger: return "RT";
        default: return SDL_GameControllerGetStringForButton(static_cast<SDL_GameControllerButton>(input));
    }
}

std::vector<int> Gui::GetMenuShortcut(MenuShortcutDevice device) const {
    const auto cvars = Context::GetRawInstance()->GetConsoleVariables();
    const char* name = ShortcutCVar(device);
    if (const char* saved = cvars->GetString(name, nullptr)) {
        const auto inputs = GetInputCombination(device, name);
        return inputs.empty() && *saved ? DefaultMenuShortcut(device) : inputs;
    }
    if (cvars->Get(name)) {
        return DefaultMenuShortcut(device);
    }

    // Only an explicitly persisted legacy controller button migrates. Back was previously an implicit fallback.
    if (device == ShortcutDevice::Controller) {
        const int old = cvars->GetInteger("gSettings.Menu.OpenController", ImGuiKey_None);
        if (old >= ImGuiKey_GamepadStart && old <= ImGuiKey_GamepadR3) {
            return { LegacyGamepadButtons[old - ImGuiKey_GamepadStart] };
        }
        return {};
    }

    const int key = cvars->GetInteger("gSettings.Menu.OpenKey", ImGuiKey_Escape);
    const int modifiers = cvars->GetInteger("gSettings.Menu.OpenModifiers", 0);
    if (!IsOrdinaryShortcutKey(key) || modifiers < 0 || modifiers > 15) {
        return DefaultMenuShortcut(device);
    }
    std::vector<int> inputs;
    for (size_t index = 0; index < ShortcutModifiers.size(); ++index) {
        if (modifiers & (1 << index)) {
            inputs.push_back(ShortcutModifiers[index]);
        }
    }
    inputs.push_back(key);
    return inputs;
}

std::vector<int> Gui::GetInputCombination(MenuShortcutDevice device, const char* name) const {
    const auto cvars = Context::GetRawInstance()->GetConsoleVariables();
    if (const char* saved = cvars->GetString(name, nullptr)) {
        std::string_view remaining(saved);
        std::vector<int> inputs;
        while (!remaining.empty()) {
            const auto delimiter = remaining.find(',');
            const auto token = remaining.substr(0, delimiter);
            int input = 0;
            const auto parsed = std::from_chars(token.data(), token.data() + token.size(), input);
            if (parsed.ec != std::errc{} || parsed.ptr != token.data() + token.size() ||
                !IsShortcutInput(device, input) || std::find(inputs.begin(), inputs.end(), input) != inputs.end() ||
                delimiter == remaining.size() - 1) {
                return {};
            }
            inputs.push_back(input);
            if (delimiter == std::string_view::npos) {
                break;
            }
            remaining.remove_prefix(delimiter + 1);
        }
        return inputs;
    }
    return {};
}

bool Gui::IsInputCombinationHeld(MenuShortcutDevice device, const std::vector<int>& inputs) const {
    if (inputs.empty() || !ImGui::GetCurrentContext() || ImGui::GetIO().AppFocusLost) {
        return false;
    }
    if (device == MenuShortcutDevice::Keyboard) {
        return std::all_of(inputs.begin(), inputs.end(), IsKeyboardShortcutDown);
    }
    const auto deck = Context::GetRawInstance()->GetControlDeck();
    if (deck) {
        const auto devices = deck->GetConnectedPhysicalDeviceManager();
        for (const auto& [id, gamepad] : devices->GetConnectedSDLGamepadsForPort(0)) {
            if (std::all_of(inputs.begin(), inputs.end(),
                            [gamepad](int input) { return IsControllerShortcutDown(gamepad, input); })) {
                return true;
            }
        }
    }
    return false;
}

bool Gui::IsInputCombinationBlocked(MenuShortcutDevice device) const {
    return !ImGui::GetCurrentContext() || ImGui::GetIO().AppFocusLost ||
           ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel) ||
           (device == MenuShortcutDevice::Keyboard && ImGui::GetIO().WantTextInput);
}

void Gui::SetMenuShortcut(MenuShortcutDevice device, const std::vector<int>& inputs) {
    SetInputCombination(ShortcutCVar(device), inputs);
    mMenuShortcutEdited = true;
}

void Gui::SetInputCombination(const char* name, const std::vector<int>& inputs) {
    std::string saved;
    for (int input : inputs) {
        if (!saved.empty()) {
            saved += ',';
        }
        saved += std::to_string(input);
    }
    Context::GetRawInstance()->GetConsoleVariables()->SetString(name, saved.c_str());
    mMenuShortcutEdited = true;
    SaveConsoleVariablesNextFrame();
}

Gui::Gui(std::vector<std::shared_ptr<GuiWindow>> guiWindows) : mNeedsConsoleVariableSave(false) {
    mGameOverlay = std::make_shared<GameOverlay>();

    for (auto& guiWindow : guiWindows) {
        AddGuiWindow(guiWindow);
    }

    // Add default windows if we don't already have one by the name
    if (GetGuiWindow("Stats") == nullptr) {
        AddGuiWindow(std::make_shared<StatsWindow>(CVAR_STATS_WINDOW_OPEN, "Stats"));
    }

    if (GetGuiWindow("SDLAddRemoveDeviceEventHandler") == nullptr) {
        AddGuiWindow(std::make_shared<SDLAddRemoveDeviceEventHandler>("gOpenWindows.SDLAddRemoveDeviceEventHandler",
                                                                      "SDLAddRemoveDeviceEventHandler"));
    }

    if (GetGuiWindow("Console") == nullptr) {
        AddGuiWindow(std::make_shared<ConsoleWindow>(CVAR_CONSOLE_WINDOW_OPEN, "Console", ImVec2(520, 600),
                                                     ImGuiWindowFlags_NoFocusOnAppearing));
    }

    // Always-on popup host. No visibility CVar: it isn't a user-toggled window, and Show()ing it here
    // would call SyncVisibilityConsoleVariable() -> GetWindow()->GetGui() before the Gui is attached
    // to the Window, which crashes. Constructed already visible so Draw() runs every frame; it renders
    // nothing until a pick is queued.
    if (GetGuiWindow("FileBrowser") == nullptr) {
        AddGuiWindow(std::make_shared<FileBrowserWindow>("", true, "FileBrowser"));
    }
}

Gui::Gui() : Gui(std::vector<std::shared_ptr<GuiWindow>>()) {
}

Gui::~Gui() {
    SPDLOG_TRACE("destruct gui");
}

void Gui::Init() {
    ImGuiContext* ctx = ImGui::CreateContext();
    ImGui::SetCurrentContext(ctx);
    mImGuiIo = &ImGui::GetIO();
    mImGuiIo->ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NoMouseCursorChange;

    // Add Font Awesome and merge it into the default font.
    mImGuiIo->Fonts->AddFontDefault();
    // This must match the default font size, which is 13.0f.
    float baseFontSize = 13.0f;
    // FontAwesome fonts need to have their sizes reduced by 2.0f/3.0f in order to align correctly
    float iconFontSize = baseFontSize * 2.0f / 3.0f;
    static const ImWchar sIconsRanges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
    ImFontConfig iconsConfig;
    iconsConfig.MergeMode = true;
    iconsConfig.PixelSnapH = true;
    iconsConfig.GlyphMinAdvanceX = iconFontSize;
    mImGuiIo->Fonts->AddFontFromMemoryCompressedBase85TTF(fontawesome_compressed_data_base85, iconFontSize,
                                                          &iconsConfig, sIconsRanges);

#if defined(__ANDROID__)
    // Scale everything by 2 for Android
    ImGui::GetStyle().ScaleAllSizes(2.0f);
    mImGuiIo->FontGlobalScale = 2.0f;
#endif

    mImGuiIniPath = Context::GetPathRelativeToAppDirectory("imgui.ini");
    mImGuiLogPath = Context::GetPathRelativeToAppDirectory("imgui_log.txt");
    mImGuiIo->IniFilename = mImGuiIniPath.c_str();
    mImGuiIo->LogFilename = mImGuiLogPath.c_str();

    if (SupportsViewports() &&
        Ship::Context::GetRawInstance()->GetConsoleVariables()->GetInteger(CVAR_ENABLE_MULTI_VIEWPORTS, 1)) {
        mImGuiIo->ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
    }

    if (Ship::Context::GetRawInstance()->GetConsoleVariables()->GetInteger(CVAR_IMGUI_CONTROLLER_NAV, 0) &&
        GetMenuOrMenubarVisible()) {
        mImGuiIo->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    } else {
        mImGuiIo->ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
    }

    const auto cvars = Context::GetRawInstance()->GetConsoleVariables();
    if (!cvars->Get(ShortcutCVar(ShortcutDevice::Keyboard)) &&
        (cvars->Get("gSettings.Menu.OpenKey") || cvars->Get("gSettings.Menu.OpenModifiers"))) {
        SetMenuShortcut(ShortcutDevice::Keyboard, GetMenuShortcut(ShortcutDevice::Keyboard));
    }
    if (!cvars->Get(ShortcutCVar(ShortcutDevice::Controller)) &&
        cvars->Get("gSettings.Menu.OpenController")) {
        SetMenuShortcut(ShortcutDevice::Controller, GetMenuShortcut(ShortcutDevice::Controller));
    }

    GetGuiWindow("Stats")->Init();
    GetGuiWindow("Console")->Init();
    GetGuiWindow("FileBrowser")->Init();
    GetGameOverlay()->Init();

    Context::GetRawInstance()->GetResourceManager()->GetResourceLoader()->RegisterResourceFactory(
        std::make_shared<ResourceFactoryBinaryGuiTextureV0>(), RESOURCE_FORMAT_BINARY, "GuiTexture",
        static_cast<uint32_t>(RESOURCE_TYPE_GUI_TEXTURE), 0);

    ImGuiWMInit();
    ImGuiBackendInit();
}

void Gui::ImGuiWMInit() {
}

void Gui::ShutDownImGui(Ship::Window* window) {
    ImGuiWMShutdown();
    ImGuiBackendShutdown();
    ImGui::DestroyContext();
}

void Gui::ImGuiWMShutdown() {
}

void Gui::ImGuiBackendInit() {
}

void Gui::ImGuiBackendShutdown() {
}

bool Gui::SupportsViewports() {
    return false;
}

bool Gui::GamepadNavigationEnabled() {
    return mImGuiIo->ConfigFlags & ImGuiConfigFlags_NavEnableGamepad;
}

void Gui::BlockGamepadNavigation() {
    mImGuiIo->ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
}

void Gui::UnblockGamepadNavigation() {
    if (Ship::Context::GetRawInstance()->GetConsoleVariables()->GetInteger(CVAR_IMGUI_CONTROLLER_NAV, 0) &&
        GetMenuOrMenubarVisible()) {
        mImGuiIo->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    }
}

ImGuiID Gui::GetMainGameWindowID() {
    static ImGuiID windowID = 0;
    if (windowID != 0) {
        return windowID;
    }
    ImGuiWindow* window = ImGui::FindWindowByName("Main Game");
    if (window == NULL) {
        return 0;
    }
    windowID = window->ID;
    return windowID;
}

void Gui::ImGuiBackendNewFrame() {
}

void Gui::ImGuiWMNewFrame() {
}

void Gui::RefreshImGuiGamepads() {
}

void Gui::UpdateGamepadNavigation() {
    const bool navWanted = Context::GetRawInstance()->GetConsoleVariables()->GetInteger(CVAR_IMGUI_CONTROLLER_NAV, 0) &&
                           (GetMenuOrMenubarVisible() ||
                            ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel));
    if (navWanted) {
        mImGuiIo->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    } else {
        mImGuiIo->ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
    }
}

void Gui::SetWindowAccessPolicy(std::function<bool(const std::string&)> allowed) {
    mWindowAccessAllowed = std::move(allowed);
}

void Gui::SetMenuAccessPolicy(std::function<bool()> blocked,
                              std::function<bool(const std::shared_ptr<GuiWindow>&)> gameplayOverlay) {
    mMenuAccessBlocked = std::move(blocked);
    mGameplayOverlay = std::move(gameplayOverlay);
}

void Gui::DrawMenu() {
    const bool blocked = mMenuAccessBlocked && mMenuAccessBlocked();
    const bool wasBlocked = std::exchange(mMenuWasBlocked, blocked);
    if (blocked) {
        if (ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)) {
            ImGui::ClosePopupToLevel(0, true);
        }
        if (!wasBlocked) {
            ImGui::ClearActiveID();
            ImGui::SetWindowFocus("Main Game");
        }
    }
    if (blocked != wasBlocked) {
        Context::GetRawInstance()->GetWindow()->GetMouseStateManager()->UpdateMouseCapture();
    }
    // Per frame: popups (boot prompts, the file browser) have no open/close event to hook.
    UpdateGamepadNavigation();

    const std::shared_ptr<Window> wnd = Context::GetRawInstance()->GetWindow();
    const std::shared_ptr<Config> conf = Context::GetRawInstance()->GetConfig();

    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoBackground |
                                   ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
                                   ImGuiWindowFlags_NoResize;

    if (!blocked && GetMenuBar() && GetMenuBar()->IsVisible()) {
        windowFlags |= ImGuiWindowFlags_MenuBar;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(ImVec2((int)wnd->GetWidth(), (int)wnd->GetHeight()));
    ImGui::SetNextWindowViewport(viewport->ID);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    ImGui::Begin("Main - Deck", nullptr, windowFlags);
    ImGui::PopStyleVar(3);

    mTemporaryWindowPos = ImGui::GetWindowPos();

    const ImGuiID dockId = ImGui::GetID("main_dock");

    if (!ImGui::DockBuilderGetNode(dockId)) {
        ImGui::DockBuilderRemoveNode(dockId);
        ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_NoTabBar);
        ImGui::DockBuilderSetNodeSize(dockId, ImVec2(viewport->Size.x, viewport->Size.y));

        ImGui::DockBuilderDockWindow("Main Game", dockId);

        ImGui::DockBuilderFinish(dockId);
    }

    ImGui::DockSpace(dockId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None | ImGuiDockNodeFlags_NoDockingInCentralNode);

    const auto keyboard = GetMenuShortcut(MenuShortcutDevice::Keyboard);
    const auto controller = GetMenuShortcut(MenuShortcutDevice::Controller);
    const auto& io = ImGui::GetIO();
    const bool keyboardHeld = !keyboard.empty() &&
                              std::all_of(keyboard.begin(), keyboard.end(), IsKeyboardShortcutDown);
    bool controllerHeld = false;
    const auto deck = Context::GetRawInstance()->GetControlDeck();
    if (deck && !controller.empty() && !io.AppFocusLost) {
        const auto devices = deck->GetConnectedPhysicalDeviceManager();
        for (const auto& [id, gamepad] : devices->GetConnectedSDLGamepadsForPort(0)) {
            if (std::all_of(controller.begin(), controller.end(),
                            [gamepad](int input) { return IsControllerShortcutDown(gamepad, input); })) {
                controllerHeld = true;
                break;
            }
        }
    }
    const bool recoveryHeld = io.KeyCtrl && io.KeyShift && ImGui::IsKeyDown(ImGuiKey_F12);
    const bool recoveryWasHeld = std::exchange(mMenuRecoveryHeld, recoveryHeld);
    const bool recovery = !blocked && recoveryHeld && !recoveryWasHeld;
    // Record edges during editing too, so dismissed popups cannot trigger a held shortcut.
    const bool keyboardWasHeld = std::exchange(mMenuKeyboardHeld, keyboardHeld);
    const bool controllerWasHeld = std::exchange(mMenuControllerHeld, controllerHeld);
    const bool choosing = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    const bool edited = std::exchange(mMenuShortcutEdited, false);
    const bool keyboardToggle = !blocked && !choosing && !edited && keyboardHeld && !keyboardWasHeld && !io.WantTextInput;
    const bool controllerToggle = !blocked && !choosing && !edited && controllerHeld && !controllerWasHeld;
    const bool customToggle = keyboardToggle || controllerToggle;
    const bool menuBarToggle = !blocked && ImGui::IsKeyPressed(TOGGLE_BTN, false);
    if (recovery && GetMenu()) {
        if (!GetMenu()->IsVisible()) {
            GetMenu()->ToggleVisibility();
        }
        ImGui::OpenPopup("Main Menu Shortcut Recovery");
    } else if (customToggle && GetMenu()) {
        GetMenu()->ToggleVisibility();
    }
    if (menuBarToggle && GetMenuBar()) {
        GetMenuBar()->ToggleVisibility();
    }
    if (recovery || customToggle || menuBarToggle) {
        wnd->GetMouseStateManager()->UpdateMouseCapture();
        UpdateGamepadNavigation();
    }

    if (!blocked && ImGui::BeginPopupModal("Main Menu Shortcut Recovery", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Restore Esc and clear the controller combination.");
        if (ImGui::Button("Reset Shortcuts")) {
            SetMenuShortcut(MenuShortcutDevice::Keyboard, DefaultMenuShortcut(MenuShortcutDevice::Keyboard));
            SetMenuShortcut(MenuShortcutDevice::Controller, DefaultMenuShortcut(MenuShortcutDevice::Controller));
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Close") || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // Mac interprets this as cmd+r when io.ConfigMacOSXBehavior is on (on by default)
    if (!keyboardToggle && (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) || ImGui::IsKeyDown(ImGuiKey_RightCtrl)) &&
        ImGui::IsKeyPressed(ImGuiKey_R, false)) {
        std::reinterpret_pointer_cast<ConsoleWindow>(
            Context::GetRawInstance()->GetWindow()->GetGui()->GetGuiWindow("Console"))
            ->Dispatch("reset");
    }

    if (!blocked && GetMenuBar()) {
        GetMenuBar()->Update();
        GetMenuBar()->Draw();
    }

    if (!blocked && GetMenu()) {
        GetMenu()->Update();
        GetMenu()->Draw();
    }

    for (auto& windowIter : mGuiWindows) {
        if (mWindowAccessAllowed && !mWindowAccessAllowed(windowIter.first)) {
            continue;
        }
        windowIter.second->Update();
        if (!blocked || (mGameplayOverlay && mGameplayOverlay(windowIter.second))) {
            windowIter.second->Draw();
        }
    }

    ImGui::End();
}

void Gui::HandleMouseCapture() {
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoMouseInputs;
    for (auto windowIter : ImGui::GetCurrentContext()->WindowsById.Data) {
        if (windowIter.key != GetMainGameWindowID() && windowIter.key != GetGameOverlay()->GetID()) {
            ImGuiWindow* window = (ImGuiWindow*)windowIter.val_p;
            if (Context::GetRawInstance()->GetWindow()->IsMouseCaptured()) {
                window->Flags |= flags;
            } else {
                window->Flags &= ~(flags);
            }
        }
    }
}

void Gui::StartFrame() {
    HandleMouseCapture();
    ImGuiBackendNewFrame();
    ImGuiWMNewFrame();
    ImGui::NewFrame();
}

void Gui::EndFrame() {
    // Draw the ImGui "viewports" which are the floating windows.
    ImGui::Render();
    ImGuiRenderDrawData(ImGui::GetDrawData());
    ImGui::EndFrame();
}

void Gui::CalculateGameViewport() {
}

void Gui::DrawGame() {
}

void Gui::DrawFloatingWindows() {
}

void Gui::CheckSaveCvars() {
    if (mNeedsConsoleVariableSave) {
        Ship::Context::GetRawInstance()->GetConsoleVariables()->Save();
        mNeedsConsoleVariableSave = false;
    }
}

void Gui::StartDraw() {
    // Initialize the frame.
    StartFrame();
    // Draw the gui menus
    DrawMenu();
    // Calculate the available space the game can render to
    CalculateGameViewport();
}

void Gui::EndDraw() {
    // Draw the game framebuffer into ImGui
    DrawGame();
    // End the frame
    EndFrame();
    // Draw the ImGui floating windows.
    DrawFloatingWindows();
    // Check if the CVars need to be saved, and do it if so.
    CheckSaveCvars();
}

void Gui::ImGuiRenderDrawData(ImDrawData* data) {
}

void Gui::SaveConsoleVariablesNextFrame() {
    mNeedsConsoleVariableSave = true;
}

void Gui::AddGuiWindow(std::shared_ptr<GuiWindow> guiWindow) {
    if (mGuiWindows.contains(guiWindow->GetName())) {
        SPDLOG_ERROR("ImGui::AddGuiWindow: Attempting to add duplicate window name {}", guiWindow->GetName());
        return;
    }

    mGuiWindows[guiWindow->GetName()] = guiWindow;
    guiWindow->Init();
}

void Gui::RemoveGuiWindow(std::shared_ptr<GuiWindow> guiWindow) {
    RemoveGuiWindow(guiWindow->GetName());
}

void Gui::RemoveGuiWindow(const std::string& name) {
    mGuiWindows.erase(name);
}

void Ship::Gui::RemoveAllGuiWindows() {
    mGuiWindows.clear();
}

std::shared_ptr<GuiWindow> Gui::GetGuiWindow(const std::string& name) {
    if (mGuiWindows.contains(name)) {
        return mGuiWindows[name];
    } else {
        return nullptr;
    }
}

std::shared_ptr<GameOverlay> Gui::GetGameOverlay() {
    return mGameOverlay;
}

void Gui::SetMenuBar(std::shared_ptr<GuiMenuBar> menuBar) {
    mMenuBar = menuBar;

    if (GetMenuBar()) {
        GetMenuBar()->Init();
    }
}

void Gui::SetMenu(std::shared_ptr<GuiWindow> menu) {
    mMenu = menu;

    if (GetMenu()) {
        GetMenu()->Init();
    }
}

std::shared_ptr<GuiMenuBar> Gui::GetMenuBar() {
    return mMenuBar;
}

bool Gui::GetMenuOrMenubarVisible() {
    if (mMenuAccessBlocked && mMenuAccessBlocked()) {
        return false;
    }
    return (GetMenuBar() && GetMenuBar()->IsVisible()) || (GetMenu() && GetMenu()->IsVisible());
}

bool Gui::IsMouseOverAnyGuiItem() {
    return ImGui::IsAnyItemHovered();
}

bool Gui::IsMouseOverActivePopup() {
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    if (ctx->OpenPopupStack.Size == 0 || ctx->HoveredWindow == NULL) {
        return false;
    }
    ImGuiPopupData data = ctx->OpenPopupStack.back();
    if (data.Window == NULL) {
        return false;
    }
    return (ctx->HoveredWindow->ID == data.Window->ID);
}

std::shared_ptr<GuiWindow> Gui::GetMenu() {
    return mMenu;
}
} // namespace Ship
