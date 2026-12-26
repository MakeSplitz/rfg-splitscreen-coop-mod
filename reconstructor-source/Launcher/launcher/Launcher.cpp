#include "common/Typedefs.h"
#include "common/windows/WindowsWrapper.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <bcrypt.h>
#include "UpdateCheck.h"
#pragma comment(lib, "bcrypt.lib")

bool InjectHostDll(PROCESS_INFORMATION& processInfo);

// Reconstructor and the co-op plugin patch the game at fixed addresses of one rfg.exe build: SyncFaction's Terraform
// Patch 1.07.5 (Unification). Any other exe (the unconverted Steam one) crashes at start with no message.
static const char* kSupportedRfgSha256 = "7a82d2d0f425af5e75d8ffbce12fac53eb5ca9cd812731ccf5a29697e906af0e";

// Lower case hex SHA-256 of a file, "" if it cannot be read.
static string FileSha256(const string& path)
{
    std::ifstream file(path, std::ios::binary);
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (!file || BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
        return "";
    string hex;
    if (BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0)
    {
        std::vector<char> buffer(1 << 20);
        while (file.read(buffer.data(), buffer.size()) || file.gcount() > 0)
            BCryptHashData(hash, (PUCHAR)buffer.data(), (ULONG)file.gcount(), 0);
        unsigned char digest[32];
        if (BCryptFinishHash(hash, digest, sizeof(digest), 0) == 0)
        {
            char text[65];
            for (int i = 0; i < 32; i++)
                snprintf(text + i * 2, 3, "%02x", digest[i]);
            hex = text;
        }
        BCryptDestroyHash(hash);
    }
    BCryptCloseAlgorithmProvider(alg, 0);
    return hex;
}

int main()
{
    //Todo: Make a gui for config / options. Maybe use dear imgui + directx, or use win32
    //Todo: De-hardcode this
#ifdef DEBUG_BUILD
    string rfgrPath = "D:/GOG/Games/Red Faction Guerrilla Re-Mars-tered/rfg.exe";
#else
    string rfgrPath = "./rfg.exe";
#endif
    std::future<string> newest = AskNewestVersion();
    string sha = FileSha256(rfgrPath);
    if (!sha.empty() && sha != kSupportedRfgSha256)
    {
        printf("rfg.exe is not the supported build (SHA-256 %s, expected %s).\n", sha.c_str(), kSupportedRfgSha256);
        int answer = MessageBoxA(nullptr,
            "This rfg.exe is not the version this mod is made for: the game would crash at start.\n\n"
            "Convert the game with SyncFaction (Terraform Patch 1.07.5, Unification), then start Launcher.exe again.\n\n"
            "Start anyway?",
            "Red Faction Guerrilla co-op", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (answer != IDYES)
            return 1;
    }

    if (WantsUpdate(newest))
        return 0;

    //Start RFGR in a suspended state to prepare it for injection
    PROCESS_INFORMATION processInfo;
    STARTUPINFO startupInfo;
    ZeroMemory(&startupInfo, sizeof(startupInfo));
    startupInfo.cb = sizeof(startupInfo);

    //Start rfg.exe process in suspended state
    printf("Starting rfg.exe in suspended state. Path = '%s'\n", rfgrPath.c_str());
    LPSTR commandLine = (LPSTR)"/RanWithReconstructor";
    BOOL result = CreateProcessA(rfgrPath.c_str(), commandLine, nullptr, nullptr, FALSE, CREATE_SUSPENDED,
        NULL, std::filesystem::path(rfgrPath).parent_path().string().c_str(), &startupInfo, &processInfo);

    if (result)
    {
        printf("Started rfg.exe in a suspended state...\n");
    }
    else
    {
        printf("Failed to start process for rfg.exe!\n");
        printf("Press any key to close...\n");
        std::string dummy;
        std::cin >> dummy;
        return 1;
    }

    //Inject host dll which will do the rest
    if (!InjectHostDll(processInfo))
    {
        printf("Press any key to close...\n");
        std::string dummy;
        std::cin >> dummy;
        return 1;
    }

    return 0;
}

bool InjectHostDll(PROCESS_INFORMATION& processInfo)
{
    //Info needed to inject host.dll into rfg.exed
#ifdef DEBUG_BUILD
    string hostDllPath = std::filesystem::current_path().string() + "/Host.dll";
#else
    string hostDllPath = std::filesystem::current_path().string() + "/Reconstructor/Host.dll";
#endif
    long hostDllPathSize = hostDllPath.length() + 1;
    HANDLE handle = processInfo.hProcess;

    //Allocate space for Host.dll in rfg.exe
    printf("Allocating space for Host.dll...\n");
    LPVOID myAlloc = VirtualAllocEx(handle, NULL, hostDllPathSize, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!myAlloc)
        throw std::runtime_error("Error! Failed to allocate space for Host.dll in rfg.exe");

    printf("Loading Host.dll into rfg.exe...\n");
    i32 writeResult = WriteProcessMemory(handle, myAlloc, hostDllPath.c_str(), hostDllPathSize, 0);
    if (writeResult == 0)
        throw std::runtime_error("Error! Failed to write Host.dll to rfg.exe");

    //Start thread in rfg.exe to launch Host.dll DllMain
    printf("Starting host thread...\n");
    DWORD remoteThreadId;
    LPTHREAD_START_ROUTINE addrLoadLibrary = (LPTHREAD_START_ROUTINE)GetProcAddress(LoadLibraryA("kernel32"), "LoadLibraryA");
    HANDLE ThreadReturn = CreateRemoteThread(handle, NULL, 0, addrLoadLibrary, myAlloc, 0, &remoteThreadId);
    if (ThreadReturn != NULL)
    {
        printf("Started host thread. Launcher exiting.\n");
        return true;
    }
    else
    {
        printf("Error! Failed to create remote thread to launch Host.dll in rfg.exe\n");
        return false;
    }
}