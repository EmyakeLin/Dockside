#include "runtime.h"
namespace desk {
QStringList Backend::args(const Account& a, Str verb, Str token) {
    return {verb, a.id, a.provider, a.lane, Str::number(a.memory), a.access, toLinux(a.folder), token};
}
Str Backend::error(int c) {
    switch (c) {
    case 29:
        return "本机 CLI 不可用，请前往设置检测与安装";
    case 30:
        return "Docker 尚未就绪，请检查 Ubuntu 与 Docker 服务";
    case 32:
        return "专用代理未能启动，请检查网络连接";
    case 33:
        return "工作目录不存在，或路径包含逗号";
    case 35:
        return "请在连接设置中检查代理端口";
    case 36:
        return "配置无效，请检查账号与容器参数";
    case 37:
        return "目标容器已退出，或由外部启动器管理";
    case 39:
        return "找不到原有登录卷，已停止操作";
    case 41:
        return "请先完成登录";
    case 124:
    case 42:
        return "查询超时，请检查代理";
    default:
        return "操作未完成，请检查 Docker 和代理连接";
    }
}
bool Backend::save(std::function<void(State&)> op) {
    if (!book.transact(state, op)) {
        notify("无法保存设置，已撤销这次修改");
        return false;
    }
    changed();
    return true;
}
bool Backend::init() {
    if (!book.load(state))
        return false;
    connect(&polling, &QTimer::timeout, this, [this] { scan(); });
    connect(&autofetch, &QTimer::timeout, this, [this] { sync(); });
    connect(&monitor, &QTimer::timeout, this, [this] { tick(); });
    monitor.start(1300);
    timers();
    if (state.prefs.autoRefresh)
        QTimer::singleShot(350, this, [this] { sync(); });
    return true;
}
void Backend::timers() {
    polling.stop();
    if (!state.local)
        polling.start(1000 * state.prefs.poll);
    autofetch.stop();
    if (state.prefs.quotaMinutes > 0)
        autofetch.start(state.prefs.quotaMinutes * 60000);
}
void Backend::switchTo(bool local) {
    if (state.local == local)
        return;
    state.local = local;
    timers();
    if (!local)
        scan();
    if (state.prefs.autoRefresh)
        for (const auto& a : std::as_const(state.accounts))
            if (a.host() == local && !a.hidden && QDateTime::currentSecsSinceEpoch() - a.updated > 180)
                sync(a.id);
    changed();
}
void Backend::refreshAfter() {
    for (int t : {400, 3800, 8500})
        QTimer::singleShot(t, this, [this] { scan(); });
}
void Backend::scan() {
    if (state.local || state.scanning)
        return;
    state.scanning = true;
    bus.request({"snapshot"}, [this](Reply r) {
        state.scanning = false;
        state.sampled = QDateTime::currentSecsSinceEpoch();
        if (r.code || !r.data.contains("READY|")) {
            state.engine = 0;
            changed();
            return;
        }
        QList<Container> n;
        for (auto line : Str::fromUtf8(r.data).split('\n')) {
            auto f = line.trimmed().split('|');
            if (f[0] == "READY" && f.size() >= 3) {
                state.port = f[1];
                state.docker = f[2];
                state.engine = 1;
            } else if (f[0] == "ROW" && f.size() >= 9) {
                auto name = f[1], role = f[6], id = f[7];
                if (role.isEmpty() || role == "<no value>") {
                    role = name.contains("-mcp-")      ? "mcp"
                           : name.startsWith("agent-") ? "external"
                                                       : "system";
                    id = name.startsWith("agent-") ? name.section('-', 1, 1) : name.section('-', 2, 2);
                }
                auto d = QDateTime::fromString(f[4].left(19) + "Z", Qt::ISODate).toLocalTime();
                n << Container{name,
                               id,
                               role,
                               f[5],
                               d.toString("HH:mm"),
                               f[8],
                               f[2].toDouble() / 1048576.,
                               int(f[3].toLongLong() / 1048576)};
            }
        }
        state.machines = n;
        changed();
    });
}
void Backend::tick() {
    bool update = false;
    QStringList refresh;
    for (int i = state.sessions.size() - 1; i >= 0; --i) {
        auto& w = state.sessions[i];
        if (Native::alive(w)) {
            auto h = Native::handle(w);
            if (w.handle != h) {
                w.handle = h;
                update = true;
            }
        } else {
            if (w.mode == "login")
                refresh << w.account;
            else if (w.mode == "proxy") {
                state.network = -1;
                state.networkText.clear();
            } else if (QDateTime::currentSecsSinceEpoch() - w.started < 3)
                notify("窗口提前退出，请检查 CLI 与运行环境");
            state.sessions.removeAt(i);
            update = true;
        }
    }
    if (update) {
        book.save(state);
        scan();
        changed();
    }
    for (auto id : refresh)
        sync(id);
}
void Backend::sync(Str id) {
    for (auto account : state.accounts) {
        if (id.isEmpty() && account.host() != state.local)
            continue;
        if ((!id.isEmpty() && id != account.id) || (id.isEmpty() && account.hidden) ||
            state.refreshing.contains(account.id))
            continue;
        auto k = account.id;
        state.refreshing.insert(k);
        auto receive = [this, k](Reply r) {
            state.refreshing.remove(k);
            auto a = state.by(k);
            if (!a)
                return;
            auto data = QJsonDocument::fromJson(r.data).object();
            auto q = a->google() ? Usage::google(data) : Usage::openai(data);
            if (r.code == 41) {
                a->login = 0;
                a->quotas.clear();
                a->issue.clear();
                a->updated = QDateTime::currentSecsSinceEpoch();
                a->plan.clear();
            } else if (!q.isEmpty()) {
                a->login = 1;
                a->quotas = q;
                a->updated = QDateTime::currentSecsSinceEpoch();
                a->issue.clear();
                a->plan = data["planType"].toString();
            } else {
                a->issue = r.code ? error(r.code) : "服务商暂未返回额度";
                if (a->updated)
                    a->issue += "，显示上次结果";
            }
            if (!book.save(state))
                notify("额度已更新，但未能写入本机缓存");
            if (state.refreshing.isEmpty())
                scan();
            changed();
        };
        if (account.host()) {
            QStringList status = {"login", account.google() ? "--status" : "status"};
            bus.request(
                status,
                [this, account, receive](Reply status) {
                    if (status.code) {
                        receive({status.code == 1 ? 41 : status.code, {}});
                        return;
                    }
                    bus.request(account.google() ? QStringList{"usage", "--json"}
                                                 : QStringList{"app-server", "--stdio"},
                                receive, !account.google(), &account);
                },
                false, &account);
        } else
            bus.request(args(account, "probe", nonce()), receive, !account.google());
    }
    changed();
}
void Backend::check() {
    if (state.testing)
        return;
    state.testing = true;
    changed();
    bus.request({"check"}, [this](Reply r) {
        state.testing = false;
        state.network = (r.code == 0 && r.data.contains("HTTPS") && r.data.contains("200")) ? 1 : 0;
        state.networkText = state.network ? "代理连接正常" : "上游不可达，请检查 Windows 代理端口";
        notify(state.networkText);
        changed();
        scan();
    });
}
void Backend::cleanup() {
    if (!state.local)
        command({"cleanup"}, "已释放空闲代理", "cleanup");
}
void Backend::focusSession(Str token, bool minimize) {
    auto w = state.session(token);
    if (!w || !Native::alive(*w))
        return;
    auto h = Native::handle(*w);
    if (!h) {
        notify("请先切回该终端标签页");
        return;
    }
    if (!Native::focus(h, minimize))
        notify("请在任务栏选择闪烁的窗口");
}
void Backend::command(QStringList args, Str done, Str busy) {
    if (!busy.isEmpty() && state.launching.contains(busy))
        return;
    if (!busy.isEmpty())
        state.launching.insert(busy);
    changed();
    bus.request(args, [this, done, busy](Reply r) {
        state.launching.remove(busy);
        notify(r.code ? error(r.code) : done);
        scan();
        changed();
    });
}
void Backend::open(const Account& a, Str mode, Str hold) {
    if (a.host() && mode != "window" && mode != "login") {
        notify("本机配置不使用 Docker");
        return;
    }
    if (mode == "hold" && state.held(a.id)) {
        notify("该账号已有常驻容器");
        return;
    }
    if (mode != "proxy" && mode != "login" &&
        (!validFolder(a.folder, a.host()) || !QFileInfo(a.folder).isDir())) {
        notify("请选择已存在的本地目录，路径中不能含逗号");
        return;
    }
    Str token = nonce(), n = "agent-" + a.lane + "-bz-" + a.id + "-" + token;
    auto cmd = args(a, mode, token);
    if (mode == "hold") {
        command(cmd, "已分配常驻容器", a.id);
        return;
    }
    if (mode == "proxy") {
        cmd = {"proxy"};
        n.clear();
    }
    if (mode == "attach") {
        cmd = {"attach", hold};
        n = hold;
    }
    if (a.host()) {
        if (Native::binary(a.google()).isEmpty()) {
            notify(a.google() ? "未找到 Antigravity CLI，请前往设置 → 检测与安装"
                              : "未找到 Codex CLI，请前往设置 → 检测与安装");
            return;
        }
        n.clear();
        cmd = mode == "login" ? QStringList{"login"}
              : a.google()    ? QStringList{"--no-server"}
                              : QStringList{"--no-daemon", "--sandbox",
                                            a.access == "read" ? "read-only" : "workspace-write"};
        if (mode == "window" && !a.google() && a.access == "all") {
            for (auto volume : {"C:/", "D:/", "E:/"})
                if (QFileInfo(volume).isDir())
                    cmd << "--add-dir" << volume;
        }
    }
    auto pid = Native::terminal(cmd, a, token);
    if (!pid) {
        notify("无法启动 Windows Terminal，请前往设置 → 检测与安装");
        return;
    }
    state.sessions << Session{token, a.id, n, mode, a.folder, pid, QDateTime::currentSecsSinceEpoch(), 0};
    book.save(state);
    changed();
    refreshAfter();
}
void Backend::closeSession(const Str& key) {
    auto w = state.session(key);
    if (!w || !Native::alive(*w))
        return;
    if (w->mode == "window" && !w->container.isEmpty() && state.machine(w->container)) {
        stop(w->container);
        return;
    }
    if (!Native::close(*w))
        notify("请从该窗口正常退出");
}
void Backend::tiles() {
    QList<quintptr> hs;
    for (auto& w : state.sessions) {
        if (auto a = state.by(w.account); !a || a->host() != state.local)
            continue;
        if (auto h = Native::handle(w))
            hs << h;
    }
    if (hs.isEmpty()) {
        notify("当前没有可排列的窗口");
        return;
    }
    Native::tile(hs);
}
void Backend::stop(const Str& name) {
    auto m = state.machine(name);
    if (!m || !m->owned()) {
        notify("只能停止由本应用创建的容器");
        return;
    }
    command({"stop", name}, "容器已停止", name);
}
bool Backend::accountSave(Account a, bool login) {
    if (!AccountBook::valid(a)) {
        notify("检查名称、磁盘路径和容器选项");
        return false;
    }
    if (save([a](State& s) {
            auto old = s.by(a.id);
            if (old) {
                old->name = a.name;
                old->folder = a.folder;
                old->access = a.access;
                old->lane = a.lane;
                old->memory = a.memory;
            } else
                s.accounts << a;
        })) {
        if (login)
            open(a, "login");
        else
            notify(a.host() ? "本机窗口配置已保存" : "设置已保存，将在下次新建容器时应用");
        return true;
    }
    return false;
}
void Backend::logout(const Str& k) {
    auto a = state.by(k);
    if (!a || (a->google() && !a->host()))
        return;
    bus.request(
        a->host() ? QStringList{"logout"} : args(*a, "logout", nonce()),
        [this, k](Reply r) {
            if (r.code)
                notify(error(r.code));
            else {
                notify("已退出登录");
                sync(k);
            }
        },
        false, a->host() ? a : nullptr);
}
} // namespace desk
