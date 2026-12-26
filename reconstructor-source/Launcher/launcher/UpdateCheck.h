#pragma once
#include "common/ModVersion.h"
#include "common/windows/WindowsWrapper.h"
#include <winhttp.h>
#include <shellapi.h>
#include <array>
#include <chrono>
#include <future>
#include <memory>
#include <regex>
#include <thread>
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "shell32.lib")

// "0.13-beta" -> { 0, 13, 0 }.
// shortcut: what follows the numbers is ignored, so 1.0 is not newer than 1.0-beta: compare it too when such a release exists.
static std::array<int, 3> VersionNumbers(const string& text)
{
    std::array<int, 3> v = { 0, 0, 0 };
    sscanf_s(text.c_str(), "%d.%d.%d", &v[0], &v[1], &v[2]);
    return v;
}

// The newest version with an installer in GitHub's list of releases, "" if there is none. Read from the links to the files: tags are typed by
// hand, and the list comes with or without spaces.
static string NewestVersion(const string& releases)
{
    static const std::regex link("/releases/download/[^\"/]+/RFG-Splitscreen-Coop-Installer-v([0-9][^\"/]*)\\.exe\"");
    string newest;
    for (std::sregex_iterator it(releases.begin(), releases.end(), link), end; it != end; ++it)
        if (VersionNumbers((*it)[1]) > VersionNumbers(newest))
            newest = (*it)[1];
    return newest;
}

// The public list of releases, "" without a connection. Nothing about the player or the PC is sent.
static string DownloadReleases()
{
    string text;
    HINTERNET session = WinHttpOpen(L"rfg-splitscreen-coop-launcher", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (session)
    {
        DWORD tls = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2; // not on by default on Windows 7
        WinHttpSetOption(session, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls, sizeof(tls));
    }
    HINTERNET site = session ? WinHttpConnect(session, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0) : nullptr;
    HINTERNET request = site ? WinHttpOpenRequest(site, L"GET", L"/repos/MakeSplitz/rfg-splitscreen-coop-mod/releases?per_page=10", nullptr,
        nullptr, nullptr, WINHTTP_FLAG_SECURE) : nullptr;
    DWORD status = 0, size = sizeof(status);
    if (request && WinHttpSendRequest(request, nullptr, 0, nullptr, 0, 0, 0) && WinHttpReceiveResponse(request, nullptr) &&
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &size, nullptr) && status == 200)
    {
        char buffer[8192];
        DWORD got = 0;
        while (text.size() < (4 << 20) && WinHttpReadData(request, buffer, sizeof(buffer), &got) && got)
            text.append(buffer, got);
    }
    for (HINTERNET h : { request, site, session })
        if (h)
            WinHttpCloseHandle(h);
    return text;
}

// Asked in the background as the launcher starts; the game never waits long for the answer.
static std::future<string> AskNewestVersion()
{
    auto answer = std::make_shared<std::promise<string>>();
    std::future<string> newest = answer->get_future();
    std::thread([answer] { answer->set_value(NewestVersion(DownloadReleases())); }).detach(); // ends with the launcher
    return newest;
}

// Tells about a newer version, once a day at most. True: the player went to get it, do not start the game.
static bool WantsUpdate(std::future<string>& answer)
{
    if (answer.wait_for(std::chrono::seconds(3)) != std::future_status::ready)
        return false;
    const string newest = answer.get();
    if (VersionNumbers(newest) <= VersionNumbers(COOP_VERSION))
        return false;
    char ini[MAX_PATH] = "", refused[64] = "", now[64] = ""; // the co-op plugin's file: the installer keeps it
    GetFullPathNameA("Reconstructor\\Plugins\\CoopTools_progress.ini", MAX_PATH, ini, nullptr);
    GetPrivateProfileStringA("update", "refused", "", refused, sizeof(refused), ini);
    SYSTEMTIME day;
    GetLocalTime(&day);
    snprintf(now, sizeof(now), "%.20s %04d-%02d-%02d", newest.c_str(), day.wYear, day.wMonth, day.wDay);
    if (!strcmp(refused, now))
        return false;
    const string text = "Version " + newest + " of the splitscreen co-op mod is out. You have " COOP_VERSION ".\n\n"
        "Open the download page? The game will not start, so you can run the new installer.\n\n"
        "No: play now, and be told again tomorrow.";
    if (MessageBoxA(nullptr, text.c_str(), "Red Faction Guerrilla co-op", MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND) == IDYES)
        return (INT_PTR)ShellExecuteA(nullptr, "open", "https://github.com/MakeSplitz/rfg-splitscreen-coop-mod/releases", nullptr, nullptr, SW_SHOWNORMAL) > 32;
    WritePrivateProfileStringA("update", "refused", now, ini);
    return false;
}
