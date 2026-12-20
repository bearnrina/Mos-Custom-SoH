#include "soh/Enhancements/MoDebugMode.h"
#include <libultraship/bridge/consolevariablebridge.h>
#include <ship/Context.h>
#include <ship/controller/controldeck/ControlDeck.h>
#include <ship/controller/controldevice/controller/mapping/sdl/SDLButtonToButtonMapping.h>
#include <ship/controller/controldevice/controller/mapping/sdl/SDLAxisDirectionToButtonMapping.h>

#include "SohMenu.h"

#include <array>

extern "C" {
extern PlayState* gPlayState;
}

void WarpPointsWidget(WidgetInfo& info);

namespace {
using ShortcutDevice = Ship::Gui::MenuShortcutDevice;

struct DebugCombination {
    const char* label;
    const char* keyboard;
    const char* controller;
};

constexpr std::array<DebugCombination, MO_DEBUG_ACTION_COUNT> debugCombinations{{
    { "Map Select", "gDeveloperTools.Combinations.MapSelect.Keyboard", "gDeveloperTools.Combinations.MapSelect.Controller" },
    { "Debug Menu", "gDeveloperTools.Combinations.Pause.Keyboard", "gDeveloperTools.Combinations.Pause.Controller" },
    { "No Clip", "gDeveloperTools.Combinations.NoClip.Keyboard", "gDeveloperTools.Combinations.NoClip.Controller" },
    { "Moon Jump", "gDeveloperTools.Combinations.MoonJump.Keyboard", "gDeveloperTools.Combinations.MoonJump.Controller" },
}};

bool IsMappedDebugCombinationHeld(unsigned int held, unsigned int mask) {
    if (mask == 0 || (held & mask) != mask) {
        return false;
    }

    const auto deck = Ship::Context::GetRawInstance()->GetControlDeck();
    const auto controller = deck->GetControllerByPort(0);
    const auto gamepads = deck->GetConnectedPhysicalDeviceManager()->GetConnectedSDLGamepadsForPort(0);
    unsigned int localButtons = 0;
    std::unordered_map<SDL_JoystickID, unsigned int> gamepadButtons;
    for (unsigned int remaining = mask; remaining != 0; remaining &= remaining - 1) {
        const auto bit = static_cast<CONTROLLERBUTTONS_T>(remaining & (~remaining + 1));
        const auto button = controller->GetButton(bit);
        if (!button) {
            continue;
        }
        for (const auto& [mappingId, mapping] : button->GetAllButtonMappings()) {
            if (mapping->GetPhysicalDeviceType() != Ship::PhysicalDeviceType::SDLGamepad) {
                mapping->UpdatePad(localButtons);
                continue;
            }
            if (deck->GamepadGameInputBlocked()) {
                continue;
            }
            auto* digital = dynamic_cast<Ship::SDLButtonToButtonMapping*>(mapping.get());
            auto* axis = dynamic_cast<Ship::SDLAxisDirectionToButtonMapping*>(mapping.get());
            for (const auto& [id, gamepad] : gamepads) {
                if ((digital && digital->IsPressedOnGamepad(gamepad)) || (axis && axis->IsPressedOnGamepad(gamepad))) {
                    gamepadButtons[id] |= bit;
                }
            }
        }
    }
    return (localButtons & mask) == mask ||
           std::any_of(gamepadButtons.begin(), gamepadButtons.end(),
                       [mask](const auto& entry) { return (entry.second & mask) == mask; });
}

}

