// Static CRT so a fresh PC can launch the game.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

static int report(const wchar_t* text, DWORD code)
{
    std::wstring msg = std::wstring(text) + L"\n\nWindows " + std::to_wstring(code);
    MessageBoxW(nullptr, msg.c_str(), L"Sillage", MB_OK | MB_ICONERROR);
    return 1;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int)
{
    wchar_t path[32768];
    DWORD size = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    if (!size || size >= ARRAYSIZE(path))
        return report(L"Cannot locate Sillage.\nImpossible de localiser Sillage.", GetLastError());
    std::wstring root(path, size);
    root.resize(root.find_last_of(L'\\') + 1);
    const std::wstring exe = root + L"Sillage\\Binaries\\Win64\\Sillage-Win64-Shipping.exe";
    // Preserve the Unreal project argument and Steam/QA arguments without a shell.
    std::wstring command = L"\"" + exe + L"\" Sillage " + args;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION child{};
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE,
                        0, nullptr, root.c_str(), &startup, &child))
        return report(L"Extract the entire ZIP before opening Sillage.exe.\n"
                      L"Extrais le ZIP au complet avant de lancer Sillage.exe.", GetLastError());
    CloseHandle(child.hThread);
    DWORD result = 1;
    if (WaitForSingleObject(child.hProcess, INFINITE) == WAIT_OBJECT_0)
        GetExitCodeProcess(child.hProcess, &result);
    CloseHandle(child.hProcess);
    if (result == 0xC0000135 || result == 0xC000007B)
        return report(L"Missing or invalid DLL. Extract the full ZIP and check Windows components.\n"
                      L"DLL absente ou invalide. Extrais le ZIP au complet et vérifie les composants Windows.", result);
    return static_cast<int>(result);
}
