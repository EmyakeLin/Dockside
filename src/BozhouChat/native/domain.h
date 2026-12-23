#pragma once
#include "prefix.h"
namespace desk {
enum class Page { Home, Windows, Accounts, Docker, Settings };
enum class Sheet { None, Account, Edit, Launch, Assign, Hold, Danger, Settings, Detail };
enum class Op {
    Go,
    Dismiss,
    Inspect,
    Edit,
    Create,
    Save,
    Confirm,
    Archive,
    Restore,
    Login,
    Logout,
    Refresh,
    ManageTools,
    NewWindow,
    Choose,
    Select,
    Field,
    Browse,
    OpenFiles,
    Start,
    Prepare,
    Assign,
    Hold,
    Stop,
    Check,
    Proxy,
    Clean,
    Focus,
    Minimize,
    Close,
    Tile,
    Config,
    Switch,
    WinMin,
    WinSize,
    WinClose,
    Filter,
    Details,
    Copy
};
struct Act {
    Op op = Op::Dismiss;
    Str key = {};
    int value = 0;
};
struct Quota {
    Str group, period;
    double left = -1;
    qint64 reset = 0;
    Json json() const;
    static Quota parse(Json);
};
const Json& clients();
const Json& hostShells();
QStringList channels();
struct Account {
    Str id, name, provider, lane, folder, access;
    int memory = 896;
    bool hidden = false;
    int login = -1;
    QString plan, issue;
    qint64 updated = 0;
    QList<Quota> quotas;
    bool hostCommands = true;
    bool autoRunHostCommands = false;
    Str hostShell = "bash";
    bool autoRun() const {return hostCommands && access != "read" && autoRunHostCommands;}
    bool google() const;
    Str vendor() const;
    Str status() const;
    QStringList groups() const;
    Json json() const;
    static Account parse(Json);
};
struct Container {
    Str name, id, role, providerImage, when, health;
    double used = 0;
    int limit = 0;
    bool owned() const;
    bool proxy() const;
    bool shell() const;
    bool visible() const;
};
struct Session {
    Str token, account, container, mode, dir;
    qint64 pid = 0, started = 0;
    quintptr handle = 0;
    Json json() const;
    static Session parse(Json);
};
struct Settings {
    Str folder = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../Files");
    int ram = 896;
    int poll = 12;
    int quotaMinutes = 0;
    bool motion = true, autoRefresh = true, hostCommands = true;
    bool autoRunHostCommands = false;
    Str hostShell = "bash";
    Str access = "project";
};
struct State {
    QList<Account> accounts;
    QJsonArray previousProfiles;
    QList<Container> machines;
    QList<Session> sessions;
    Settings prefs;

    QString docker, port, networkText;
    int engine = -1, network = -1;
    QSet<Str> refreshing, launching;
    bool scanning = false, testing = false;
    qint64 sampled = 0;
    Account* by(const Str&);
    const Account* by(const Str&) const;
    const Container* machine(const Str&) const;
    const Container* held(const Str&) const;
    Session* session(const Str&);
    QList<Container> tasks() const;
    QList<Container> externalWindows() const;
    int windows() const;
    double memoryUsed() const;
    Str label(const Container&) const;
};
Str nonce(int n = 10);
Str accessLabel(Str);
Str laneLabel(Str);
Str mib(double);
Str clockTime(qint64 stamp);
Str whenReset(qint64 stamp);
Str winPath(QString);
Str toLinux(QString);
bool validFolder(const Str&);
struct AccountBook {
    Str file;
    AccountBook(Str path = {});
    bool load(State&) const;
    bool save(const State&) const;
    bool transact(State&, std::function<void(State&)>) const;
    static bool valid(const Account&);
};
struct Usage {
    static QList<Quota> openai(Json);
    static QList<Quota> google(Json);
};
} // namespace desk
