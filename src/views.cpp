#include "desk.h"
namespace desk {
using namespace ink;
Str percent(double val) {
    if (val < 0)
        return "—";
    if (val > 0 && val < .1)
        return "<0.1%";
    if (val > 99.94 && val < 100)
        return ">99.9%";
    return Str::number(val, 'f', fabs(std::round(val) - val) < .045 ? 0 : 1) + "%";
}
Str windowType(Str mode) {
    return mode == "login"    ? "账号登录"
           : mode == "attach" ? "常驻容器"
           : mode == "proxy"  ? "代理设置"
                              : "按需容器";
}
static const QStringList pages{"工作台", "账号池", "容器管理", "窗口管理", "设置"};
static const QStringList symbols{"home", "users", "cube", "windows", "settings"};
static Act go(Page p) {
    return {Op::Go, {}, int(p)};
}
static void link(Canvas& c, R r, Str name, Page page) {
    auto id = "to" + Str::number(int(page));
    c.hot(r, id);
    c.label(r.adjusted(0, 0, -22, 0), name, 13, accent, 500, Right);
    c.icon({r.right() - 19 + c.heat.value(id) * 2, r.center().y() - 8, 16, 16}, "right", accent);
    c.hit(r, go(page), id);
}
void Desk::chrome(Canvas& c) {
    double W = width(), H = height(), rw = railW;
    c.p.fillRect(R(0, 0, rw, H), rail);
    c.line({rw, .5}, {rw, H});
    c.icon({27, 33, 45, 45}, "brand");
    c.label({83, 30, rw - 88, 53}, "泊舟", 25, text, 700);
    c.box({16, 99, rw - 32, 42}, Color("#fffbfd"), 11, Color("#f2dbe5"));
    c.hot({16, 99, rw - 32, 42}, "mode");
    c.icon({31, 111, 18, 18}, s.local ? "monitor" : "cube", accent);
    c.label({57, 99, rw - 85, 42},
            s.local ? (rw < 190 ? "本机" : "Windows 本机") : (rw < 190 ? "Docker" : "Docker 容器"), 13,
            text, 600);
    c.icon({rw - 45, 112, 16, 16}, "toggle", accent);
    c.hit({16, 99, rw - 32, 42}, {Op::Environment}, "mode",
          s.local ? "切换到 Docker 环境" : "返回 Windows 本机");
    double y = 165;
    c.box({16, y + navTop, rw - 32, 44}, accent, 10);
    c.diamond({rw - 35, y + navTop + 22}, 4, Color("#5ec3d4"));
    for (int i = 0; i < 5; i++) {
        Str id = "nav" + Str::number(i);
        bool active = int(page) == i;
        R r(16, y, rw - 32, 44);
        if (!active)
            c.hot(r, id, 12);
        auto fg = active ? panel : Color("#664451");
        c.icon({33, y + 12, 20, 20}, symbols[i], fg);
        c.label({67, y, rw - 81, 44}, pages[i], 15, fg, active ? 600 : 500);
        c.hit(r, go(Page(i)), id);
        y += 52;
    }
    c.line({25, H - 140}, {rw - 25, H - 140}, Color("#f2dbe5"));
    c.hot({16, H - 124, rw - 32, 40}, "files");
    c.icon({31, H - 114, 20, 20}, "folder", sub);
    c.label({63, H - 124, rw - 72, 40}, "工作目录", 14, text, 500);
    c.hit({16, H - 124, rw - 32, 40}, {Op::OpenFiles}, "files", winPath(s.prefs.folder));
    if (s.local) {
        c.hot({16, H - 77, rw - 32, 57}, "host");
        c.circle({41, H - 49}, 10, Color("#e6f4f3"));
        c.diamond({41, H - 49}, 5.2, green);
        c.label({63, H - 73, rw - 75, 23}, "宿主机执行", 14, text, 600);
        c.label({63, H - 51, rw - 71, 22}, "本机终端", 12, sub);
        c.icon({rw - 45, H - 57, 16, 16}, "right", muted);
        c.hit({16, H - 77, rw - 32, 57}, go(Page::Windows), "host", "管理本机终端");
    } else {
        c.hot({16, H - 77, rw - 32, 57}, "engine");
        c.circle({41, H - 49}, 10, s.engine == 1 ? Color("#e6f4f3") : warm);
        c.diamond({41, H - 49}, 5.2, s.engine == 1 ? green : orange);
        c.label({63, H - 73, rw - 75, 23}, "Docker", 15, text, 600, Left, true);
        c.label({63, H - 51, rw - 71, 22},
                s.engine == 1   ? "已连接"
                : s.engine == 0 ? "连接失败"
                                : "连接中",
                12, sub);
        c.icon({rw - 45, H - 57, 16, 16}, "right", muted);
        c.hit({16, H - 77, rw - 32, 57}, go(Page::Docker), "engine", s.docker);
    }
    c.btn({W - 131, 4, 39, 29}, "", "min", {Op::WinMin}, "min", Ghost, "最小化");
    c.btn({W - 89, 4, 39, 29}, "", isMaximized() ? "restore" : "max", {Op::WinSize}, "max", Ghost,
          isMaximized() ? "还原" : "最大化");
    c.btn({W - 47, 4, 39, 29}, "", "close", {Op::WinClose}, "close", Ghost, "关闭泊舟，保留独立窗口");
    c.label({left, 41, 250, 46}, pages[int(page)], 28, text, 700);
    double x = left + span;
    if (page == Page::Home || page == Page::Accounts) {
        c.btn({x - 257, 44, 119, 40}, "刷新额度", "refresh", {Op::Refresh}, "sync", Light,
              "刷新账号与容器状态  F5", !s.refreshing.isEmpty());
    }
    if (page == Page::Home || page == Page::Windows) {
        if (page == Page::Windows && s.windows() > 0)
            c.btn({x - 254, 44, 116, 40}, "平铺窗口", "grid", {Op::Tile}, "tile", Light);
        c.btn({x - 126, 44, 126, 40}, "新建窗口", "plus", {Op::NewWindow}, "new", Strong, "Ctrl + N");
    }
    if (page == Page::Accounts)
        c.btn({x - 126, 44, 126, 40}, "添加账号", "plus", {Op::Create}, "create", Strong);
    if (page == Page::Docker) {
        c.btn({x - 269, 44, 113, 40}, "刷新状态", "refresh", {Op::Refresh, {}, 1}, "scan", Light, {},
              s.scanning);
        c.btn({x - 144, 44, 144, 40}, "分配容器", "plus", {Op::Prepare}, "bind", Strong);
    }
}
void Desk::mainPage(Canvas& c) {
    R area(railW, bodyY - 5, width() - railW, height() - bodyY + 5);
    c.p.save();
    c.p.setClipRect(area);
    c.clip = area;
    double y = bodyY - qRound(content.y);
    if (page != Page::Accounts)
        search->hide();
    switch (page) {
    case Page::Home:
        y = home(c, y);
        break;
    case Page::Accounts:
        y = accounts(c, y);
        break;
    case Page::Docker:
        y = docker(c, y);
        break;
    case Page::Windows:
        y = windows(c, y);
        break;
    case Page::Settings:
        y = settings(c, y);
        break;
    }
    setScroll(c, content, area, y + 25);
    c.p.restore();
    c.clip = rect();
}
double Desk::home(Canvas& c, double y) {
    double x = left, w = span, h = qBound(152., height() * .219, 208.);
    R hero(x, y, w, h);
    auto img = Theme::landscape(hero.size().toSize(), devicePixelRatioF());
    c.p.save();
    QPainterPath mask;
    mask.addRoundedRect(hero, large, large);
    c.p.setClipPath(mask, Qt::IntersectClip);
    c.p.drawPixmap(hero, img, img.rect());
    c.p.restore();
    QList<Account> rows;
    int logged = 0, total = 0;
    for (auto& a : s.accounts)
        if (a.host() == s.local && !a.hidden) {
            if (rows.size() < 3)
                rows << a;
            logged += a.login == 1;
            total++;
        }
    double inset = w < 820 ? 21 : 31, dx = qMin(w * .142, 151.), mx = x + inset, top = y + h * .19;
    c.label({mx, top - 3, 350, 24},
            QLocale(QLocale::Chinese).toString(QDate::currentDate(), "M 月 d 日   dddd"), 14, sub, 500);
    double baseline = y + h * .54;
    auto metric = [&](int pos, Str v, Str unit, Str name, Page jump) {
        auto id = "metric" + Str::number(pos);
        double xx = mx + pos * dx;
        R box(xx - 10, baseline - 28, dx - 6, 83);
        c.hot(box, id, 12);
        int size = w < 815 ? 33 : 39;
        c.label({xx, baseline - 31, dx + 10, 55}, v, size, text, 600, Left, true);
        double start = QFontMetricsF(Theme::font(size, 600, true)).horizontalAdvance(v);
        c.label({xx + start + 7, baseline - 8, 64, 28}, unit, 16, sub, 500, Left, true);
        c.label({xx, baseline + 25, dx, 24}, name, 13, Color("#724b5a"), 500);
        c.hit(box, go(jump), id, "前往" + pages[int(jump)]);
    };
    metric(0, Str::number(s.windows()), "", "打开的窗口", Page::Windows);
    metric(1, Str::number(logged), "/ " + Str::number(total), "已登录账号", Page::Accounts);
    if (s.local) {
        MEMORYSTATUSEX m{};
        m.dwLength = sizeof(m);
        GlobalMemoryStatusEx(&m);
        metric(2, Str::number(m.ullAvailPhys / 1073741824., 'f', 1), "GiB", "系统可用内存", Page::Windows);
    } else {
        Str mem = s.engine == 1 ? mib(s.memoryUsed()) : "—";
        metric(2, mem.section(' ', 0, 0), mem.section(' ', 1, 1), "容器内存", Page::Docker);
    }
    y = accountList(c, y + h + 20, rows, true);
    return windows(c, y + 20, true);
}
void Desk::segments(Canvas& c, R r, QStringList labels, int selected, Str key, Op op) {
    c.box(r, Color("#f7e6ee"), 11);
    double w = (r.width() - 6) / labels.size();
    for (int i = 0; i < labels.size(); i++) {
        R item(r.x() + 3 + i * w, r.y() + 3, w, r.height() - 6);
        auto id = key + Str::number(i);
        if (i == selected)
            c.box(item, panel, 8, Color("#efd5e3"));
        else
            c.hot(item, id, 8);
        c.label(item, labels[i], 13, i == selected ? accent : sub, i == selected ? 600 : 400, Center);
        c.hit(item, {op, key, i}, id);
    }
}
double Desk::accounts(Canvas& c, double y) {
    segments(c, {left, y, 402, 40}, {"全部", "Codex", "Antigravity", "已归档"}, filter, "list", Op::Filter);
    if (sheet == Sheet::None && y >= bodyY - 5)
        field(search, R(left + span - 226, y, 226, 40));
    else
        search->hide();
    QList<Account> rows;
    for (auto& a : s.accounts) {
        if (a.host() != s.local || a.hidden != (filter == 3) || (filter == 1 && a.google()) ||
            (filter == 2 && !a.google()))
            continue;
        if ((a.name + " " + a.vendor()).contains(search->text().trimmed(), Qt::CaseInsensitive))
            rows << a;
    }
    return accountList(c, y + 59, rows, false);
}
double Desk::accountList(Canvas& c, double y, const QList<Account>& rows, bool brief) {
    double x = left, w = span, end = x + w;
    double rh = brief ? 73 : 88, head = brief ? 92 : 70;
    double h = head + qMax(1, int(rows.size())) * rh + 10;
    c.box({x, y, w, h}, panel, rad, line);
    double x1 = x + 24, x2 = x + w * .328, x3 = x + w * .556, x4 = x + w * .784, qw = w * .19;
    if (brief) {
        c.label({x1, y + 12, 262, 36}, "账号与额度", 18, text, 600);
        link(c, {end - 118, y + 13, 98, 34}, "查看全部", Page::Accounts);
    }
    double top = y + head - 37;
    auto col = [&](double start, Str t) { c.label({start, top, 155, 27}, t, 13, muted, 400); };
    col(x1, "账号");
    col(x2, "5 小时剩余");
    col(x3, "每周剩余");
    col(x4, "登录状态");
    y += head;
    c.line({x1, y}, {end - 24, y});
    if (rows.isEmpty()) {
        c.label({x1, y, w - 220, rh}, brief ? "还没有启用的账号" : "没有符合条件的账号", 14, sub);
        if (brief)
            c.btn({end - 141, y + 15, 117, 38}, "添加账号", "plus", {Op::Create}, "first", Light);
    }
    int n = 0;
    for (auto& a : rows) {
        auto id = "acct" + a.id;
        double cy = y + rh / 2;
        R rr(x + 10, y + 2, w - 20, rh - 4);
        c.hot(rr, id, 12);
        c.hit(rr, {Op::Inspect, a.id}, id, "查看账号、重置时间与容器配置");
        if (n++)
            c.line({x1, y}, {end - 24, y});
        c.icon({x1, cy - 21, 42, 42}, a.provider);
        c.label({x1 + 55, cy - 23, x2 - x1 - 64, 25}, a.name, 15, text, 600);
        auto group = a.groups().value(0);
        auto caption =
            a.google()
                ? (group.isEmpty() ? a.vendor()
                                   : group + "  ·  " + Str::number(a.groups().size()) + " 个模型组")
                : (a.plan.isEmpty()
                       ? "Codex"
                       : ("Codex  ·  " + (a.plan == "prolite" ? Str("Pro Lite")
                                                              : a.plan.left(1).toUpper() + a.plan.mid(1))));
        c.label({x1 + 55, cy + 2, x2 - x1 - 63, 21}, caption, 12, muted);
        auto quota = [&](double xx, Str p) {
            const Quota* q = nullptr;
            for (auto& it : a.quotas)
                if (it.group == group && it.period == p) {
                    q = &it;
                    break;
                }
            if (!q) {
                c.label({xx, cy - 14, qw, 28}, a.login == 1 ? "未提供" : "—", 13, muted);
                return;
            }
            c.label({xx, cy - (brief ? 23 : 33), qw, 24}, percent(q->left), 16, text, 600, Left, true);
            c.gauge({xx, cy + (brief ? 9 : 0), qw, 6}, q->left,
                    a.google() ? Color("#4ab7c6") : Color("#7a2245"));
            if (!brief)
                c.label({xx, cy + 10, qw, 22}, whenReset(q->reset), 12, muted);
        };
        quota(x2, "5 小时");
        quota(x3, "每周");
        bool syncing = s.refreshing.contains(a.id);
        Str status = a.hidden ? "已归档" : !a.issue.isEmpty() ? (a.updated ? "上次记录" : "不可用") : a.status();
        auto color = !a.issue.isEmpty() ? orange : a.login == 1 && !a.hidden ? green : muted;
        if (syncing)
            c.spin({x4 + 5, cy});
        else
            c.diamond({x4 + 4, cy}, 4.6, color);
        c.label({x4 + 16, cy - 14, end - x4 - 110, 28}, syncing ? "同步中" : status, 13, color, 500);
        auto op = a.hidden ? Op::Restore : a.login == 0 ? Op::Login : Op::NewWindow;
        c.btn({end - 94, cy - 17, 72, 34},
              a.hidden       ? "恢复"
              : a.login == 0 ? "登录"
                             : "打开",
              a.hidden       ? ""
              : a.login == 0 ? "enter"
                             : "open",
              {op, a.id}, "launch" + a.id, a.login == 0 ? Light : Tint);
        y += rh;
    }
    return y + (rows.isEmpty() ? rh : 0) + 10;
}
double Desk::windows(Canvas& c, double y, bool brief) {
    double x = left, w = span, end = x + w;
    struct Item {
        Str k, title, detail, kind, icon, container;
    };
    QList<Item> items;
    QSet<Str> seen;
    for (auto& win : s.sessions) {
        auto a = s.by(win.account);
        if (!a || a->host() != s.local)
            continue;
        seen << win.container;
        items << Item{win.token,
                      win.mode == "proxy" ? "代理配置" : a->name,
                      win.mode == "proxy"   ? "Windows 上游代理"
                      : win.mode == "login" ? "请在终端中完成登录"
                                            : winPath(win.dir),
                      a->host() && win.mode == "window" ? "Windows" : desk::windowType(win.mode),
                      win.mode == "proxy" ? "net" : a->provider,
                      win.container};
    }
    if (!s.local)
        for (auto& m : s.tasks())
            if (m.shell() && !seen.contains(m.name)) {
                auto a = s.by(m.id);
                items << Item{"", s.label(m), m.name, "外部窗口", a ? a->provider : "windows", m.name};
            }
    if (brief && items.size() > 2)
        items = items.mid(0, 2);
    double rh = brief ? 68 : 84, head = brief ? 53 : 66, h = head + qMax(1, int(items.size())) * rh + 11;
    c.box({x, y, w, h}, panel, rad, line);
    c.label({x + 24, y + 10, 290, head - 17}, brief ? "运行中的窗口" : "窗口列表", 18, text, 600);
    if (brief)
        link(c, {end - 118, y + 12, 98, 34}, "窗口管理", Page::Windows);
    else
        c.label({x + 205, y, w - 229, head},
                s.local ? "只管理从泊舟打开的本机终端" : "外部启动器的窗口仅显示运行状态", 13, muted, 400,
                Right);
    y += head;
    if (items.isEmpty()) {
        c.box({x + 24, y + rh / 2 - 20, 40, 40}, pale, 12);
        c.icon({x + 33, y + rh / 2 - 11, 22, 22}, "windows", sub);
        c.label({x + 80, y, w - 240, rh}, "暂无运行中的窗口", 14, sub);
        c.btn({end - 147, y + rh / 2 - 18, 123, 36}, "选择账号", "plus", {Op::NewWindow}, "pick", Light);
        y += rh;
    }
    for (auto& i : items) {
        c.line({x + 24, y}, {end - 24, y});
        double mid = y + rh * .5;
        bool own = !i.k.isEmpty();
        c.icon({x + 24, mid - 19, 38, 38}, i.icon);
        c.label({x + 77, mid - 23, w * .44 - 77, 24}, i.title, 15, text, 600);
        c.label({x + 77, mid + 3, w * .44 - 77, 21}, i.detail, 12, muted);
        c.badge({x + w * .47, mid - 13, 96, 26}, i.kind, own ? accent : sub, own ? soft : pale);
        if (own) {
            c.btn({end - 215, mid - 17, 92, 34}, "聚焦", "open", {Op::Focus, i.k}, "focus" + i.k, Light);
            c.btn({end - 113, mid - 17, 36, 34}, "", "min", {Op::Minimize, i.k}, "hide" + i.k, Quiet,
                  "最小化");
            c.btn({end - 66, mid - 17, 36, 34}, "", "close", {Op::Close, i.k}, "end" + i.k, Quiet,
                  "关闭窗口");
        } else
            c.btn({end - 139, mid - 17, 115, 34}, "容器详情", "cube", {Op::Details, i.container},
                  "detail" + i.container, Light);
        y += rh;
    }
    return y + 11;
}
double Desk::docker(Canvas& c, double y) {
    double x = left, w = span, end = x + w;
    c.box({x, y, w, 111}, Color("#f8e5ee"), rad);
    c.box({x + 23, y + 29, 52, 52}, panel, 16);
    c.icon({x + 36, y + 42, 26, 26}, "cube", accent);
    c.label({x + 94, y + 23, w * .43, 32},
            s.engine == 1   ? "Docker Engine  " + s.docker
            : s.engine == 0 ? "Docker 连接失败"
                            : "正在连接 Docker",
            19, text, 600);
    c.label({x + 94, y + 59, w * .49, 28},
            "Ubuntu-24.04   /   " +
                (s.engine == 1 ? Str::number(s.tasks().size()) + " 个任务容器   /   " + mib(s.memoryUsed())
                               : "等待采样"),
            13, sub);
    c.btn({end - 269, y + 36, 116, 38}, "释放空闲", "stop", {Op::Clean}, "cleanup", Light, {},
          s.launching.contains("cleanup"));
    c.btn({end - 141, y + 36, 117, 38}, "代理设置", "net", go(Page::Settings), "proxy-settings", Light);
    y += 132;
    QList<Container> networks;
    for (auto& m : s.machines)
        if (m.proxy())
            networks << m;
    auto listing = [&](Str name, QList<Container> list, bool proxies) {
        c.box({x, y, w, 68 + qMax(1, int(list.size())) * 80. + 10}, panel, rad, line);
        c.label({x + 24, y + 12, 280, 44}, name, 18, text, 600);
        c.label({x + w * .52, y + 15, w * .48 - 26, 38},
                proxies ? "经 Windows 代理出站" : "内存占用 / 上限", 13, muted, 400, Right);
        y += 68;
        if (list.isEmpty()) {
            c.line({x + 24, y}, {end - 24, y});
            c.label({x + 24, y, w - 48, 80},
                    s.engine == 0 ? "未连接，无法确认当前状态"
                    : proxies     ? "当前没有运行的代理容器，启动任务时自动创建"
                                  : "暂无任务容器。新建窗口会按需启动，也可以为账号分配常驻容器。",
                    14, sub);
            y += 80;
        }
        for (auto& m : list) {
            auto id = "machine" + m.name;
            c.line({x + 24, y}, {end - 24, y});
            R r(x + 9, y + 2, w - 18, 76);
            c.hot(r, id, 12);
            c.hit(r, {Op::Details, m.name}, id, "查看容器详情");
            c.box({x + 24, y + 19, 42, 42}, pale, 13);
            c.icon({x + 34, y + 29, 22, 22}, proxies ? "net" : "cube", accent);
            c.label({x + 81, y + 16, w * .44 - 88, 25}, s.label(m), 15, text, 600);
            c.label({x + 81, y + 42, w * .44 - 88, 21}, m.name, 12, muted);
            Str state = proxies                ? (m.health == "healthy"     ? "健康"
                                                  : m.health == "unhealthy" ? "异常"
                                                  : m.health == "starting"  ? "启动中"
                                                                            : "运行中")
                        : m.role == "hold"     ? "常驻"
                        : m.role == "external" ? "外部"
                        : m.role == "mcp"      ? "MCP"
                                               : "按需";
            c.badge({x + w * .446, y + 27, 78, 26}, state, m.health == "unhealthy" ? orange : accent,
                    m.health == "unhealthy" ? warm : soft);
            double qx = x + w * .61;
            Str memory = mib(m.used) + (m.limit > 0 ? "  /  " + Str::number(m.limit) + " MiB" : "");
            c.label({qx, y + (m.limit ? 13 : 25), w * .25, 30}, memory, 14, text, 500, Left, true);
            if (m.limit)
                c.gauge({qx, y + 51, w * .20, 5}, 100. * m.used / m.limit);
            if (m.owned())
                c.btn({end - 97, y + 23, 74, 34}, "停止", "stop", {Op::Stop, m.name}, "stop" + id, Quiet,
                      {}, s.launching.contains(m.name));
            else
                c.icon({end - 50, y + 30, 20, 20}, "right", muted);
            y += 80;
        }
        y += 30;
    };
    listing("任务容器", s.tasks(), false);
    listing("网关与通道", networks, true);
    return y - 20;
}
double Desk::settings(Canvas& c, double y) {
    double x = left, w = span, end = x + w;
    auto heading = [&](Str title, double h) {
        c.box({x, y, w, h}, panel, rad, line);
        c.label({x + 24, y + 13, w - 48, 36}, title, 18, text, 600);
        y += 57;
    };
    auto row = [&](Str ico, Str name, Str subline, double a = 302.) {
        c.icon({x + 24, y + 21, 21, 21}, ico, accent);
        c.label({x + 61, y + 5, w - 90 - a, 26}, name, 14, text, 600);
        c.label({x + 61, y + 31, w - 90 - a, 22}, subline, 12, muted);
    };
    heading("连接与存储", 334);
    row("chip", "运行依赖", "Windows Terminal、Codex CLI 与 Antigravity CLI", 178);
    c.btn({end - 151, y + 12, 127, 36}, "检测与安装", "refresh", {Op::ManageTools}, "tools", Light);
    y += 66;
    if (s.local) {
        row("monitor", "Windows 本机执行", "新建窗口直接调用 Windows CLI，使用本机网络和工具链");
        c.btn({end - 165, y + 12, 141, 36}, "切换到容器", "cube", {Op::Environment}, "use-docker", Light);
        y += 66;
    } else {
        row("net", "专用代理  ·  " + (s.port.isEmpty() ? "端口待检查" : s.port),
            s.networkText.isEmpty() ? "流量经代理网关转发，断开后停止出站" : s.networkText);
        c.btn({end - 249, y + 12, 106, 36}, "检测连接", "refresh", {Op::Check}, "check", Light, {},
              s.testing);
        c.btn({end - 133, y + 12, 109, 36}, "修改代理", "edit", {Op::Proxy}, "proxy", Light);
        y += 66;
    }
    row("folder", "新账号默认配置",
        s.local ? winPath(s.prefs.folder)
                : winPath(s.prefs.folder) + "   ·   " + accessLabel(s.prefs.access) + "   ·   " +
                      Str::number(s.prefs.ram) + " MiB",
        155);
    c.btn({end - 133, y + 12, 109, 36}, "编辑配置", "edit", {Op::Config}, "defaults", Light);
    y += 66;
    const bool hasMcp = QFileInfo("E:/Agents/MCP/server.py").isFile();
    if (hasMcp)
        row("shield", "本机 MCP", "沿用已有的目录权限，独立于手动窗口", 180);
    else
        row("shield", "本机数据", "账号偏好、额度缓存和窗口记录保存在本机", 180);
    c.btn({end - 147, y + 12, 123, 36}, "打开目录", "open",
          {Op::OpenFiles, hasMcp ? Str("E:/Agents/MCP") : QFileInfo(b.book.file).absolutePath()}, "data-folder", Light);
    y += 99;
    auto& v = s.prefs;
    heading("同步与外观", s.local ? 267 : 333);
    row("refresh", "启动时同步额度", "打开应用时检查未归档账号");
    c.toggle({end - 69, y + 19, 45, 25}, v.autoRefresh, {Op::Switch, "auto"}, "auto");
    y += 66;
    row("clock", "定时刷新额度", "按设定间隔查询账号，单位为分钟");
    segments(c, {end - 310, y + 11, 286, 38}, {"关闭", "15", "30", "60"},
             QList<int>{0, 15, 30, 60}.indexOf(v.quotaMinutes), "quota");
    y += 66;
    if (!s.local) {
        row("chip", "监测容器状态", "采集运行状态与内存，单位为秒");
        segments(c, {end - 310, y + 11, 286, 38}, {"6", "12", "30", "60"},
                 QList<int>{6, 12, 30, 60}.indexOf(v.poll), "poll");
        y += 66;
    }
    row("settings", "界面动效", "侧栏滑动、滚动与指针反馈");
    c.toggle({end - 69, y + 19, 45, 25}, v.motion, {Op::Switch, "motion"}, "motion");
    y += 78;
    return y;
}
} // namespace desk
