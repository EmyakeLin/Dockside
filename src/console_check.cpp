// Run as BozhouTerm's only child in a fresh test tab. Query the console's
// current SGR attributes (DECRQSS), without hardcoding the user's palette.
#include <windows.h>
#include <cstdio>
#include <string>
#include <algorithm>

static void put(const std::string& value) {
    DWORD written;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), value.data(), DWORD(value.size()), &written, nullptr);
}
static std::string sgr(HANDLE input, const std::string& code) {
    put("\x1b[0;" + code + "m  泊舟  Color " + code + "  \x1bP$qm\x1b\\");
    const auto end = GetTickCount64() + 1000;
    std::string data;
    while (GetTickCount64() < end && data.size() < 160) {
        if (WaitForSingleObject(input, 40) != WAIT_OBJECT_0)
            continue;
        INPUT_RECORD event;
        DWORD got = 0;
        if (!ReadConsoleInputW(input, &event, 1, &got) || !got)
            break;
        if (event.EventType != KEY_EVENT || !event.Event.KeyEvent.bKeyDown)
            continue;
        auto ch = event.Event.KeyEvent.uChar.UnicodeChar;
        if (ch > 0 && ch < 128)
            data.push_back(char(ch));
        auto a = data.find("\x1bP1$r"), b = data.find("m\x1b\\");
        if (a != std::string::npos && b != std::string::npos && b > a + 5) {
            auto v = data.substr(a + 5, b - a - 5);
            if (v.find_first_not_of("0123456789:;") == std::string::npos)
                return v;
        }
    }
    return {};
}
int wmain(int argc, wchar_t** argv) {
    if (argc != 2)
        return 2;
    auto in = GetStdHandle(STD_INPUT_HANDLE);
    DWORD orig = 0, mode = 0, err = 0;
    if (!GetConsoleMode(in, &orig) || !SetConsoleMode(in, ENABLE_VIRTUAL_TERMINAL_INPUT) ||
        !GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode) ||
        !GetConsoleMode(GetStdHandle(STD_ERROR_HANDLE), &err))
        return 3;
    auto file = _wfopen(argv[1], L"wb");
    if (!file)
        return 4;
    auto env = [](const wchar_t* name, const wchar_t* expected = L"") {
        wchar_t buf[100]{};
        GetEnvironmentVariableW(name, buf, 100);
        return !wcscmp(buf, expected);
    };
    bool ok = !env(L"WT_SESSION") && env(L"TERM", L"xterm-256color") && env(L"COLORTERM", L"truecolor") &&
              env(L"NO_COLOR") && env(L"NODE_DISABLE_COLORS") && env(L"FORCE_COLOR") &&
              env(L"CLICOLOR", L"1") && (mode & 4) && (err & 4) && GetConsoleOutputCP() == 65001 &&
              GetConsoleCP() == 65001;
    fprintf(file, "environment=%d wt=%d out=%lu err=%lu cp=%u\n", ok, !env(L"WT_SESSION"), mode, err,
            GetConsoleOutputCP());
    for (std::string code : {"31", "92", "38;5;202", "38;2;37;141;219"}) {
        auto reply = sgr(in, code);
        put("\x1b[0m\r\n");
        fprintf(file, "%s => %s\n", code.c_str(), reply.c_str());
        std::replace(reply.begin(), reply.end(), ':', ';');
        if (auto i = reply.find("2;;"); i != std::string::npos)
            reply.erase(i + 1, 1);
        ok = ok && (reply == code || reply == "0;" + code);
    }
    SetConsoleMode(in, orig);
    fprintf(file, "%s\n", ok ? "PASS" : "FAIL");
    fclose(file);
    return ok ? 0 : 1;
}
