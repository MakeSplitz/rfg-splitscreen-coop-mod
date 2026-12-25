#pragma once
#include <string>
#include "gui/OverlayGuis.h"
#include "hooks/WndProc.h"

//Alias for callback function pointer types
using ImGuiCallbackFunc = void(__cdecl*)();
using OverlayCallbackFunc = void(__cdecl*)();
using PrimitiveDrawCallbackFunc = void(__cdecl*)();
using GuiUpdateFunction = void(*)(bool* open);
using FrameCallbackFunc = void(__cdecl*)(); //Runs on the game thread once per player_do_frame

//Forward declarations so we're not forcing other plugins to include things til they need them
struct ImGuiContext;
class Reconstructor_GlobalState;
namespace rfg
{
    class RfgFunctions;
}

//Function interface exposed by main Reconstructor plugin. Used for cross-plugin interaction
class IReconstructor
{
public:
    Reconstructor_GlobalState* (*GetGlobalState)() = nullptr;
    rfg::RfgFunctions* (*GetRfgFunctions)() = nullptr;
    ImGuiContext* (*GetImGuiContext)() = nullptr;
    void (*RegisterPrimitiveDrawCallback)(PrimitiveDrawCallbackFunc callback) = nullptr;
    void (*RemovePrimitiveDrawCallback)(PrimitiveDrawCallbackFunc callback) = nullptr;
    void (*RegisterGui)(GuiBase* gui) = nullptr;
    void (*RemoveGui)(GuiBase* gui) = nullptr;
    void (*AddWndProcCallback)(WndProcCallbackFunction callback) = nullptr;
    void (*ActivateFreeCamera)() = nullptr;
    void (*DeactivateFreeCamera)() = nullptr;
    void (*ToggleFreeCamera)() = nullptr;
    void (*ShowHud)() = nullptr;
    void (*HideHud)() = nullptr;
    void (*ToggleHud)() = nullptr;
    void (*ShowFog)() = nullptr;
    void (*HideFog)() = nullptr;
    void (*ToggleFog)() = nullptr;
    void (*RegisterFrameCallback)(FrameCallbackFunc callback) = nullptr;
    void (*RemoveFrameCallback)(FrameCallbackFunc callback) = nullptr;
    //Coop experiment: when true, non-local player objects get the game's player update with the local player pointer temporarily set to them
    void (*SetUpdateOtherPlayers)(bool enabled) = nullptr;
    //Called right before (before=true) and after (before=false) the game's update of a non-local player, while it impersonates the local player
    void (*SetOtherPlayerUpdateCallback)(void(__cdecl* callback)(void* player, bool before)) = nullptr;
    //Called right before (before=true) and after (before=false) the game's camera update (camera_do_frame, VA 0x6DFEC0)
    void (*SetCameraFrameCallback)(void(__cdecl* callback)(bool before)) = nullptr;
    //Coop: return false to skip the update of a non-local player (e.g. a removed one)
    void (*SetOtherPlayerFilterCallback)(bool(__cdecl* callback)(void* player)) = nullptr;
    //Called right before the game's control/input update (VA 0x6FB6A0), which runs before the player and camera updates
    void (*SetControlsFrameCallback)(void(__cdecl* callback)()) = nullptr;
    //Called at the end of each rendered frame, before the overlay is drawn: ID3D11DeviceContext* and the back buffer's ID3D11RenderTargetView*
    void (*SetEndFrameCallback)(void(__cdecl* callback)(void* context, void* backBufferRtv)) = nullptr;
    //Called right before (before=true) and after (before=false) the game's update of the local player
    void (*SetLocalPlayerUpdateCallback)(void(__cdecl* callback)(bool before)) = nullptr;
};