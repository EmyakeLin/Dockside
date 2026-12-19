#include "desk.h"
#include "tools.h"
namespace desk {
using namespace ink;
Desk::Desk(Backend& backend) : b(backend), s(b.state) {
    setWindowTitle("泊舟");
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowMinMaxButtonsHint);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMinimumSize(940, 620);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    elapsed.start();
    auto area = screen()->availableGeometry();
    resize(qMin(1250, area.width() - 36), qMin(838, area.height() - 36));
    move(area.center() - rect().center());
    int corners = 2;
    DwmSetWindowAttribute(HWND(winId()), 33, &corners, sizeof(corners));
    auto edit = [&](Str ph, int n) {
        auto v = new QLineEdit(this);
        v->setFont(Theme::font(14));
        v->setPlaceholderText(ph);
        v->setMaxLength(n);
        v->setStyleSheet("QLineEdit {border:1px solid "
                         "#e7cfd9;border-radius:10px;color:#2b1f24;background:#fff;padding:0 "
                         "11px;selection-background-color:#7a2245;}QLineEdit:focus{border:1px solid "
                         "#7a2245; background:#fffafd;}");
        v->installEventFilter(this);
        v->hide();
        return v;
    };
    alias = edit("给账号取一个名字", 36);
    path = edit("选择 Windows 文件夹", 1024);
    search = edit("搜索账号", 36);
    connect(search, &QLineEdit::textChanged, this, [&] {
        content.reset();
        update();
    });
    b.changed = [this] { update(); };
    b.notify = [this](Str msg) { say(msg); };
    toast.setSingleShot(true);
    connect(&toast, &QTimer::timeout, this, [this] {
        message.clear();
        update();
    });
    tooltip.setSingleShot(true);
    connect(&tooltip, &QTimer::timeout, this, [this] {
        auto h = at(cursor);
        if (!h.tip.isEmpty() && h.id == hover)
            QToolTip::showText(mapToGlobal(cursor.toPoint()), h.tip, this);
    });
    connect(&animation, &QTimer::timeout, this, [this] { advance(); });
    animation.start(16);
}
void Desk::shortcut(int choice) {
    if (choice < 1 || choice > 4)
        return;
    if (sheet != Sheet::None) {
        say("请先完成当前操作或按 Esc 返回");
        return;
    }
    b.switchTo(true);
    navigate(Page::Home);
    if (choice == 1)
        return;
    auto id = QStringList{"", "", "pc-codex", "pc-agy", "pc-second"}.at(choice);
    if (auto a = s.by(id)) {
        if (a->hidden)
            present(Sheet::Account, id);
        else {
            d.attach = false;
            present(Sheet::Launch, id);
        }
    }
}
bool Desk::nativeEvent(const QByteArray& t, void* raw, qintptr* result) {
    auto msg = static_cast<MSG*>(raw);
    if (msg->message == WM_APP + 772 && msg->wParam >= 1 && msg->wParam <= 4) {
        int choice = int(msg->wParam);
        QTimer::singleShot(0, this, [this, choice] { shortcut(choice); });
        *result = 1;
        return true;
    }
    return QWidget::nativeEvent(t, raw, result);
}
void Desk::say(Str m) {
    message = m;
    toast.start(4100);
    update();
}
void Desk::navigate(Page p) {
    if (sheet != Sheet::None)
        dismiss();
    page = p;
    filter = 0;
    search->clear();
    content.reset();
    kbd.clear();
    hover.clear();
    setFocus();
    update();
}
void Desk::present(Sheet next, Str id) {
    if (!id.isEmpty())
        if (auto a = s.by(id))
            d.a = *a;
    sheet = next;
    closing = false;
    side.reset();
    kbd.clear();
    setFocus();
    hover.clear();
    if (next == Sheet::Edit || next == Sheet::Assign || next == Sheet::Settings || next == Sheet::Launch) {
        alias->setText(d.a.name);
        path->setText(winPath(d.a.folder));
    }
    if (next == Sheet::Edit) {
        QTimer::singleShot(230, this, [this] {
            if (sheet == Sheet::Edit) {
                alias->setFocus();
                alias->selectAll();
            }
        });
    }
    update();
}
void Desk::dismiss() {
    closing = true;
    setFocus();
    kbd.clear();
    hover.clear();
    alias->hide();
    path->hide();
    update();
}
void Desk::confirm(Act a, Str title, Str body) {
    d.confirm = a;
    d.title = title;
    d.description = body;
    present(Sheet::Danger);
}
void Desk::advance() {
    bool redraw = false;
    auto glide = [&](double& v, double end, double eps = .005) {
        if (v == end)
            return;
        v = (!s.prefs.motion || fabs(end - v) < eps) ? end : v + (end - v) * .27;
        redraw = true;
    };
    glide(reveal, closing || sheet == Sheet::None ? 0. : 1.);
    if (closing && reveal == 0) {
        sheet = Sheet::None;
        closing = false;
        redraw = true;
    }
    glide(content.y, content.goal, .4);
    glide(side.y, side.goal, .4);
    glide(navTop, int(page) * 52., .3);
    if (!hover.isEmpty())
        heat[hover];
    for (auto i = heat.begin(); i != heat.end();) {
        glide(i.value(), i.key() == hover ? 1. : 0.);
        if (i.value() == 0 && i.key() != hover)
            i = heat.erase(i);
        else
            ++i;
    }
    bool busy = !s.refreshing.isEmpty() || !s.launching.isEmpty() || s.testing || s.scanning;
    if (redraw || (busy && elapsed.elapsed() / 16 % 3 == 0))
        update();
    int desired = redraw ? 16 : busy ? 32 : 40;
    if (animation.interval() != desired)
        animation.setInterval(desired);
}
void Desk::field(QLineEdit* e, R r) {
    if (!r.isValid()) {
        e->hide();
        return;
    }
    e->setGeometry(r.toAlignedRect());
    e->show();
}
void Desk::setScroll(Canvas& c, Scroll& sc, R area, double end) {
    sc.max = qMax(0., end + sc.y - area.bottom());
    sc.goal = qMin(sc.goal, sc.max);
    sc.track = area.adjusted(area.width() - 10, 4, -4, -5);
    if (sc.max < .5) {
        sc.thumb = {};
        return;
    }
    double h = sc.track.height(), bar = qMax(42., h * h / (h + sc.max));
    sc.thumb = R(sc.track.x(), sc.track.y() + (h - bar) * qMin(1., sc.y / sc.max), 5, bar);
    c.box(sc.thumb, dragging ? sub : Color("#d9beca"), 2.5);
}
void Desk::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform |
                           QPainter::TextAntialiasing);
    hits.clear();
    Canvas c(painter, hits, heat, down, kbd, elapsed.elapsed(), rect());
    double W = width(), H = height();
    railW = W < 1110 ? 174 : 202;
    left = railW + (W < 1110 ? 24 : 32);
    span = W - 2 * left + railW;
    bodyY = 106;
    QRadialGradient backdrop(W * .48, -H * .18, H * 1.4);
    backdrop.setColorAt(0, Color("#fff0f5"));
    backdrop.setColorAt(.55, paper);
    backdrop.setColorAt(1, Color("#fbe8f0"));
    painter.fillRect(rect(), backdrop);
    chrome(c);
    mainPage(c);
    if (sheet != Sheet::None) {
        hits.clear();
        search->hide();
        painter.fillRect(rect(), Color(43, 31, 36, int(57 * reveal)));
        modalW = qMin(502., W * .5);
        modalX = W - modalW * reveal;
        c.hit(R(0, 0, modalX, H), {Op::Dismiss}, "outside");
        c.clip = R(modalX, 0, modalW, H);
        drawer(c);
    } else {
        alias->hide();
        path->hide();
    }
    if (!message.isEmpty()) {
        double w = qMin(W - 48, Theme::width(message) + 44), x = (W - w) * .5;
        c.box({x, H - 76, w, 48}, text, 14);
        c.label(R(x + 11, H - 76, w - 22, 48), message, 14, panel, 400, Center);
    }
    c.box(R(0, 0, W, H), Qt::transparent, 0, Color(122, 34, 69, 27));
}
Hit Desk::at(Pt pos) const {
    for (auto i = hits.crbegin(); i != hits.crend(); ++i)
        if (i->rect.contains(pos))
            return *i;
    return {};
}
Qt::Edges Desk::edges(Pt p) const {
    Qt::Edges e;
    if (isMaximized())
        return e;
    if (p.x() < 5)
        e |= Qt::LeftEdge;
    if (p.x() > width() - 5)
        e |= Qt::RightEdge;
    if (p.y() < 5)
        e |= Qt::TopEdge;
    if (p.y() > height() - 5)
        e |= Qt::BottomEdge;
    return e;
}
void Desk::mouseMoveEvent(QMouseEvent* e) {
    cursor = e->position();
    auto h = at(cursor);
    auto& sc = sheet == Sheet::None ? content : side;
    if (dragging) {
        sc.y = sc.goal = qBound(0.,
                                (cursor.y() - dragOffset - sc.track.top()) * sc.max /
                                    (sc.track.height() - sc.thumb.height()),
                                sc.max);
        update();
        return;
    }
    if (hover != h.id) {
        QToolTip::hideText();
        hover = h.id;
        tooltip.start(580);
        animation.setInterval(16);
        update();
    }
    auto edge = edges(cursor);
    auto shape = Qt::ArrowCursor;
    if (edge) {
        if (edge == (Qt::LeftEdge | Qt::TopEdge) || edge == (Qt::RightEdge | Qt::BottomEdge))
            shape = Qt::SizeFDiagCursor;
        else if (edge == (Qt::TopEdge | Qt::RightEdge) || edge == (Qt::LeftEdge | Qt::BottomEdge))
            shape = Qt::SizeBDiagCursor;
        else
            shape = (edge & (Qt::LeftEdge | Qt::RightEdge)) ? Qt::SizeHorCursor : Qt::SizeVerCursor;
    } else if (!hover.isEmpty() && hover != "outside")
        shape = Qt::PointingHandCursor;
    setCursor(shape);
}
void Desk::leaveEvent(QEvent*) {
    hover.clear();
    update();
}
void Desk::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton)
        return;
    auto p = e->position();
    auto edge = edges(p);
    if (edge) {
        windowHandle()->startSystemResize(edge);
        return;
    }
    setFocus();
    kbd.clear();
    auto& sc = sheet == Sheet::None ? content : side;
    if (sc.thumb.isValid() && sc.thumb.adjusted(-6, -2, 4, 2).contains(p)) {
        dragging = true;
        dragOffset = p.y() - sc.thumb.top();
        return;
    }
    down = at(p).id;
    if (down.isEmpty() && p.y() < 45 && sheet == Sheet::None)
        windowHandle()->startSystemMove();
    update();
}
void Desk::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton)
        return;
    dragging = false;
    auto h = at(e->position());
    auto was = down;
    down.clear();
    if (!was.isEmpty() && was == h.id)
        dispatch(h.act);
    update();
}
void Desk::mouseDoubleClickEvent(QMouseEvent* e) {
    if (sheet == Sheet::None && e->position().y() < 42 && at(e->position()).id.isEmpty())
        dispatch({Op::WinSize});
}
void Desk::wheelEvent(QWheelEvent* e) {
    auto& sc = sheet == Sheet::None ? content : side;
    sc.move(e->pixelDelta().y() ? -e->pixelDelta().y() : -e->angleDelta().y() * .64);
    animation.setInterval(16);
    QToolTip::hideText();
    e->accept();
}
bool Desk::eventFilter(QObject* o, QEvent* e) {
    if (e->type() == QEvent::KeyPress) {
        int k = static_cast<QKeyEvent*>(e)->key();
        if (k == Qt::Key_Escape) {
            if (sheet != Sheet::None)
                dismiss();
            else
                search->clear();
            setFocus();
            return true;
        }
        if (k == Qt::Key_Return || k == Qt::Key_Enter) {
            if (o == search)
                setFocus();
            else if (sheet == Sheet::Launch)
                dispatch({Op::Start});
            else if (sheet == Sheet::Assign)
                dispatch({Op::Hold});
            else
                dispatch({Op::Save});
            return true;
        }
    }
    return QWidget::eventFilter(o, e);
}
void Desk::keyPressEvent(QKeyEvent* e) {
    int key = e->key();
    if (key == Qt::Key_Escape) {
        if (sheet != Sheet::None)
            dismiss();
        else
            kbd.clear();
    } else if (key == Qt::Key_F5) {
        b.scan();
        b.sync();
    } else if (key == Qt::Key_N && e->modifiers().testFlag(Qt::ControlModifier) && sheet == Sheet::None)
        dispatch({Op::NewWindow});
    else if (key == Qt::Key_PageDown || key == Qt::Key_PageUp)
        (sheet == Sheet::None ? content : side).move((key == Qt::Key_PageUp ? -1. : 1.) * height() * .68);
    else if (key == Qt::Key_Tab || key == Qt::Key_Down || key == Qt::Key_Up || key == Qt::Key_Backtab) {
        int n = hits.size(), i = 0;
        if (!n)
            return;
        for (; i < n; i++)
            if (hits[i].id == kbd)
                break;
        int step = (key == Qt::Key_Backtab || key == Qt::Key_Up) ? -1 : 1;
        if (i == n)
            i = step < 0 ? 0 : -1;
        i = (i + step + n) % n;
        if (hits[i].id == "outside")
            i = (i + step + n) % n;
        kbd = hits[i].id;
    } else if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) {
        for (auto h : hits)
            if (h.id == kbd) {
                dispatch(h.act);
                break;
            }
    } else
        QWidget::keyPressEvent(e);
    update();
}
void Desk::chooseFolder() {
    auto v = QFileDialog::getExistingDirectory(
        this, "选择工作目录", path->text(), QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!v.isEmpty())
        path->setText(winPath(v));
}
void Desk::commit(Act a) {
    if (a.op == Op::Stop)
        b.stop(a.key);
    if (a.op == Op::Close)
        b.closeSession(a.key);
    if (a.op == Op::Logout)
        b.logout(a.key);
    if (a.op == Op::Archive || a.op == Op::Restore)
        b.save([a](State& st) {
            if (auto acct = st.by(a.key))
                acct->hidden = a.op == Op::Archive;
        });
    if (a.op == Op::Clean)
        b.cleanup();
    dismiss();
}
void Desk::open(Act a) {
    if (a.op == Op::NewWindow) {
        auto acct = s.by(a.key);
        if (!acct) {
            present(Sheet::Launch);
            d.a = {};
            d.attach = false;
            return;
        }
        if (acct->login == 0) {
            b.open(*acct, "login");
            if (sheet != Sheet::None)
                dismiss();
            return;
        }
        d.attach = s.held(a.key);
        present(Sheet::Launch, a.key);
    } else if (a.op == Op::Choose) {
        if (auto acct = s.by(a.key)) {
            d.a = *acct;
            path->setText(winPath(d.a.folder));
            d.attach = s.held(a.key);
            side.reset();
            if (sheet == Sheet::Hold)
                present(Sheet::Assign, a.key);
        }
    } else if (a.op == Op::Start) {
        if (d.a.id.isEmpty()) {
            say("请先选择一个账号");
            return;
        }
        auto m = s.held(d.a.id);
        if (d.a.login == 0)
            b.open(d.a, "login");
        else if (d.attach && m)
            b.open(d.a, "attach", m->name);
        else {
            d.a.folder = QDir::fromNativeSeparators(path->text().trimmed());
            if (!validFolder(d.a.folder, d.a.host()) || !QFileInfo(d.a.folder).isDir()) {
                say(d.a.host() ? "请选择现有的本地目录，路径中不能含逗号或分号"
                               : "请选择 C、D 或 E 盘中已存在的目录");
                return;
            }
            b.open(d.a, "window");
        }
        dismiss();
        navigate(Page::Windows);
    }
}
void Desk::dispatch(Act a) {
    if (closing)
        return;
    auto acct = s.by(a.key);
    auto holder = s.machine(a.key);
    auto token = a.key;
    animation.setInterval(16);
    QToolTip::hideText();
    switch (a.op) {
    case Op::ManageTools:
        Toolchain::dialog(this, false);
        if (s.local)
            b.sync();
        break;
    case Op::WinMin:
        showMinimized();
        break;
    case Op::WinSize:
        if (isMaximized())
            showNormal();
        else
            showMaximized();
        break;
    case Op::WinClose:
        close();
        break;
    case Op::Environment:
        b.switchTo(!s.local);
        navigate(Page::Home);
        break;
    case Op::Go:
        if (Page(a.value) == Page::Docker)
            b.switchTo(false);
        navigate(Page(a.value));
        break;
    case Op::Dismiss:
        dismiss();
        break;
    case Op::Refresh:
        b.scan();
        if (a.value != 1)
            b.sync(a.key);
        break;
    case Op::Inspect:
        if (acct)
            present(Sheet::Account, a.key);
        break;
    case Op::Create:
        d.a = {nonce(12),      "",
               "codex",        s.local ? "host" : "ui",
               s.prefs.folder, s.local ? "project" : s.prefs.access,
               s.prefs.ram};
        d.creating = true;
        present(Sheet::Edit);
        break;
    case Op::Edit:
        if (acct) {
            d.creating = false;
            present(Sheet::Edit, a.key);
        }
        break;
    case Op::Details:
        if (holder) {
            d.machine = a.key;
            present(Sheet::Detail);
        }
        break;
    case Op::Archive:
        if (acct)
            confirm(
                a, "归档 " + acct->name + "？",
                "账号会从工作台隐藏，并停止自动刷新。登录数据和正在运行的窗口都会保留，可在账号池恢复。");
        break;
    case Op::Restore:
        commit(a);
        break;
    case Op::Logout:
        if (acct)
            confirm(a, "退出 " + acct->name + "？",
                    acct->host()
                        ? "将退出此 Windows CLI 账号。使用同一登录配置的其他窗口可能也需要重新登录。"
                        : "将清除此登录卷中的 Codex 登录状态。共用这个账号的启动器和 MCP 也需要重新登录。");
        break;
    case Op::Login:
        if (acct) {
            b.open(*acct, "login");
            if (sheet != Sheet::None)
                dismiss();
        }
        break;
    case Op::Check:
        b.check();
        break;
    case Op::Proxy:
        if (auto user = s.by("ui"))
            b.open(*user, "proxy");
        break;
    case Op::Clean:
        confirm(a, "释放空闲代理？", "只回收没有任务使用的代理通道和网关。下次启动任务会按需重新创建。");
        break;
    case Op::Stop:
        if (holder)
            confirm(a, "停止容器？",
                    a.key + "\n容器内的进程会退出，未保存的输入可能丢失。已挂载的文件和登录卷会保留。");
        break;
    case Op::Close:
        confirm(a, "关闭窗口？",
                s.local ? "将关闭本机终端及其中的进程，未发送的输入可能丢失。"
                        : "未发送的输入会丢失。按需容器将随窗口退出，常驻容器可再次连接。");
        break;
    case Op::Tile:
        b.tiles();
        break;
    case Op::Focus:
    case Op::Minimize:
        b.focusSession(token, a.op == Op::Minimize);
        break;
    case Op::Browse:
        chooseFolder();
        break;
    case Op::OpenFiles: {
        Str dir = a.key.isEmpty() ? s.prefs.folder : a.key;
        if (!QFileInfo(dir).isDir() || !QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))
            say("无法打开文件夹，请检查路径");
        break;
    }
    case Op::Copy:
        QApplication::clipboard()->setText(token);
        say("已复制");
        break;
    case Op::NewWindow:
    case Op::Choose:
    case Op::Start:
        open(a);
        break;
    case Op::Select:
        present(Sheet::Launch);
        d.a = {};
        break;
    case Op::Prepare:
        present(Sheet::Hold);
        break;
    case Op::Assign:
        if (acct)
            present(Sheet::Assign, a.key);
        break;
    case Op::Config:
        d.a = {nonce(12), "默认", "codex", s.local ? "host" : "ui", s.prefs.folder, s.prefs.access, s.prefs.ram};
        present(Sheet::Settings);
        break;
    case Op::Confirm:
        commit(d.confirm);
        break;
    case Op::Save:
    case Op::Hold: {
        if (sheet == Sheet::Edit)
            d.a.name = alias->text().trimmed();
        d.a.folder = QDir::fromNativeSeparators(path->text().trimmed());
        if (d.a.name.isEmpty()) {
            say("请输入账号名称");
            return;
        }
        if (!AccountBook::valid(d.a) || !QFileInfo(d.a.folder).isDir()) {
            say(d.a.host() ? "请选择现有的本地目录，路径中不能含逗号或分号"
                           : "请选择 C、D 或 E 盘的现有目录，路径中不能含逗号或分号");
            return;
        }
        if (sheet == Sheet::Settings) {
            if (!b.save([this](State& st) {
                    st.prefs.folder = d.a.folder;
                    st.prefs.access = d.a.access;
                    st.prefs.ram = d.a.memory;
                }))
                return;
            say("新账号默认值已保存");
        } else {
            for (auto& x : s.accounts)
                if (x.host() == d.a.host() && x.id != d.a.id &&
                    x.name.compare(d.a.name, Qt::CaseInsensitive) == 0) {
                    say("请换一个未使用的账号名");
                    return;
                }
            if (!b.accountSave(d.a, a.value == 1))
                return;
            if (a.op == Op::Hold)
                b.open(d.a, "hold");
        }
        dismiss();
        break;
    }
    case Op::Filter:
        filter = a.value;
        content.reset();
        break;
    case Op::Switch:
        b.save([&](State& st) {
            if (token == "auto")
                st.prefs.autoRefresh = !st.prefs.autoRefresh;
            else
                st.prefs.motion = !st.prefs.motion;
        });
        break;
    case Op::Field: {
        auto v = a.value;
        if (token == "mem")
            d.a.memory = QList<int>{384, 512, 640, 768, 896}.value(v, 896);
        if (token == "access")
            d.a.access = QStringList{"read", "project", "all"}.value(v);
        if (token == "lane")
            d.a.lane = QStringList{"ui", "api", "review"}.value(v);
        if (token == "vendor") {
            d.a.provider = v ? "agy" : "codex";
            d.a.lane = v ? "api" : "ui";
        }
        if (token == "reuse")
            d.attach = !v;
        if (token == "poll" || token == "quota") {
            b.save([&](State& st) {
                if (token == "poll")
                    st.prefs.poll = QList<int>{6, 12, 30, 60}.value(v);
                else
                    st.prefs.quotaMinutes = QList<int>{0, 15, 30, 60}.value(v);
            });
            b.timers();
        }
        break;
    }
    default:
        break;
    }
    update();
}
} // namespace desk
