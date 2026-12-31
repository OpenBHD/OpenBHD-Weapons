#define NOMINMAX
#include "files.hpp"
#include "build.hpp"
#include <iostream>
#include <shlobj.h>

constexpr char original[] = "d4532e34c9a61ef656a5d5a3f2c72617a7ae92a95c5584b4db07ad92ad65f05b";
#include "session.hpp"

static bool needed(const path &file) {
    const auto name = lower(file.filename().wstring());
    if (path(name).extension() == L".sav")
        return true;
    for (const auto *item : {L"dfbhd.exe", L"dfv.cfg", L"assets.cd", L"version.txt",
                             L"ibrowse.cfg", L"startup.htm", L"startup.png", L"earlyerr.txt",
                             L"apiclient.dll", L"binkw32.dll", L"cmprssh1.dll", L"ibgl.dll",
                             L"ibrowse.dll", L"msvcrt.dll", L"exp1.pff", L"_files.pff", L"localres.pff",
                             L"med.pff", L"resource.pff", L"exp1.sbf", L"gamemus.sbf", L"menumus.sbf"})
        if (name == item)
            return true;
    return false;
}

static void install(const path &game, const path &output) {
    hashCheck(readFile(game / L"dfbhd.exe"), original, L"Select the original Team Sabre 1.4.0.20 installation.");
    check(fs::is_regular_file(game / L"dfvplr.sav") && fs::is_regular_file(game / L"dfv.cfg"),
          L"Create a player profile in the original game first.");
    check(!fs::exists(output), L"Choose a new folder. Existing installations are never replaced.");
    check(fs::space(output.parent_path()).available >= 3000ull * 1024 * 1024,
          L"Allow 3 GB of free space.");
    const path stage = output.parent_path() / (L"Weapons-" + std::to_wstring(GetCurrentProcessId()) +
                                               L"-" + std::to_wstring(GetTickCount64()));
    check(fs::create_directory(stage), L"Cannot create a working directory.");
    try {
        std::wcout << L"Copying game files..." << std::endl;
        for (const auto &item : fs::directory_iterator(game)) {
            if (needed(item.path()) && item.is_regular_file()) {
                ordinary(item.path());
                sessionCopy(item.path(), stage / item.path().filename());
            }
        }
        std::wcout << L"Preparing models, animations and textures..." << std::endl;
        sights::prepareCopies(stage, sights::Weapons, [](unsigned, const wstring &) {});
        sights::Controls{}.start(stage);
        check(MoveFileW(stage.c_str(), output.c_str()), L"Could not publish the game folder.");
    } catch (...) {
        std::error_code ec;
        fs::remove_all(stage, ec);
        throw;
    }
}

static path browse(const wchar_t *prompt) {
    BROWSEINFOW options{};
    options.lpszTitle = prompt;
    options.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    auto folder = SHBrowseForFolderW(&options);
    if (!folder)
        return {};
    wchar_t selected[MAX_PATH]{};
    bool ok = SHGetPathFromIDListW(folder, selected);
    CoTaskMemFree(folder);
    check(ok, L"Choose a local directory.");
    return selected;
}

int wmain(int argc, wchar_t **argv) {
    const bool interactive = argc == 1;
    try {
        path game, dest;
        if (interactive) {
            check(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)), L"Cannot open the folder picker.");
            game = browse(L"Select the original game folder containing dfbhd.exe");
            if (game.empty())
                return 0;
            dest = browse(L"Choose where to create the OpenBHD Weapons folder. Allow 3 GB.");
            if (dest.empty())
                return 0;
            dest /= L"OpenBHD Weapons";
        } else if (argc == 3) {
            game = fs::absolute(argv[1]);
            dest = fs::absolute(argv[2]);
        } else {
            std::wcout << L"OpenBHD-Weapons.exe GAME_DIRECTORY NEW_DIRECTORY\n";
            return argc == 2 && wstring(argv[1]) == L"--help" ? 0 : 2;
        }
        install(game, dest);
        auto msg = L"Start the game with " + (dest / L"dfbhd.exe").wstring() +
                   L"\nHold right click to aim.";
        std::wcout << msg << std::endl;
        if (interactive)
            MessageBoxW(nullptr, msg.c_str(), L"OpenBHD Weapons", MB_OK | MB_ICONINFORMATION);
        return 0;
    } catch (const wstring &error) {
        std::wcerr << error << std::endl;
        if (interactive)
            MessageBoxW(nullptr, error.c_str(), L"OpenBHD Weapons", MB_OK | MB_ICONERROR);
    } catch (const std::exception &error) {
        std::cerr << error.what() << std::endl;
        if (interactive)
            MessageBoxW(nullptr, L"Build failed. Check permissions and disk space.", L"OpenBHD Weapons", MB_OK | MB_ICONERROR);
    }
    return 1;
}
