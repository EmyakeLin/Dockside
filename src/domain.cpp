#include "domain.h"
namespace desk {
Str nonce(int size) {
    return QUuid::createUuid().toString(QUuid::Id128).left(size);
}
Str accessLabel(Str a) {
    return a == "all" ? "三盘读写" : a == "read" ? "目录只读" : "目录读写";
}
Str laneLabel(Str a) {
    return a == "ui" ? "通道 1" : a == "api" ? "通道 2" : "通道 3";
}
Str mib(double n) {
    return n >= 1024 ? Str::number(n / 1024, 'f', 2) + " GiB"
                     : Str::number(n, 'f', n > 0 && n < 10 ? 1 : 0) + " MiB";
}
Str winPath(Str s) {
    return QDir::toNativeSeparators(s);
}
Str clockTime(qint64 t) {
    return t ? QDateTime::fromSecsSinceEpoch(t).toString("MM/dd HH:mm") : "尚未同步";
}
Str whenReset(qint64 t) {
    if (!t)
        return "重置时间未知";
    auto v = QDateTime::fromSecsSinceEpoch(t);
    int d = QDate::currentDate().daysTo(v.date());
    return (d == 0 ? "今天 " : d == 1 ? "明天 " : v.toString("M 月 d 日 ")) + v.toString("HH:mm") + " 重置";
}
Str toLinux(Str f) {
    f = QDir::fromNativeSeparators(f);
    return "/mnt/" + f.left(1).toLower() + f.mid(2);
}
bool validFolder(const Str& p, bool host) {
    QString f = QDir::fromNativeSeparators(p);
    static QRegularExpression rx(R"re(^[A-Za-z]:/[^,;"\x00-\x1f]*$)re");
    if (!rx.match(f).hasMatch() || (!host && !Str("CDE").contains(f[0].toUpper())))
        return false;
    for (auto s : f.mid(3).split('/'))
        if (s == ".." || s == ".")
            return false;
    return true;
}
Str Account::status() const {
    return login == 0 ? "未登录" : login == 1 ? "已登录" : "待检查";
}
QStringList Account::groups() const {
    QStringList l;
    for (auto& q : quotas)
        if (!l.contains(q.group))
            l << q.group;
    return l;
}
Json Quota::json() const {
    return {{"group", group}, {"period", period}, {"left", left}, {"reset", reset}};
}
Quota Quota::parse(Json j) {
    return {j["group"].toString(), j["period"].toString(), j["left"].toDouble(-1), j["reset"].toInteger()};
}
Json Account::json() const {
    QJsonArray q;
    for (auto x : quotas)
        q.append(x.json());
    return {{"id", id},         {"name", name},     {"provider", provider}, {"lane", lane},
            {"folder", folder}, {"access", access}, {"memory", memory},     {"hidden", hidden},
            {"login", login},   {"plan", plan},     {"updated", updated},   {"quotas", q}};
}
Account Account::parse(Json j) {
    Account a{j["id"].toString(),    j["name"].toString(),   j["provider"].toString(),
              j["lane"].toString(),  j["folder"].toString(), j["access"].toString(),
              j["memory"].toInt(896)};
    a.hidden = j["hidden"].toBool();
    a.login = j["login"].toInt(-1);
    a.plan = j["plan"].toString();
    a.updated = j["updated"].toInteger();
    for (auto v : j["quotas"].toArray())
        a.quotas.append(Quota::parse(v.toObject()));
    return a;
}
Json Session::json() const {
    return {{"token", token}, {"account", account}, {"container", container}, {"mode", mode},
            {"dir", dir},     {"pid", pid},         {"started", started}};
}
Session Session::parse(Json j) {
    return {j["token"].toString(), j["account"].toString(), j["container"].toString(), j["mode"].toString(),
            j["dir"].toString(),   j["pid"].toInteger(),    j["started"].toInteger()};
}
bool Container::owned() const {
    static QRegularExpression rx("^agent-(ui|api|review)-bz-(ui|api|review|[0-9a-f]{12})-[0-9a-f]{10}$");
    return rx.match(name).hasMatch();
}
bool Container::proxy() const {
    return name.contains("-lab-net-") || name == "worktree-lab-gateway-1";
}
bool Container::visible() const {
    return role != "probe";
}
bool Container::shell() const {
    return (role == "window" || role == "external") && name.startsWith("agent-");
}
Account* State::by(const Str& k) {
    for (auto& a : accounts)
        if (a.id == k)
            return &a;
    return nullptr;
}
const Account* State::by(const Str& k) const {
    for (auto& a : accounts)
        if (a.id == k)
            return &a;
    return nullptr;
}
const Container* State::machine(const Str& k) const {
    for (auto& m : machines)
        if (m.name == k)
            return &m;
    return nullptr;
}
const Container* State::held(const Str& k) const {
    for (auto& m : machines)
        if (m.id == k && m.role == "hold" && m.owned())
            return &m;
    return nullptr;
}
Session* State::session(const Str& k) {
    for (auto& s : sessions)
        if (s.token == k)
            return &s;
    return nullptr;
}
QList<Container> State::tasks() const {
    QList<Container> out;
    for (auto& m : machines)
        if (m.visible() && !m.proxy())
            out << m;
    return out;
}
int State::windows() const {
    int n = 0;
    for (auto& w : sessions)
        if (auto a = by(w.account); a && a->host() == local)
            ++n;
    if (local)
        return n;
    for (auto& m : machines)
        if (m.shell() && std::none_of(sessions.cbegin(), sessions.cend(),
                                      [&](auto& w) { return w.container == m.name; }))
            ++n;
    return n;
}
double State::memoryUsed() const {
    double n = 0;
    for (auto& m : machines)
        if (m.visible())
            n += m.used;
    return n;
}
Str State::label(const Container& m) const {
    if (m.proxy())
        return m.name.contains("gateway") ? "代理网关" : laneLabel(m.name.section('-', 3, 3));
    auto a = by(m.id);
    return (a ? a->name : "其他账号") + (m.role == "mcp" ? " · MCP" : m.role == "login" ? " · 登录" : "");
}
AccountBook::AccountBook(Str path)
    : file(path.isEmpty() ? QCoreApplication::applicationDirPath() + "/../data/accounts.json" : path) {}