extern "C" int MoDebugCombinationActive(MoDebugAction action, unsigned int held, unsigned int,
                                         unsigned int defaultMask) {
    const auto gui = Ship::Context::GetRawInstance()->GetWindow()->GetGui();
    const auto& binding = debugCombinations[action];
    const bool holdAction = action == MO_DEBUG_NO_CLIP || action == MO_DEBUG_MOON_JUMP;
    const bool keyboardHeld = gui->IsInputCombinationHeld(ShortcutDevice::Keyboard,
        gui->GetInputCombination(ShortcutDevice::Keyboard, binding.keyboard));
    const bool nativeController = CVarGetString(binding.controller, nullptr) == nullptr;
    const bool controllerHeld = nativeController ? IsMappedDebugCombinationHeld(held, defaultMask) :
        gui->IsInputCombinationHeld(ShortcutDevice::Controller,
            gui->GetInputCombination(ShortcutDevice::Controller, binding.controller));
    static std::array<bool, MO_DEBUG_ACTION_COUNT> previous{};
    const bool editingMenu = gui->GetMenuOrMenubarVisible() && gui->GetMenu() && gui->GetMenu()->IsVisible();
    const bool keyboardAllowed = keyboardHeld && !editingMenu && !gui->IsInputCombinationBlocked(ShortcutDevice::Keyboard);
    const bool controllerAllowed = controllerHeld && !editingMenu &&
                                   !gui->IsInputCombinationBlocked(ShortcutDevice::Controller);
    const bool wasHeld = previous[action];
    previous[action] = keyboardHeld || controllerHeld;
    return MoDebugModeEnabled() && (keyboardAllowed || controllerAllowed) && (holdAction || !wasHeld);
}

