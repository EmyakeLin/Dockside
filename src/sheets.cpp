#include "desk.h"
namespace desk {
using namespace ink;
static void face(Canvas& c, R r, const Account& a, Str hint = {}) {
    c.icon({r.left(), r.top() + 3, 46, 46}, a.provider);
    c.label({r.left() + 61, r.top(), r.width() - 69, 28}, a.name, 17, text, 600);
    c.label({r.left() + 61, r.top() + 28, r.width() - 65, 23},
            hint.isEmpty() ? a.vendor() + "   ·   " + a.status() : hint, 13, sub);
}
void Desk::drawer(Canvas& c) {
    double x = modalX, w = modalW, H = height(), l = x + 30, W = w - 60;
    double top = 86, foot = H - 84;
    bool pick = sheet == Sheet::Hold || (sheet == Sheet::Launch && d.a.id.isEmpty());
    bool edit = sheet == Sheet::Edit, setting = sheet == Sheet::Settings, launch = sheet == Sheet::Launch,
         bind = sheet == Sheet::Assign;
    bool forcedLogin = launch && d.a.login == 0;
    Str title = sheet == Sheet::Danger    ? d.title
                : sheet == Sheet::Detail  ? "容器详情"
                : sheet == Sheet::Account ? "账号详情"
                : edit                    ? (d.creating ? "添加账号" : "编辑账号")
                : setting                 ? "新账号默认配置"
                : sheet == Sheet::Hold    ? "分配给哪个账号"
                : bind                    ? "分配常驻容器"
                : pick                    ? "选择账号"
                                          : "新建窗口";
    c.p.fillRect(R(x, 0, w, H), panel);
    c.label({l, 21, W - 40, 41}, title, 22, text, 600);
    c.btn({x + w - 61, 23, 36, 36}, "", "close", {Op::Dismiss}, "dismiss", Quiet, "返回  Esc");
    c.line({l, top - 6}, {l + W, top - 6});
    R area(x, top, w, foot - top);
    c.p.save();
    c.p.setClipRect(area);
    c.clip = area;
    bool showPath = edit || bind || setting || (launch && !pick && !forcedLogin && !d.attach);
    if (!showPath || closing)
        path->hide();
    if (!edit || closing)
        alias->hide();
    double y = top + 14 - qRound(side.y);
    R r(l, y, W, H);
    if (pick)
        y = picker(c, r);
    else if (sheet == Sheet::Account)
        y = accountDetail(c, r);
    else if (sheet == Sheet::Detail)
        y = machine(c, r);
    else if (sheet == Sheet::Danger) {
        c.box({l, y + 10, W, 116}, Color("#fff4ec"), 14);
        c.icon({l + 17, y + 29, 24, 24}, "alert", orange);
        c.paragraph({l + 56, y + 28, W - 75, 96}, d.description, 14, text);
        y += 144;
    } else
        y = form(c, r);
    setScroll(c, side, area, y + 20);
    c.p.restore();
    c.clip = {x, 0, w, H};
    c.line({l, foot + 1}, {l + W, foot + 1});
    auto primary = [&](Str name, Str icon, Act act, Btn style = Strong) {
        c.btn({l + W - 171, foot + 21, 171, 41}, name, icon, act, "submit", style);
    };
    auto alt = [&](Str name, Str icon, Act act, Btn style = Light) {
        c.btn({l, foot + 21, 136, 41}, name, icon, act, "alt", style);
    };
    if (sheet == Sheet::Danger) {
        alt("取消", "", {Op::Dismiss});
        Str action = d.confirm.op == Op::Stop      ? "停止容器"
                     : d.confirm.op == Op::Archive ? "确认归档"
                     : d.confirm.op == Op::Logout  ? "退出登录"
                     : d.confirm.op == Op::Clean   ? "释放空闲"
                                                   : "关闭窗口";
        primary(action, "", {Op::Confirm}, Red);
    } else if (pick) {
        alt("添加账号", "plus", {Op::Create});
        primary("取消", "", {Op::Dismiss}, Light);
    } else if (sheet == Sheet::Account) {
        if (auto a = s.by(d.a.id)) {
            alt("编辑账号", "edit", {Op::Edit, a->id});
            if (a->hidden)
                primary("恢复账号", "archive", {Op::Restore, a->id});
            else if (a->login == 0)
                primary("登录", "enter", {Op::Login, a->id});
            else
                primary("新建窗口", "plus", {Op::NewWindow, a->id});
        }
    } else if (sheet == Sheet::Detail) {
        auto m = s.machine(d.machine);
        if (m && m->owned())
            alt("停止容器", "stop", {Op::Stop, d.machine}, Red);
        if (m && m->role == "hold")
            primary("连接容器", "open", {Op::NewWindow, m->id});
        else
            primary("完成", "check", {Op::Dismiss});
    } else if (launch) {
        alt("换个账号", "users", {Op::Select});
        primary(forcedLogin ? "登录"
                : d.attach  ? "连接容器"
                : s.local   ? "在本机打开"
                            : "启动窗口",
                forcedLogin ? "enter" : "open", {Op::Start});
    } else if (edit && d.creating) {
        alt("仅保存", "", {Op::Save});
        primary("保存并登录", "enter", {Op::Save, {}, 1});
    } else {
        alt("取消", "", {Op::Dismiss});
        primary(bind ? "分配并启动" : "保存", bind ? "cube" : "check", {bind ? Op::Hold : Op::Save});
    }
}
double Desk::picker(Canvas& c, R r) {
    double y = r.y(), x = r.x(), w = r.width();
    int count = 0;
    c.label({x, y, w, 30},
            s.local                ? "Windows 本机  ·  使用本机工具链"
            : sheet == Sheet::Hold ? "选择尚未分配常驻容器的账号"
                                   : "Docker  ·  使用独立容器和代理",
            14, sub);
    y += 45;
    for (auto& a : s.accounts) {
        if (a.hidden || a.host() != s.local ||
            (sheet == Sheet::Hold && (s.held(a.id) || s.launching.contains(a.id))))
            continue;
        ++count;
        Str id = "pick" + a.id;
        R box(x, y, w, 86);
        c.box(box, paper, 14);
        c.hot(box, id);
        c.hit(box, {Op::Choose, a.id}, id);
        face(c, {x + 17, y + 17, w - 55, 54}, a,
             a.status() + "    " +
                 (s.local        ? winPath(a.folder)
                  : s.held(a.id) ? "已有常驻容器"
                                 : laneLabel(a.lane)));
        c.icon({x + w - 39, y + 33, 20, 20}, "right", sub);
        y += 98;
    }
    if (!count) {
        c.label({x, y, w, 50}, "没有可选账号，可以添加账号后再试。", 14, muted);
        y += 50;
    }
    return y;
}
double Desk::accountDetail(Canvas& c, R r) {
    auto a = s.by(d.a.id);
    double x = r.x(), w = r.width(), y = r.y();
    if (!a)
        return y;
    face(c, {x, y, w - 119, 56}, *a, (a->host() ? "Windows" : "Docker") + Str("   ·   ") + a->status());
    c.btn({x + w - 112, y + 6, 112, 38}, "刷新额度", "refresh", {Op::Refresh, a->id}, "refreshOne", Light,
          {}, s.refreshing.contains(a->id));
    y += 73;
    if (!a->issue.isEmpty()) {
        c.label({x, y, w, 24}, a->issue, 13, orange);
        y += 32;
    }
    c.label({x, y, w * .48, 28}, "剩余额度", 16, text, 600);
    c.label({x + w * .45, y, w * .55, 28}, a->updated ? "更新于 " + clockTime(a->updated) : "尚未同步", 12,
            muted, 400, Right);
    y += 41;
    for (auto group : a->groups()) {
        QList<Quota> entries;
        for (auto& q : a->quotas)
            if (q.group == group)
                entries << q;
        c.box({x, y, w, 52 + entries.size() * 54.}, paper, 14);
        c.label({x + 17, y + 9, w - 34, 25}, group, 14, accent, 600);
        y += 42;
        for (auto& q : entries) {
            c.label({x + 17, y, 98, 22}, q.period, 13, text, 500);
            c.label({x + 114, y, w - 217, 22}, whenReset(q.reset), 12, muted);
            c.label({x + w - 105, y, 87, 22}, percent(q.left), 15, text, 600, Right, true);
            c.gauge({x + 17, y + 31, w - 34, 6}, q.left, a->google() ? Color("#4ab7c6") : accent);
            y += 54;
        }
        y += 24;
    }
    if (a->quotas.isEmpty()) {
        c.label({x, y, w, 30}, a->login == 0 ? "登录后可查看各周期额度" : "服务商暂未返回额度", 14, muted);
        y += 55;
    }
    y += 8;
    c.label({x, y, w, 26}, "运行配置", 16, text, 600);
    y += 38;
    auto prop = [&](Str name, Str value) {
        c.label({x, y, 98, 32}, name, 13, muted);
        c.label({x + 99, y, w - 99, 32}, value, 13, text, 500, Right);
        y += 34;
    };
    prop("工作目录", winPath(a->folder));
    if (a->host()) {
        prop("运行环境", "Windows  ·  " + a->vendor());
        if (!a->google())
            prop("文件权限", accessLabel(a->access));
        prop("登录配置", a->primary() ? "本机当前配置" : "独立 Codex 目录");
    } else {
        prop("启动参数", laneLabel(a->lane) + "   ·   " + Str::number(a->memory) + " MiB   ·   " +
                             accessLabel(a->access));
        auto hold = s.held(a->id);
        if (!a->hidden)
            c.btn({x, y + 8, w, 38}, hold ? "查看常驻容器" : "分配常驻容器", "cube",
                  hold ? Act{Op::Details, hold->name} : Act{Op::Assign, a->id}, "bindone", Light, {},
                  s.launching.contains(a->id));
        if (!a->hidden)
            y += 61;
    }
    y += 16;
    if (!a->hidden && !a->primary())
        c.btn({x, y, 119, 36}, "归档账号", "archive", {Op::Archive, a->id}, "archive", Quiet);
    if (!a->hidden && a->login == 1 && (!a->google() || a->host()))
        c.btn({x + w - 118, y, 118, 36}, "退出登录", "enter", {Op::Logout, a->id}, "logout", Quiet);
    return y + 41;
}
double Desk::form(Canvas& c, R r) {
    auto& a = d.a;
    double x = r.x(), w = r.width(), y = r.y();
    auto input = [&](QLineEdit* e, R box) {
        if (!closing && box.top() > 85 && box.bottom() < height() - 84 && reveal > .96)
            field(e, box);
        else
            e->hide();
    };
    if (sheet == Sheet::Edit) {
        if (d.creating && !s.local) {
            segments(c, {x, y, w, 42}, {"Codex", "Antigravity"}, a.google(), "vendor");
            y += 61;
        }
        if (d.creating && s.local) {
            c.label({x, y, w, 28}, "独立 Codex 账号", 17, text, 600);
            y += 35;
            c.paragraph({x, y, w, 55},
                        "新账号使用独立的本机登录目录。Antigravity 使用当前 Windows 登录配置。", 13, sub);
            y += 56;
        }
        c.label({x, y, w, 23}, "账号名", 14, text, 600);
        y += 31;
        input(alias, {x, y, w, 43});
        y += 64;
    } else if (sheet != Sheet::Settings) {
        face(c, {x, y, w, 54}, a, a.vendor() + "  ·  " + (s.local ? "Windows 本机" : "Docker 容器"));
        y += 74;
        if (sheet == Sheet::Launch && a.login == 0) {
            c.paragraph({x, y, w, 82},
                        "这个账号尚未登录。请在新打开的终端里完成授权，返回后即可查看额度和启动任务。", 14,
                        sub);
            return y + 86;
        }
        if (sheet == Sheet::Launch && s.held(a.id)) {
            segments(c, {x, y, w, 41}, {"连接常驻容器", "新建按需容器"}, d.attach ? 0 : 1, "reuse");
            y += 62;
            if (d.attach) {
                c.label({x, y, w, 28}, s.held(a.id)->name, 14, text, 600);
                y += 40;
                c.paragraph({x, y, w, 78},
                            "沿用容器创建时的目录、权限和内存上限。关闭此窗口后容器继续运行。");
                return y + 80;
            }
        }
    }
    c.label({x, y, w, 24}, "工作目录", 14, text, 600);
    y += 32;
    input(path, {x, y, w - 54, 43});
    c.btn({x + w - 44, y, 44, 43}, "", "folder", {Op::Browse}, "browse", Light, "选择文件夹");
    y += 66;
    if (s.local) {
        if (sheet == Sheet::Settings) {
            c.paragraph({x, y, w, 70}, "只影响新添加的账号。已有账号可在账号详情里单独更改目录。");
            return y + 70;
        }
        if (!a.google()) {
            c.label({x, y, w, 24}, "Codex 文件权限", 14, text, 600);
            y += 33;
            segments(c, {x, y, w, 42}, {"只读", "工作区读写", "三盘读写"},
                     a.access == "read"  ? 0
                     : a.access == "all" ? 2
                                         : 1,
                     "access");
            y += 62;
            if (a.access == "all") {
                c.box({x, y, w, 68}, warm, 12);
                c.paragraph(
                    {x + 14, y + 12, w - 28, 50},
                    "将 C、D、E 盘加入可写范围，可能影响个人资料和系统文件。仍受 Windows 和 CLI 权限限制。",
                    13, Color("#9b4b25"));
                y += 84;
            }
        }
        c.box({x, y, w, 94}, pale, 14);
        c.icon({x + 16, y + 16, 22, 22}, "monitor", accent);
        c.label({x + 50, y + 12, w - 66, 30}, "命令在 Windows 本机执行", 14, text, 600);
        c.paragraph({x + 50, y + 45, w - 68, 48},
                    a.google() ? "使用本机 Antigravity 的审批和权限设置。"
                               : "使用 Windows 工具链和本机网络，不启动 Docker。",
                    13, sub);
        return y + 98;
    }
    if (sheet != Sheet::Settings) {
        c.label({x, y, w, 24}, "代理通道", 14, text, 600);
        y += 32;
        segments(c, {x, y, w, 40}, {"通道 1", "通道 2", "通道 3"},
                 QStringList{"ui", "api", "review"}.indexOf(a.lane), "lane");
        y += 56;
    }
    c.label({x, y, w, 24}, "容器内存上限（MiB）", 14, text, 600);
    y += 32;
    segments(c, {x, y, w, 40}, {"384", "512", "640", "768", "896"},
             QList<int>{384, 512, 640, 768, 896}.indexOf(a.memory), "mem");
    y += 56;
    c.label({x, y, w, 24}, "文件权限", 14, text, 600);
    y += 32;
    segments(c, {x, y, w, 40}, {"目录只读", "目录读写", "三盘读写"},
             QStringList{"read", "project", "all"}.indexOf(a.access), "access");
    y += 55;
    if (a.access == "all") {
        c.box({x, y, w, 70}, warm, 12);
        c.icon({x + 14, y + 16, 19, 19}, "alert", orange);
        c.paragraph({x + 44, y + 13, w - 60, 55},
                    "允许读写 C、D、E 盘，包括个人文件和系统目录。请只对可信任务开启。", 13,
                    Color("#9b4b25"));
        y += 84;
    } else {
        c.label({x, y, w, 28}, "只挂载所选目录到 /workspace", 13, sub);
        y += 40;
    }
    if (sheet == Sheet::Assign) {
        c.paragraph({x, y, w, 52}, "容器将保持运行并占用内存。关闭终端后，可从容器管理页再次连接或停止。",
                    13, sub);
        y += 55;
    }
    return y;
}
double Desk::machine(Canvas& c, R r) {
    auto m = s.machine(d.machine);
    double x = r.x(), y = r.y(), w = r.width();
    if (!m) {
        c.label({x, y, w, 40}, "容器已退出", 16, sub);
        return y + 50;
    }
    c.icon({x, y + 9, 32, 32}, m->proxy() ? "net" : "cube", accent);
    c.label({x + 47, y, w - 48, 48}, s.label(*m), 19, text, 600);
    y += 67;
    auto prop = [&](Str name, Str value) {
        c.label({x, y, 100, 40}, name, 14, sub);
        c.label({x + 99, y, w - 99, 40}, value, 14, text, 500, Right);
        y += 46;
    };
    c.box({x, y, w, 51}, paper, 12);
    c.label({x + 12, y, w - 63, 51}, m->name, 13);
    c.btn({x + w - 47, y + 7, 38, 36}, "", "copy", {Op::Copy, m->name}, "copy", Ghost, "复制名称");
    y += 68;
    prop("镜像", m->providerImage);
    prop("开始时间", m->when);
    prop("内存占用", mib(m->used));
    prop("内存上限", m->limit ? mib(m->limit) : "未单独限制");
    if (!m->health.isEmpty())
        prop("健康检查", m->health);
    if (m->limit)
        c.gauge({x, y + 10, w, 7}, 100 * m->used / m->limit);
    y += 42;
    c.paragraph({x, y, w, 84}, m->owned()   ? "停止后保留工作文件和登录卷。"
                               : m->proxy() ? "此容器由代理管理器按需创建，可在容器页释放空闲通道。"
                                            : "该容器由外部启动器管理，请从原窗口结束任务。");
    return y + 88;
}
} // namespace desk