bool AccountBook::valid(const Account& a) {
    static QRegularExpression rx("^(ui|api|review|[0-9a-f]{12})$");
    bool idOK = a.host() ? (a.primary() ? a.google() == (a.id == "pc-agy")
                                        : (!a.google() && !a.builtin() &&
                                           (a.id == "pc-second" || rx.match(a.id).hasMatch())))
                         : rx.match(a.id).hasMatch();
    return idOK && !a.name.trimmed().isEmpty() && a.name.size() <= 36 &&
           QStringList{"ui", "api", "review", "host"}.contains(a.lane) &&
           QStringList{"codex", "agy"}.contains(a.provider) &&
           QList<int>{384, 512, 640, 768, 896}.contains(a.memory) &&
           QStringList{"read", "project", "all"}.contains(a.access) && validFolder(a.folder, a.host()) &&
           (!a.builtin() || a.google() == (a.id == "api"));
}
bool AccountBook::load(State& s) const {
    QFile f(file);
    if (!f.exists()) {
        if (!QDir().mkpath(s.prefs.folder))
            return false;
        const auto containerFolder = validFolder(s.prefs.folder, false) ? s.prefs.folder : Str("E:/Agents/Files");
        s.accounts = {{"pc-codex", "Codex A", "codex", "host", s.prefs.folder, "project"},
                      {"pc-agy", "Antigravity", "agy", "host", s.prefs.folder, "project"},
                      {"pc-second", "Codex B", "codex", "host", s.prefs.folder, "project"},
                      {"ui", "Codex A", "codex", "ui", containerFolder, "project"},
                      {"api", "Antigravity", "agy", "api", containerFolder, "project"},
                      {"review", "Codex B", "codex", "review", containerFolder, "project"}};
        return save(s);
    }
    if (!f.open(QIODevice::ReadOnly))
        return false;
    auto j = QJsonDocument::fromJson(f.readAll()).object();
    auto p = j["settings"].toObject();
    if (j["schema"].toInt() != 1)
        return false;
    auto& v = s.prefs;
    v.folder = p["folder"].toString(v.folder);
    v.ram = p["ram"].toInt(896);
    v.poll = p["poll"].toInt(12);
    v.access = p["access"].toString("project");
    v.quotaMinutes = p["minutes"].toInt();
    v.motion = p["motion"].toBool(true);
    v.autoRefresh = p["autoRefresh"].toBool(true);
    if (!validFolder(v.folder) || !QList<int>{384, 512, 640, 768, 896}.contains(v.ram) ||
        !QStringList{"read", "project", "all"}.contains(v.access) ||
        !QList<int>{6, 12, 30, 60}.contains(v.poll) || !QList<int>{0, 15, 30, 60}.contains(v.quotaMinutes))
        return false;
    QSet<Str> ids;
    for (auto x : j["accounts"].toArray()) {
        auto a = Account::parse(x.toObject());
        if (!valid(a) || ids.contains(a.id))
            return false;
        ids.insert(a.id);
        s.accounts << a;
    }
    if (!ids.contains("pc-second"))
        s.accounts.insert(qMin(2, int(s.accounts.size())),
                          Account{"pc-second", "Codex B", "codex", "host", v.folder, "project"});
    if (!ids.contains("pc-agy"))
        s.accounts.prepend(Account{"pc-agy", "Antigravity", "agy", "host", v.folder, "project"});
    if (!ids.contains("pc-codex"))
        s.accounts.prepend(Account{"pc-codex", "Codex A", "codex", "host", v.folder, "project"});
    for (auto x : j["windows"].toArray()) {
        auto w = Session::parse(x.toObject());
        if (w.pid > 0 && ids.contains(w.account))
            s.sessions << w;
    }
    return ids.contains("ui") && ids.contains("api") && ids.contains("review");
}
bool AccountBook::save(const State& s) const {
    if (!QDir().mkpath(QFileInfo(file).absolutePath()))
        return false;
    QJsonArray acc, win;
    for (auto& a : s.accounts) {
        if (!valid(a))
            return false;
        acc.append(a.json());
    }
    for (auto& w : s.sessions)
        win.append(w.json());
    auto& v = s.prefs;
    Json p = {
        {"folder", v.folder},        {"ram", v.ram},       {"access", v.access},          {"poll", v.poll},
        {"minutes", v.quotaMinutes}, {"motion", v.motion}, {"autoRefresh", v.autoRefresh}};
    auto bytes =
        QJsonDocument(Json{{"schema", 1}, {"accounts", acc}, {"windows", win}, {"settings", p}}).toJson();
    QSaveFile f(file);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
}
bool AccountBook::transact(State& s, std::function<void(State&)> mutate) const {
    auto before = s;
    mutate(s);
    if (save(s))
        return true;
    s = std::move(before);
    return false;
}
QList<Quota> Usage::openai(Json r) {
    QList<Quota> out;
    for (auto key : {"primary", "secondary"}) {
        auto j = r[key].toObject();
        if (!j["usedPercent"].isDouble())
            continue;
        int mins = j["windowDurationMins"].toInt();
        Str label = mins == 10080  ? "每周"
                    : mins >= 1440 ? Str::number(mins / 1440) + " 天"
                    : mins >= 60   ? Str::number(mins / 60) + " 小时"
                    : mins         ? Str::number(mins) + " 分钟"
                                   : "当前周期";
        out << Quota{"Codex", label, qBound(0., 100. - j["usedPercent"].toDouble(), 100.),
                     j["resetsAt"].toInteger()};
    }
    return out;
}
QList<Quota> Usage::google(Json r) {
    QList<Quota> out;
    for (auto g : r["command"].toObject()["data"].toObject()["groups"].toArray()) {
        auto group = g.toObject();
        auto name = group["name"].toString();
        if (name == "Gemini Models")
            name = "Gemini";
        if (name == "Claude and GPT models")
            name = "Claude / GPT";
        for (auto v : group["buckets"].toArray()) {
            auto b = v.toObject();
            if (!b["remaining_fraction"].isDouble())
                continue;
            auto w = b["window"].toString();
            Str label = w == "5h"       ? "5 小时"
                        : w == "weekly" ? "每周"
                        : w == "daily"  ? "每日"
                                        : b["name"].toString();
            out << Quota{name, label, qBound(0., b["remaining_fraction"].toDouble() * 100., 100.),
                         QDateTime::fromString(b["reset_time"].toString(), Qt::ISODate).toSecsSinceEpoch()};
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Quota& a, const Quota& b) {
        return a.period == "5 小时" && b.period != "5 小时";
    });
    return out;
}
} // namespace desk