namespace SohGui {

extern std::shared_ptr<SohMenu> mSohMenu;
using namespace UIWidgets;

static const std::map<int32_t, const char*> logLevels = {
    { DEBUG_LOG_TRACE, "Trace" }, { DEBUG_LOG_DEBUG, "Debug" }, { DEBUG_LOG_INFO, "Info" },
    { DEBUG_LOG_WARN, "Warn" },   { DEBUG_LOG_ERROR, "Error" }, { DEBUG_LOG_CRITICAL, "Critical" },
    { DEBUG_LOG_OFF, "Off" },
};

#ifdef _DEBUG
DebugLogOption defaultLogLevel = DEBUG_LOG_TRACE;
#else
DebugLogOption defaultLogLevel = DEBUG_LOG_INFO;
#endif

static const std::map<int32_t, const char*> debugSaveFileModes = {
    { 0, "Off" },
    { 1, "Vanilla" },
    { 2, "Maxed" },
};

void SohMenu::AddMenuDevTools() {
    // Add Dev Tools Menu
    AddMenuEntry("Dev Tools", CVAR_SETTING("Menu.DevToolsSidebarSection"));

    // General
    AddSidebarEntry("Dev Tools", "General", 3);
    WidgetPath path = { "Dev Tools", "General", SECTION_COLUMN_1 };

    WidgetPath debugPath = { "Dev Tools", "General", SECTION_COLUMN_1 };
    const auto hideForFraud = [](WidgetInfo& info) {
        info.isHidden = MoFraudProtectionEnabled() && !MoPrivateDevToolsAvailable();
    };
    AddWidget(debugPath, "Debug", WIDGET_SEPARATOR_TEXT).PreFunc(hideForFraud);
    AddWidget(debugPath, "Debug Mode", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_DEVELOPER_TOOLS("DebugEnabled"))
        .Options(CheckboxOptions().Tooltip("Enables the four shortcuts below. Hold No Clip or Moon Jump to move. Use disposable saves for debugging."))
        .PreFunc(hideForFraud);

    for (const auto& binding : debugCombinations) {
        AddWidget(debugPath, binding.label, WIDGET_SEPARATOR_TEXT).PreFunc(hideForFraud);
        const auto addCombination = [&](const char* label, ShortcutDevice device, const char* cvar) {
            AddWidget(debugPath, std::string(label) + "##" + binding.label, WIDGET_CUSTOM)
                .CustomFunction([device, cvar](WidgetInfo& info) {
                    ImGui::BeginDisabled(!MoDebugModeEnabled());
                    DrawInputCombination(info, device, cvar);
                    ImGui::EndDisabled();
                })
                .PreFunc(hideForFraud);
        };
        addCombination("Keyboard Combination", ShortcutDevice::Keyboard, binding.keyboard);
        addCombination("Controller Combination", ShortcutDevice::Controller, binding.controller);
    }

    AddWidget(path, "OoT Registry Editor", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_DEVELOPER_TOOLS("RegEditEnabled"))
        .PreFunc([](WidgetInfo& info) { info.isHidden = !MoDebugModeEnabled(); })
        .Options(CheckboxOptions().Tooltip("Enables the registry editor."));
    AddWidget(path, "Debug Save File Mode", WIDGET_CVAR_COMBOBOX)
        .CVar(CVAR_DEVELOPER_TOOLS("DebugSaveFileMode"))
        .PreFunc([](WidgetInfo& info) { info.isHidden = !MoDebugModeEnabled(); })
        .Options(ComboboxOptions()
                     .Tooltip("Changes the behavior of debug file select creation (creating a save file on slot 1 "
                              "with debug mode on):\n"
                              "- Off: The debug save file will be a normal savefile.\n"
                              "- Vanilla: The debug save file will be the debug save file from the original game.\n"
                              "- Maxed: The debug save file will be a save file with all of the items & upgrades.")
                     .ComboMap(debugSaveFileModes)
                     .DefaultIndex(1));
    AddWidget(path, "OoT Skulltula Debug", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_DEVELOPER_TOOLS("SkulltulaDebugEnabled"))
        .PreFunc([](WidgetInfo& info) { info.isHidden = !MoDebugModeEnabled(); })
        .Options(CheckboxOptions().Tooltip("Enables Skulltula Debug, when moving the cursor in the menu above various "
                                           "map icons (boss key, compass, map screen locations, etc.) will set the GS "
                                           "bits in that area.\nUSE WITH CAUTION AS IT DOES NOT UPDATE THE GS COUNT!"));
    AddWidget(path, "Frame Advance", WIDGET_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "This allows you to advance through the game one frame at a time on command. "
            "To advance a frame, hold Z and tap R on the second controller. Holding Z "
            "and R will advance a frame every half second. You can also use the buttons below."))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = mSohMenu->disabledMap.at(DISABLE_FOR_NULL_PLAY_STATE).active ||
                            mSohMenu->disabledMap.at(DISABLE_FOR_DEBUG_MODE_OFF).active;
            if (gPlayState != nullptr) {
                info.valuePointer = (bool*)&gPlayState->frameAdvCtx.enabled;
            } else {
                info.valuePointer = (bool*)nullptr;
            }
        });
    AddWidget(path, "Advance 1", WIDGET_BUTTON)
        .Options(ButtonOptions().Tooltip("Advance 1 frame.").Size(Sizes::Inline))
        .Callback([](WidgetInfo& info) { CVarSetInteger(CVAR_DEVELOPER_TOOLS("FrameAdvanceTick"), 1); })
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = mSohMenu->disabledMap.at(DISABLE_FOR_FRAME_ADVANCE_OFF).active ||
                            mSohMenu->disabledMap.at(DISABLE_FOR_DEBUG_MODE_OFF).active;
        });
    AddWidget(path, "Advance (Hold)", WIDGET_BUTTON)
        .Options(ButtonOptions().Tooltip("Advance frames while the button is held.").Size(Sizes::Inline))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = mSohMenu->disabledMap.at(DISABLE_FOR_FRAME_ADVANCE_OFF).active ||
                            mSohMenu->disabledMap.at(DISABLE_FOR_DEBUG_MODE_OFF).active;
        })
        .PostFunc([](WidgetInfo& info) {
            if (ImGui::IsItemActive()) {
                CVarSetInteger(CVAR_DEVELOPER_TOOLS("FrameAdvanceTick"), 1);
            }
        })
        .SameLine(true);
    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Warping", WIDGET_SEPARATOR_TEXT);
    AddWidget(path, "Better Debug Warp Screen", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_DEVELOPER_TOOLS("BetterDebugWarpScreen"))
        .Options(
            CheckboxOptions()
                .Tooltip("Optimized Debug Warp Screen, with the added ability to choose entrances and time of day.")
                .DefaultValue(true));
    AddWidget(path, "Debug Warp Screen Translation", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_DEVELOPER_TOOLS("DebugWarpScreenTranslation"))
        .Options(CheckboxOptions()
                     .Tooltip("Translate the Debug Warp Screen based on the game language.")
                     .DefaultValue(true));
    AddWidget(path, "Warp Points", WIDGET_CUSTOM).PreFunc([](WidgetInfo& info) { info.isHidden = MoDeveloperToolsBlocked(); }).CustomFunction(WarpPointsWidget).HideInSearch(true);

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Resource logging", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_DEVELOPER_TOOLS("ResourceLogging"))
        .Options(CheckboxOptions().Tooltip("Logs some resources as XML when they're loaded in binary format."));

    AddWidget(path, "Log Level", WIDGET_CVAR_COMBOBOX)
        .CVar(CVAR_DEVELOPER_TOOLS("LogLevel"))
        .Options(ComboboxOptions()
                     .Tooltip("The log level determines which messages are printed to the console."
                              " This does not affect the log file output")
                     .ComboMap(logLevels)
                     .DefaultIndex(defaultLogLevel))
        .Callback([](WidgetInfo& info) {
            Ship::Context::GetRawInstance()->GetLogger()->set_level(
                (spdlog::level::level_enum)CVarGetInteger(CVAR_DEVELOPER_TOOLS("LogLevel"), defaultLogLevel));
        });

    // Stats
    path.column = SECTION_COLUMN_2;
    path.sidebarName = "Stats";
    AddSidebarEntry("Dev Tools", path.sidebarName, 1);
    AddWidget(path, "Popout Stats Window", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("SohStats"))
        .RaceDisable(false)
        .WindowName("Stats##Soh")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Stats Window."));

    // Console
    path.sidebarName = "Console";
    AddSidebarEntry("Dev Tools", path.sidebarName, 1);
    AddWidget(path, "Popout Console", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("SohConsole"))
        .WindowName("Console##SoH")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Console Window."));

    // Save Editor
    path.sidebarName = "Save Editor";
    AddSidebarEntry("Dev Tools", path.sidebarName, 1);
    AddWidget(path, "Popout Save Editor", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("SaveEditor"))
        .WindowName("Save Editor")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Save Editor Window."));

    // Hook Debugger
    path.sidebarName = "Hook Debugger";
    AddSidebarEntry("Dev Tools", path.sidebarName, 1);
    AddWidget(path, "Popout Hook Debugger", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("HookDebugger"))
        .WindowName("Hook Debugger")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Hook Debugger Window."));

    // Collision Viewer
    path.sidebarName = "Collision Viewer";
    AddSidebarEntry("Dev Tools", path.sidebarName, 2);
    AddWidget(path, "Popout Collision Viewer", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("CollisionViewer"))
        .WindowName("Collision Viewer")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Collision Viewer Window."));

    // Actor Viewer
    path.sidebarName = "Actor Viewer";
    AddSidebarEntry("Dev Tools", path.sidebarName, 2);
    AddWidget(path, "Popout Actor Viewer", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("ActorViewer"))
        .WindowName("Actor Viewer")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Actor Viewer Window."));

    // Display List Viewer
    path.sidebarName = "DList Viewer";
    AddSidebarEntry("Dev Tools", path.sidebarName, 2);
    AddWidget(path, "Popout Display List Viewer", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("DisplayListViewer"))
        .WindowName("Display List Viewer")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Display List Viewer Window."));

    // Value Viewer
    path.sidebarName = "Value Viewer";
    AddSidebarEntry("Dev Tools", path.sidebarName, 2);
    AddWidget(path, "Popout Value Viewer", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("ValueViewer"))
        .WindowName("Value Viewer")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Value Viewer Window."));

    // Message Viewer
    path.sidebarName = "Message Viewer";
    AddSidebarEntry("Dev Tools", path.sidebarName, 2);
    AddWidget(path, "Popout Message Viewer", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("MessageViewer"))
        .WindowName("Message Viewer")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Message Viewer Window."));

    // Gfx Debugger
    path.sidebarName = "Gfx Debugger";
    AddSidebarEntry("Dev Tools", path.sidebarName, 1);
    AddWidget(path, "Popout Gfx Debugger", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("SohGfxDebugger"))
        .WindowName("GfxDebugger##SoH")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Gfx Debugger Window."));
}

} // namespace SohGui
