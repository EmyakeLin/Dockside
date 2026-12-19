#include "tools.h"
#include "domain.h"
#include <appmodel.h>

namespace desk {
using Phase = ToolStage;
const QList<ToolSpec>& Toolchain::specs() {
    // These hashes pin the official x64 payloads. Network metadata is never executed.
    static const QList<ToolSpec> packages{
        {Tool::Terminal,
         "Windows Terminal",
         "1.25.3521.0",
         "Microsoft",
         "terminal-1.25.3521.0",
         "terminal-1.25.3521.0/wt.exe",
         {"https://github.com/microsoft/terminal/releases/download/v1.25.3521.0/"
          "Microsoft.WindowsTerminal_1.25.3521.0_x64.zip"},
         "cb1628dab101d77713bbe180d53fdb8b47caedb42172cc0c4e02f45658091d21",
         12213795},
        {Tool::Codex,
         "Codex CLI",
         "0.179.0",
         "OpenAI",
         "codex-0.179.0",
         "bin/codex.exe",
         {"https://releases.openai.com/codex/releases/0.179.0/codex-package-x86_64-pc-windows-msvc.tar.gz",
          "https://github.com/openai/codex/releases/download/rust-v0.179.0/"
          "codex-package-x86_64-pc-windows-msvc.tar.gz"},
         "8de841b1c6a3615a95f573ea20825d8b1f7f3c545a8dc6ebc5c1e0fcb0c1cf16",
         207424517},
        {Tool::Antigravity,
         "Antigravity CLI",
         "1.6.1",
         "Google",
         "agy-1.6.1",
         "agy.exe",
         {"https://storage.googleapis.com/antigravity-public/antigravity-cli/1.6.1-5833254750781440/"
          "windows-x64/cli_windows_x64.exe"},
         "d198efc2f2b164e5f8662646967354df2ff73f7d36180ff4d5d9833a2190060b",
         325098784}};
    return packages;
}
namespace {
Str base() {
    return QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../runtime");
}
Str root(const ToolSpec& spec) {
    return base() + "/" + spec.folder;
}
Str windowsProgram(Str name) {
    wchar_t dir[MAX_PATH + 1]{};
    if (!GetSystemDirectoryW(dir, MAX_PATH))
        return {};
    return Str::fromWCharArray(dir) + "\\" + name;
}
Str storeApp(const wchar_t* family, const Str& file) {
    UINT32 count = 0, len = 0;
    if (GetPackagesByPackageFamily(family, &count, nullptr, &len, nullptr) != ERROR_INSUFFICIENT_BUFFER)
        return {};
    std::vector<wchar_t> buffer(len);
    std::vector<PWSTR> names(count);
    if (GetPackagesByPackageFamily(family, &count, names.data(), &len, buffer.data()) != ERROR_SUCCESS)
        return {};
    for (auto n : names) {
        wchar_t dir[4096];
        UINT32 size = 4096;
        if (GetPackagePathByFullName(n, &size, dir) == ERROR_SUCCESS) {
            auto v = Str::fromWCharArray(dir) + "/" + file;
            if (QFileInfo(v).isFile())
                return v;
        }
    }
    return {};
}
Str systemTool(Tool id) {
#ifdef BOZHOU_CHECKS
    if (qEnvironmentVariableIsSet("BOZHOU_TEST_NO_SYSTEM"))
        return {};
#endif
    Str name = id == Tool::Terminal ? "wt.exe" : id == Tool::Codex ? "codex.exe" : "agy.exe";
    auto path = QStandardPaths::findExecutable(name);
    if (!path.isEmpty())
        return path;
    const auto local = qEnvironmentVariable("LOCALAPPDATA");
    auto links = local + "/Microsoft/WinGet/Links/";
    if (id == Tool::Terminal) {
        for (auto x : {local + "/Microsoft/WindowsApps/wt.exe", links + name})
            if (QFileInfo(x).isFile())
                return x;
        return storeApp(L"Microsoft.WindowsTerminal_8wekyb3d8bbwe", "WindowsTerminal.exe");
    }
    if (id == Tool::Antigravity) {
        for (auto x : {local + "/agy/bin/agy.exe", links + name})
            if (QFileInfo(x).isFile())
                return x;
        return {};
    }
    auto npm = qEnvironmentVariable("APPDATA") + "/npm/node_modules/@openai/codex/";
    auto vendor = npm + "node_modules/@openai/codex-win32-x64/vendor/x86_64-pc-windows-msvc/";
    for (auto x :
         {local + "/Programs/OpenAI/Codex/bin/codex.exe", links + name,
          QDir::homePath() + "/.codex/packages/standalone/current/bin/codex.exe", vendor + "bin/codex.exe",
          vendor + "codex/codex.exe", npm + "vendor/x86_64-pc-windows-msvc/codex/codex.exe"})
        if (QFileInfo(x).isFile())
            return x;
    return storeApp(L"OpenAI.Codex_2p2nqsd0c76g0", "app/resources/codex.exe");
}
bool complete(const ToolSpec& p, const Str& dir) {
    QStringList files{p.executable};
    if (p.id == Tool::Terminal)
        files << "terminal-1.25.3521.0/WindowsTerminal.exe" << "terminal-1.25.3521.0/OpenConsole.exe";
    if (p.id == Tool::Codex)
        files << "codex-package.json" << "bin/codex-code-mode-host.exe" << "bin/codex-exec-server.exe"
              << "codex-path/rg.exe" << "codex-resources/codex-command-runner.exe"
              << "codex-resources/codex-windows-sandbox-setup.exe";
    for (auto& f : files)
        if (QFileInfo(dir + "/" + f).size() <= 0)
            return false;
    return true;
}
bool managed(const ToolSpec& p) {
    QFile f(root(p) + "/.bozhou");
    return f.open(QIODevice::ReadOnly) && f.read(80).trimmed() == p.digest;
}
bool cancelled() {
    return QThread::currentThread()->isInterruptionRequested();
}
int run(const Str& exe, const QStringList& args, int timeout, std::function<void()> pulse = {},
        QByteArray* out = nullptr) {
    if (exe.isEmpty() || cancelled())
        return -1;
    QProcess task;
    task.setCreateProcessArgumentsModifier(
        [](QProcess::CreateProcessArguments* a) { a->flags |= CREATE_NO_WINDOW; });
    task.setWorkingDirectory(QCoreApplication::applicationDirPath());
    task.setProcessChannelMode(QProcess::MergedChannels);
    task.start(exe, args);
    if (!task.waitForStarted(8000))
        return -1;
    task.closeWriteChannel();
    QElapsedTimer elapsed;
    elapsed.start();
    while (!task.waitForFinished(180) && task.state() != QProcess::NotRunning) {
        if (cancelled() || elapsed.elapsed() > timeout) {
            task.kill();
            task.waitForFinished(3000);
            return -2;
        }
        if (pulse)
            pulse();
    }
    if (out)
        *out = task.readAll().left(512);
    return task.exitStatus() == QProcess::NormalExit ? task.exitCode() : -1;
}
bool probe(Tool id, const Str& path, Str& version) {
    if (path.isEmpty())
        return false;
    // wt --version may show a modal popup. Verify its executable/alias without creating a window.
    if (id == Tool::Terminal)
        return GetFileAttributesW(winPath(path).toStdWString().c_str()) != INVALID_FILE_ATTRIBUTES;
    QByteArray result;
    if (run(path, {"--version"}, 15000, {}, &result) != 0)
        return false;
    static QRegularExpression number(R"(\b\d+\.\d+\.\d+(?:-[a-zA-Z0-9.]+)?)");
    version = number.match(QString::fromUtf8(result)).captured();
    return !version.isEmpty();
}
bool verify(const ToolSpec& spec, const Str& file) {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly) || f.size() != spec.bytes)
        return false;
    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (!f.atEnd()) {
        const auto part = f.read(1024 * 1024);
        if (cancelled() || part.isEmpty())
            return false;
        hash.addData(part);
    }
    return hash.result().toHex() == spec.digest;
}
Str install(const ToolSpec& p, const Toolchain::Feedback& update) {
    if (!QFileInfo(windowsProgram("curl.exe")).isFile())
        return "未找到 Windows 自带的 curl.exe";
    if (p.id != Tool::Antigravity && !QFileInfo(windowsProgram("tar.exe")).isFile())
        return "未找到 Windows 自带的 tar.exe";
    if (QFileInfo::exists(root(p)) && !managed(p))
        return "目标目录已被占用，请检查 runtime 目录";
    QTemporaryDir temp(base() + "/.prepare-XXXXXX");
    if (!temp.isValid())
        return "无法写入安装目录，请检查文件权限";
    const Str download = temp.filePath("payload");
    const Str unpack = temp.filePath("release");
    if (!QDir().mkpath(unpack))
        return "无法创建临时目录";
    bool ok = false;
    Str error;
    for (const auto& url : p.urls) {
        if (cancelled())
            return "已取消";
        update(p.id, {Phase::Download, p.host + " · 正在连接"});
        int code = -1;
#ifdef BOZHOU_CHECKS
        const auto cache = qEnvironmentVariable("BOZHOU_TEST_CACHE");
        if (!cache.isEmpty()) {
            auto from = cache + (p.id == Tool::Terminal ? "/terminal.zip"
                                 : p.id == Tool::Codex  ? "/codex.tar.gz"
                                                        : "/agy.exe");
            code = QFile::copy(from, download) ? 0 : -1;
        } else
#endif
        {
            code = run(windowsProgram("curl.exe"),
                       {"-q", "-fsSL", "--proto", "=https", "--proto-redir", "=https", "--connect-timeout",
                        "25", "--max-time", "1200", "--retry", "1", "--retry-delay", "2", "--max-filesize",
                        Str::number(p.bytes), "--output", download, url},
                       2450000, [&] {
                           auto n = QFileInfo(download).size();
                           update(p.id, {Phase::Download, p.host + " · 下载中", n});
                       });
        }
        if (code != 0) {
            error = Str("下载失败 (%1)，请检查网络和磁盘空间").arg(code);
            continue;
        }
        update(p.id, {Phase::Verify, "校验 SHA-256"});
        if (verify(p, download)) {
            ok = true;
            break;
        }
        return "校验不一致，已拒绝使用下载文件";
    }
    if (!ok || cancelled())
        return cancelled() ? "已取消" : error;
    update(p.id, {Phase::Extract, "安装并验证组件"});
    if (p.id == Tool::Antigravity) {
        if (!QFile::rename(download, unpack + "/agy.exe"))
            return "无法写入 Antigravity CLI";
    } else if (run(windowsProgram("tar.exe"), {"-xf", download, "-C", unpack}, 240000) != 0) {
        return "解压失败，请检查磁盘空间和 Windows 版本";
    }
    Str version;
    if (!complete(p, unpack) || !probe(p.id, unpack + "/" + p.executable, version))
        return "文件不完整或命令无法运行，请检查系统兼容性";
    if (cancelled())
        return "已取消";
    QSaveFile mark(unpack + "/.bozhou");
    if (!mark.open(QIODevice::WriteOnly) || mark.write(p.digest) != p.digest.size() || !mark.commit())
        return "无法记录组件版本";
    // Rename only our own, marked installation. Roll back if activation fails.
    QDir d;
    const bool replacing = QFileInfo::exists(root(p));
    const Str old = temp.filePath("previous");
    if (replacing && (!managed(p) || !d.rename(root(p), old)))
        return "请先关闭正在使用此组件的终端";
    if (!d.rename(unpack, root(p))) {
        if (replacing)
            d.rename(old, root(p));
        return "无法启用组件，请检查目录权限";
    }
    return {};
}
} // namespace
Str Toolchain::executable(Tool id) {
    const auto& p = specs().at(int(id));
    if (managed(p) && complete(p, root(p)))
        return winPath(root(p) + "/" + p.executable);
    return winPath(systemTool(id));
}
bool Toolchain::prepare(const QSet<Tool>& requested, const Feedback& update) {
    QDir().mkpath(base());
    QLockFile lock(base() + "/setup.lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock(10)) {
        for (auto& p : specs())
            update(p.id, {Phase::Failed, "请检查目录权限，或等待其他安装结束"});
        return false;
    }
    QList<ToolSpec> missing;
    for (const auto& p : specs()) {
        if (cancelled())
            return false;
        update(p.id, {Phase::Checking, "正在检测"});
        const auto path = executable(p.id);
        Str ver;
        if (probe(p.id, path, ver)) {
            bool own = managed(p) && complete(p, root(p));
            update(p.id, {Phase::Ready, (own ? Str("泊舟专用") : Str("已有安装")) +
                                            (ver.isEmpty() ? Str{} : "  ·  " + ver)});
        } else {
            missing << p;
            update(p.id, {Phase::Missing, path.isEmpty() ? "尚未安装" : "当前版本无法运行"});
        }
    }
    bool ready = true;
    for (const auto& p : missing) {
        if (!requested.contains(p.id)) {
            ready = false;
            continue;
        }
        if (cancelled())
            return false;
        const auto issue = install(p, update);
        if (!issue.isEmpty()) {
            ready = false;
            update(p.id, {Phase::Failed, issue});
        } else
            update(p.id, {Phase::Ready, "已安装  ·  " + p.version});
    }
    return ready;
}
int Toolchain::unattended(bool installAll) {
    QSet<Tool> selection;
    if (installAll)
        for (auto& p : specs())
            selection.insert(p.id);
    Json summary;
    bool ok = prepare(selection, [&](Tool id, ToolStatus status) {
        auto key = specs().at(int(id)).name;
        summary[key] = Json{{"ready", status.stage == Phase::Ready}, {"status", status.note}};
    });
    QSaveFile log(base() + "/setup-status.json");
    if (log.open(QIODevice::WriteOnly)) {
        log.write(QJsonDocument(summary).toJson());
        log.commit();
    }
    return ok ? 0 : 1;
}
} // namespace desk
