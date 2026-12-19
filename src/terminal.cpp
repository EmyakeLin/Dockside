// Console-side companion. The Windows Terminal tab is the console owner.
// Lifetime is scoped to this tab's job. No machine-wide process termination.
#include <windows.h>
#include <string>
#include <cwctype>
#include <cstdio>
static BOOL WINAPI control(DWORD reason) {
    return reason == CTRL_C_EVENT || reason == CTRL_BREAK_EVENT;
}
static std::wstring quoted(const std::wstring& v) {
    if (!v.empty() && v.find_first_of(L" \t\n\v\"") == std::wstring::npos)
        return v;
    std::wstring out = L"\"";
    int slash = 0;
    for (auto ch : v) {
        if (ch == L'\\') {
            ++slash;
            continue;
        }
        if (ch == L'"')
            out.append(slash + 1, L'\\');
        out.append(slash, L'\\');
        slash = 0;
        out += ch;
    }
    out.append(2 * slash, L'\\');
    return out + L"\"";
}

// Only the interactive child inherits these changes. Leave redirected output
// and the desktop app's background JSON probes alone.
static bool enableVT(DWORD stream) {
    auto h = GetStdHandle(stream);
    DWORD mode = 0;
    return GetConsoleMode(h, &mode) &&
           SetConsoleMode(h, mode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}

static void configureConsole() {
    const bool output = enableVT(STD_OUTPUT_HANDLE);
    enableVT(STD_ERROR_HANDLE);
    if (!output)
        return;
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    for (auto name : {L"NO_COLOR", L"NODE_DISABLE_COLORS"})
        SetEnvironmentVariableW(name, nullptr);
    // Don't force colour into programs that decide based on their own pipes.
    for (auto name : {L"FORCE_COLOR", L"CLICOLOR_FORCE", L"RUST_LOG_STYLE"}) {
        wchar_t value[32]{};
        const auto n = GetEnvironmentVariableW(name, value, 32);
        if (n < 32 &&
            (!n || !wcscmp(value, L"0") || !_wcsicmp(value, L"false") || !_wcsicmp(value, L"never")))
            SetEnvironmentVariableW(name, nullptr);
    }
    SetEnvironmentVariableW(L"TERM", L"xterm-256color");
    SetEnvironmentVariableW(L"COLORTERM", L"truecolor");
    SetEnvironmentVariableW(L"CLICOLOR", L"1");
}

int wmain(int argc, wchar_t** argv) {

    if (argc < 5)
        return 2;
    std::wstring token = argv[1];
    if (token.size() != 10 || token.find_first_not_of(L"0123456789abcdef") != token.npos)
        return 2;
    std::wstring key = L"Local\\Bozhou.Terminal." + token;
    auto stop = CreateEventW(nullptr, TRUE, FALSE, key.c_str());
    if (!stop || GetLastError() == ERROR_ALREADY_EXISTS)
        return 3;
    configureConsole();
    if (std::wstring(argv[2]) != L"-")
        SetEnvironmentVariableW(L"CODEX_HOME", argv[2]);
    for (auto k : {L"CODEX_THREAD_ID", L"CODEX_CI", L"CODEX_INTERNAL_ORIGINATOR_OVERRIDE",
                   L"CODEX_SANDBOX_NETWORK_DISABLED", L"CODEX_MANAGED_BY_NPM"})
        SetEnvironmentVariableW(k, nullptr);
    std::wstring command;
    for (int i = 3; i < argc; i++) {
        if (i > 3)
            command += L" ";
        command += quoted(argv[i]);
    }
    auto job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!job || !SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
        return 4;
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION child{};
    SetConsoleCtrlHandler(control, TRUE);
    if (!CreateProcessW(argv[3], command.data(), nullptr, nullptr, TRUE, CREATE_SUSPENDED, nullptr, nullptr,
                        &si, &child)) {
        std::fprintf(stderr, "Bozhou: Windows could not start the CLI (%lu).\n", GetLastError());
        Sleep(3400);
        return 5;
    }
    if (!AssignProcessToJobObject(job, child.hProcess)) {
        TerminateProcess(child.hProcess, 1);
        return 6;
    }

    ResumeThread(child.hThread);
    CloseHandle(child.hThread);
    HANDLE actions[] = {child.hProcess, stop};
    auto done = WaitForMultipleObjects(2, actions, FALSE, INFINITE);
    if (done == WAIT_OBJECT_0 + 1) {
        TerminateJobObject(job, 0);
        WaitForSingleObject(child.hProcess, 3500);
    }
    DWORD status = 0;
    GetExitCodeProcess(child.hProcess, &status);
    CloseHandle(child.hProcess);
    CloseHandle(job);
    CloseHandle(stop);

    if (done == WAIT_OBJECT_0 && status && status != 130 && status != 137 && status != 0xC000013A) {
        std::fprintf(stderr, "\nBozhou: CLI exited with code %lu.\n", status);
        Sleep(2400);
    }
    return 0;
}
