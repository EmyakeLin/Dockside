#include "runtime.h"
#include <appmodel.h>
namespace desk {
QStringList Native::base() {
    return {"-d", "Ubuntu-24.04", "--cd", "/opt/worktree-lab", "--exec", "/opt/worktree-lab/bozhou.sh"};
}
static Str systemFile(Str name) {
    wchar_t dst[MAX_PATH + 1]{};
    GetSystemDirectoryW(dst, MAX_PATH);
    return Str::fromWCharArray(dst) + "\\" + name;
}
quintptr Native::handle(const Session& s) {
    struct Lookup {
        Str tag;
        HWND w;
    };
    Lookup l{"#" + s.token.left(6), nullptr};
    EnumWindows(
        [](HWND hw, LPARAM p) -> BOOL {
            auto& l = *reinterpret_cast<Lookup*>(p);
            if (!IsWindowVisible(hw) || GetWindow(hw, GW_OWNER))
                return TRUE;
            wchar_t buf[1024];
            int n = GetWindowTextW(hw, buf, 1024);
            if (n < 7 || !Str::fromWCharArray(buf, n).contains(l.tag))
                return TRUE;
            DWORD pid;
            GetWindowThreadProcessId(hw, &pid);
            auto app = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
            DWORD size = 1024;
            bool ok = app && QueryFullProcessImageNameW(app, 0, buf, &size) &&
                      Str::fromWCharArray(buf).endsWith("\\WindowsTerminal.exe", Qt::CaseInsensitive);
            if (app)
                CloseHandle(app);
            if (ok) {
                l.w = hw;
                return FALSE;
            }
            return TRUE;
        },
        LPARAM(&l));
    return quintptr(l.w);
}
static HANDLE sessionEvent(Str token, DWORD mode) {
    return OpenEventW(mode, FALSE, (L"Local\\Bozhou.Terminal." + token.toStdWString()).c_str());
}
bool Native::alive(const Session& s) {
    auto h = sessionEvent(s.token, SYNCHRONIZE);
    if (h) {
        CloseHandle(h);
        return true;
    }
    return !s.handle && QDateTime::currentSecsSinceEpoch() - s.started < 9;
}
bool Native::focus(quintptr h, bool minimize) {
    HWND w = (HWND)h;
    if (!IsWindow(w))
        return false;
    if (minimize) {
        ShowWindowAsync(w, SW_MINIMIZE);
        return true;
    }
    if (IsIconic(w))
        ShowWindow(w, SW_RESTORE);
    if (SetForegroundWindow(w) || GetForegroundWindow() == w)
        return true;
    FLASHWINFO flash{sizeof(FLASHWINFO), w, FLASHW_TRAY, 2, 0};
    FlashWindowEx(&flash);
    return false;
}
bool Native::close(const Session& s) {
    auto h = sessionEvent(s.token, EVENT_MODIFY_STATE);
    if (!h)
        return false;
    bool sent = SetEvent(h);
    CloseHandle(h);
    return sent;
}
void Native::tile(QList<quintptr> handles) {
    RECT r{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0);
    int cols = qMax(1, int(std::ceil(std::sqrt(double(handles.size())))));
    int rows = qMax(1, (int(handles.size()) + cols - 1) / cols);
    int w = (r.right - r.left) / cols, h = (r.bottom - r.top) / rows;
    for (int i = 0; i < handles.size(); i++) {
        HWND hw = (HWND)handles[i];
        if (!IsWindow(hw))
            continue;
        ShowWindow(hw, SW_RESTORE);
        SetWindowPos(hw, HWND_TOP, r.left + w * (i % cols), r.top + h * (i / cols), w, h, SWP_SHOWWINDOW);
    }
}
Str Native::binary(bool google) {
    auto name = google ? "agy.exe" : "codex.exe";
    Str executable = QStandardPaths::findExecutable(name);
    if (!executable.isEmpty())
        return winPath(executable);
    if (google) {
        auto v = qEnvironmentVariable("LOCALAPPDATA") + "/agy/bin/agy.exe";
        return QFileInfo(v).isFile() ? winPath(v) : Str{};
    }
    auto family = L"OpenAI.Codex_2p2nqsd0c76g0";
    UINT32 count = 0, len = 0;
    if (GetPackagesByPackageFamily(family, &count, nullptr, &len, nullptr) == ERROR_INSUFFICIENT_BUFFER) {
        std::vector<wchar_t> buffer(len);
        std::vector<PWSTR> names(count);
        if (GetPackagesByPackageFamily(family, &count, names.data(), &len, buffer.data()) ==
            ERROR_SUCCESS) {
            for (auto n : names) {
                wchar_t dir[4096];
                UINT32 size = 4096;
                if (GetPackagePathByFullName(n, &size, dir) == ERROR_SUCCESS) {
                    auto v = Str::fromWCharArray(dir) + "\\app\\resources\\codex.exe";
                    if (QFileInfo(v).exists())
                        return v;
                }
            }
        }
    }
    return {};
}
QProcessEnvironment Native::environment(const Account& a) {
    auto env = QProcessEnvironment::systemEnvironment();
    if (!a.primary()) {
        auto home = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../profiles/" + a.id);
        QDir().mkpath(home);
        env.insert("CODEX_HOME", winPath(home));
    }
    for (auto key : {"CODEX_THREAD_ID", "CODEX_INTERNAL_ORIGINATOR_OVERRIDE", "CODEX_CI",
                     "CODEX_MANAGED_BY_NPM", "CODEX_SANDBOX_NETWORK_DISABLED"})
        env.remove(key);
    return env;
}
qint64 Native::terminal(const QStringList& opts, const Account& account, const Str& token) {
    auto wt = QStandardPaths::findExecutable("wt.exe");
    if (wt.isEmpty())
        wt = qEnvironmentVariable("LOCALAPPDATA") + "/Microsoft/WindowsApps/wt.exe";
    auto local = account.host();
    auto exe = local ? binary(account.google()) : systemFile("wsl.exe");
    if (exe.isEmpty())
        return 0;
    Str home = local && !account.primary() ? environment(account).value("CODEX_HOME") : "-";
    auto dir = winPath(local && QFileInfo(account.folder).isDir() ? account.folder
                                                                : QCoreApplication::applicationDirPath());
    auto safeName = account.name;
    safeName.replace(QRegularExpression(R"([;\"\x00-\x1f])"), "_");
    auto title = safeName + "   ·   " + (local ? "Windows" : "Docker") + "   #" + token.left(6);
    auto bridge = winPath(QCoreApplication::applicationDirPath() + "/BozhouTerm.exe");
    QStringList args = {
        "-w", "new",  "new-tab", "--title", title, "--suppressApplicationTitle", "--startingDirectory",
        dir,  bridge, token,     home,      exe};
    if (!local)
        args += base();
    args += opts;
    for (auto& v : args)
        if (v.contains(';') || v.contains('"') || v.contains('\n') || v.contains('\r'))
            return 0;
    QProcess process;
    process.setProgram(wt);
    process.setArguments(args);
    process.setCreateProcessArgumentsModifier(
        [](QProcess::CreateProcessArguments* a) { a->flags |= CREATE_NO_WINDOW; });
    qint64 id = 0;
    return process.startDetached(&id) ? qMax<qint64>(1, id) : 0;
}
void Transport::request(QStringList args, std::function<void(Reply)> then, bool limits,
                        const Account* local) {
    auto p = new QProcess(this);
    if (local) {
        auto exe = Native::binary(local->google());
        if (exe.isEmpty()) {
            p->deleteLater();
            then({29, {}});
            return;
        }
        p->setProcessEnvironment(Native::environment(*local));
        p->setWorkingDirectory(QCoreApplication::applicationDirPath());
        p->setProgram(exe);
        p->setArguments(args);
    } else {
        p->setProgram(systemFile("wsl.exe"));
        p->setArguments(Native::base() + args);
    }
    p->setCreateProcessArgumentsModifier(
        [](QProcess::CreateProcessArguments* a) { a->flags |= CREATE_NO_WINDOW; });
    auto buffer = std::make_shared<QByteArray>();
    auto finish = [p, buffer, then](int c) {
        if (p->property("done").toBool())
            return;
        p->setProperty("done", true);
        auto payload = *buffer;
        p->deleteLater();
        then({c, payload});
    };
    auto read = [p, buffer, limits]() {
        if (!limits) {
            buffer->append(p->readAllStandardOutput());
            return;
        }
        while (p->canReadLine()) {
            auto row = QJsonDocument::fromJson(p->readLine()).object();
            int id = row["id"].toInt(-1);
            if (id == 1) {
                p->write("{\"method\":\"initialized\"}\n{\"id\":2,\"method\":\"account/rateLimits/"
                         "read\",\"params\":{}}\n");
            } else if (id == 2) {
                auto r = row["result"].toObject()["rateLimits"].toObject();
                *buffer = QJsonDocument(r).toJson(QJsonDocument::Compact);
                p->closeWriteChannel();
            }
        }
    };
    connect(p, &QProcess::readyReadStandardOutput, p, read);
    connect(p, &QProcess::readyReadStandardError, p, [p] { p->readAllStandardError(); });
    connect(p, &QProcess::started, p, [p, limits] {
        if (limits)
            p->write("{\"id\":1,\"method\":\"initialize\",\"params\":{\"clientInfo\":{\"name\":\"bozhou\","
                     "\"version\":\"1\"}}}\n");
        else
            p->closeWriteChannel();
    });
    connect(p, &QProcess::finished, p, [read, finish](int c, QProcess::ExitStatus) {
        read();
        finish(c);
    });
    connect(p, &QProcess::errorOccurred, p, [finish, host = bool(local)](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            finish(host ? 29 : 30);
    });
    QTimer::singleShot(125000, p, [p] {
        if (p->state() != QProcess::NotRunning)
            p->kill();
    });
    p->start();
}
} // namespace desk
