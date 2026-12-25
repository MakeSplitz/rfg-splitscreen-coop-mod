#pragma once
#include "common/patching/FunHook.h"
#include "common/Typedefs.h"
#include "rfg/Player.h"
#include "reconstructor/misc/GlobalState.h"
#include "reconstructor/functions/Functions.h"
#include "reconstructor/hooks/Camera.h"
#ifdef COMPILE_IN_PROFILER
#include "tracy/Tracy.hpp"
#endif

inline std::vector<void(__cdecl*)()> FrameCallbacks; //Game-thread callbacks registered by plugins
inline bool UpdateOtherPlayers = false; //Coop experiment, see IReconstructor::SetUpdateOtherPlayers
inline void(__cdecl* OtherPlayerUpdateCallback)(void* player, bool before) = nullptr; //See IReconstructor::SetOtherPlayerUpdateCallback
inline void(__cdecl* CameraFrameCallback)(bool before) = nullptr; //See IReconstructor::SetCameraFrameCallback
inline bool(__cdecl* OtherPlayerFilterCallback)(void* player) = nullptr; //See IReconstructor::SetOtherPlayerFilterCallback
inline void(__cdecl* ControlsFrameCallback)() = nullptr; //See IReconstructor::SetControlsFrameCallback
inline void(__cdecl* LocalPlayerUpdateCallback)(bool before) = nullptr; //See IReconstructor::SetLocalPlayerUpdateCallback

//The game's per-frame control/input update (VA 0x6FB6A0). It runs before the player and camera updates of the frame.
FunHook<void()> ControlsDoFrame_hook
{
    0x2FB6A0,
    []()
    {
        if (auto cb = ControlsFrameCallback) cb();
        ControlsDoFrame_hook.CallTarget();
    }
};

FunHook<void()> CameraDoFrame_hook
{
    0x2DFEC0,
    []()
    {
        if (auto cb = CameraFrameCallback) cb(true);
        CameraDoFrame_hook.CallTarget();
        if (auto cb = CameraFrameCallback) cb(false);
    }
};

FunHook<void(player*)> PlayerDoFrame_hook
{
    0x6E6290,
    [](player* player)
    {
#ifdef COMPILE_IN_PROFILER
        ZoneScopedN("PlayerDoFrame");
#endif
        //This runs for every player object. Only the local player (game global, VA 0x3022874) is "the" player.
        //Other players (coop experiments) skip the game's player update: in single player it takes multiplayer paths that crash.
        struct player** localPtr = (struct player**)(GetGlobalState()->ModuleBase + 0x2C22874);
        struct player* local = *localPtr;
        if (local && player != local)
        {
            auto filter = OtherPlayerFilterCallback;
            if (UpdateOtherPlayers && (!filter || filter(player)))
            {
                //The game only fully updates the local player: impersonate it for the duration of this update.
                *localPtr = player;
                if (auto cb = OtherPlayerUpdateCallback) cb(player, true);
                PlayerDoFrame_hook.CallTarget(player);
                if (auto cb = OtherPlayerUpdateCallback) cb(player, false);
                *localPtr = local;
            }
            return;
        }

        if (GetGlobalState()->Player != player)
            GetGlobalState()->Player = player;

        //Todo: Provide a per-frame callback that stuff like CameraUpdate can be ran via. Sticking everything in this hook isn't sustainable
        //Update camera
        CameraUpdate();
        for (auto callback : FrameCallbacks)
            callback();

        if (auto cb = LocalPlayerUpdateCallback) cb(true);
        PlayerDoFrame_hook.CallTarget(player);
        if (auto cb = LocalPlayerUpdateCallback) cb(false);
    }
};