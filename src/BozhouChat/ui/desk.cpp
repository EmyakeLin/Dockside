#include "desk.h"
#include <windowsx.h>
namespace bz {
#ifdef BOZHOU_CHECKS
void Desk::userTest() {
    userNarrow = false;
    auto c = current = new Chat(this);
    c->account.id = "unit";
    c->account.name = "Codex A";
    c->account.provider = "codex";
    c->account.hostShell = "bash";
    c->account.access = "project";
    c->folder = "E:/Projects/Bozhou";
    c->account.folder = c->folder;
    c->ready = true;
    pool << c->account;
    chats["unit"] = c;
    c->models = {{"astra", "GPT-6.3 Astra", {"low", "medium", "high"}, "high"}};
    c->model = "astra";
    c->level = "high";
    c->history = {{"sample", "恢复会话中的搜索词"}, {"x", "整理命令执行记录"}, {"y", "调整新窗口快捷键"}};
    syncEditor();
}
#endif
static void clearLayout(QLayout* l) {
    while (auto item = l->takeAt(0)) {
        if (auto w = item->widget()) {
            w->hide();
            w->deleteLater();
        } else if (auto child = item->layout())
            clearLayout(child);
        delete item;
    }
}
template <class T> static T* rowLayout(QWidget* w, int h = 0, int v = 0, int space = 0) {
    auto t = new T(w);
    t->setContentsMargins(h, v, h, v);
    t->setSpacing(space);
    return t;
}
using H = QHBoxLayout;
using V = QVBoxLayout;
static QLabel* label(Str name, int sz = 14, bool strong = false, bool quiet = false) {
    auto t = new QLabel(name);
    t->setFont(face(sz, strong));
    if (quiet)
        t->setObjectName("hint");
    t->setTextFormat(Qt::PlainText);
    t->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    return t;
}
static Button* btn(Str glyph, Str text, Str tip, std::function<void()> fire,
                   Button::Style style = Button::Bare) {
    auto b = new Button(glyph, text, tip, style);
    QObject::connect(b, &Button::clicked, b, [fire] { fire(); });
    return b;
}
static QScrollArea* flow(QVBoxLayout*& box) {
    auto area = new QScrollArea;
    auto w = new QWidget;
    area->setWidgetResizable(true);
    area->setFrameStyle(0);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setWidget(w);
    w->setAutoFillBackground(false);
    box = rowLayout<V>(w);
    box->setAlignment(Qt::AlignTop);
    return area;
}
static QMenu* popup(QWidget* owner) {
    auto menu = new QMenu(owner);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setFont(face(14));
    menu->setWindowFlag(Qt::NoDropShadowWindowHint);
    menu->setMinimumWidth(188);
    return menu;
}
static QAction* option(QMenu* m, Str t, std::function<void()> action, Str glyph = {},
                       bool selected = false) {
    auto a = m->addAction(ink.icon(selected ? "check" : glyph, selected ? ink.accentText : ink.ink, 16),
                          t.replace("&", "&&"));
    QObject::connect(a, &QAction::triggered, m, [action] { action(); });
    return a;
}
static void pop(QMenu* m, QWidget* owner, bool above = true) {
    auto s = m->sizeHint();
    auto pt = owner->mapToGlobal(QPoint(0, above ? -s.height() - 6 : owner->height() + 6));
    m->popup(pt);
}
static Str prettyTime(qint64 secs) {
    auto t = QDateTime::fromSecsSinceEpoch(secs).toLocalTime();
    return secs ? t.toString(t.date() == QDate::currentDate() ? "HH:mm" : "M/d") : Str();
}
static Str abbreviated(Str x, int max) {
    return QFontMetrics(face(14)).elidedText(x, Qt::ElideRight, max);
}
Desk::Desk(bool preview) : sample(preview), prefs("Bozhou", "Chat") {
    setObjectName("root");
    setWindowTitle("泊舟对话");
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowMinMaxButtonsHint);
    setMinimumSize(610, 478);
    resize(1190, 795);
    if (!sample) {
        ink.duo = prefs.value("duo", false).toBool();
        ink.night = prefs.value("dark", false).toBool();
        ink.accent = prefs.value("accent", "#20b4bf").toString();
        userNarrow = prefs.value("railHidden", false).toBool();
    }
    ink.reset();
    build();
    paintTheme();
    debounce.setInterval(26);
    debounce.setSingleShot(true);
    connect(&debounce, &QTimer::timeout, this, [this] { sync(); });
    auto bind = [this](Str keys, auto fn) {
        auto sc = new QShortcut(QKeySequence(keys), this);
        connect(sc, &QShortcut::activated, this, fn);
    };
    bind("Ctrl+N", [this] { requestNew(); });
    bind("Ctrl+B", [this] { toggle(); });
    bind("Ctrl+L", [this] { input->setFocus(); });
    bind("Ctrl+K", [this] {
        if (!rail->isVisible())
            toggle();
        if (rail->isVisible())
            search->setFocus();
        else
            selectionMenu();
    });
    bind("Escape", [this] {
        if (search->hasFocus()) {
            search->clear();
            input->setFocus();
        } else if (current && current->active)
            current->cancel();
    });
    bind("Ctrl+1", [this] {
        if (pool.size())
            pick(pool[0].id);
    });
    bind("Ctrl+2", [this] {
        if (pool.size() > 1)
            pick(pool[1].id);
    });
    bind("Ctrl+3", [this] {
        if (pool.size() > 2)
            pick(pool[2].id);
    });
    if (!sample)
        discover();
}
void Desk::build() {
    auto base = rowLayout<H>(this);
    rail = new QFrame;
    rail->setObjectName("rail");
    rail->setFixedWidth(248);
    main = new QFrame;
    main->setObjectName("page");
    base->addWidget(rail);
    base->addWidget(main, 1);
    railContent();
    panelContent();
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget*, QWidget* now) {
        compose->setProperty("focus", now == input);
        compose->style()->unpolish(compose);
        compose->style()->polish(compose);
        compose->update();
    });
}
void Desk::railContent() {
    auto pane = rowLayout<V>(rail, 15, 12, 6);
    auto brandLine = new H;
    brandLine->setContentsMargins(7, 2, 0, 8);
    brandLine->setSpacing(9);
    brand = new QLabel;
    brand->setFixedSize(37, 37);
    logotype = label("泊舟", 21, true);
    auto lockup = new V;
    lockup->setSpacing(0);
    lockup->addWidget(logotype);
    auto cap = label("D O C K S I D E", 9, true, true);
    lockup->addWidget(cap);
    brandLine->addWidget(brand);
    brandLine->addLayout(lockup);
    brandLine->addStretch();
    collapse = btn("panel", "", "收起侧栏  Ctrl+B", [this] { toggle(); }, Button::Link);
    brandLine->addWidget(collapse);
    pane->addLayout(brandLine);
    newChat = btn("plus", "新对话", "新对话  Ctrl+N", [this] { requestNew(); }, Button::Primary);
    newChat->setFixedHeight(42);
    newChat->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    pane->addWidget(newChat);
    pane->addSpacing(6);
    search = new QLineEdit;
    search->setFixedHeight(35);
    search->setClearButtonEnabled(true);
    search->setPlaceholderText("搜索会话");
    search->setAccessibleName("搜索历史会话");
    search->addAction(ink.icon("search", ink.hint, 14), QLineEdit::LeadingPosition);
    connect(search, &QLineEdit::textChanged, this, [this] {
        lastListing.clear();
        threadList();
    });
    connect(search, &QLineEdit::returnPressed, this, [this] {
        if (historyList->count())
            if (auto b = dynamic_cast<Button*>(historyList->itemAt(0)->widget()))
                b->click();
    });
    pane->addWidget(search);
    pane->addSpacing(7);
    auto bar = new H;
    bar->setContentsMargins(7, 0, 0, 0);
    historyCaption = label("历史会话", 12, true, true);
    historyCaption->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    recent = btn(
        "refresh", "", "刷新会话",
        [this] {
            if (current && current->ready)
                current->refresh();
            else
                discover();
        },
        Button::Link);
    recent->glyphSize = 15;
    recent->setFixedSize(29, 28);
    bar->addWidget(historyCaption, 1);
    bar->addWidget(recent);
    pane->addLayout(bar);
    scroll = flow(historyList);
    historyList->setSpacing(2);
    pane->addWidget(scroll, 1);
    auto row = new H;
    row->setSpacing(2);
    settings = btn("settings", "管理泊舟", "打开账号池、窗口和容器管理", [this] { openBook(); });
    theme = btn("palette", "", "选择主题与强调色", [this] { themeMenu(); });
    mode = btn("moon", "", "切换明暗", [this] {
        ink.night = !ink.night;
        paintTheme();
    });
    row->addWidget(settings);
    row->addStretch();
    row->addWidget(theme);
    row->addWidget(mode);
    pane->addLayout(row);
}
void Desk::panelContent() {
    auto col = rowLayout<V>(main);
    head = new QFrame;
    head->setFixedHeight(61);
    head->installEventFilter(this);
    auto top = rowLayout<H>(head, 14, 6, 3);
    railBtn = btn("panel", "", "显示侧栏  Ctrl+B", [this] { toggle(); });
    inbox = btn("plus", "", "新对话  Ctrl+N", [this] { requestNew(); });
    location = btn("folder", "工作目录", "选择项目", [this] { folderMenu(); });
    location->arrow = true;
    location->setMaximumWidth(238);
    title = label("", 14, true);
    title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    title->setAttribute(Qt::WA_TransparentForMouseEvents);
    top->addWidget(railBtn);
    top->addWidget(inbox);
    top->addSpacing(6);
    top->addWidget(location);
    top->addSpacing(8);
    top->addWidget(title, 1);
    rightInfo = btn("more", "", "会话选项", [this] { actionsMenu(); });
    rightInfo->glyphSize = 21;
    top->addWidget(rightInfo);
    top->addSpacing(9);
    auto mini = btn("min", "", "最小化", [this] { showMinimized(); });
    maxBtn = btn("max", "", "最大化或还原", [this] {
        if (isMaximized())
            showNormal();
        else
            showMaximized();
    });
    auto x = btn("close", "", "关闭", [this] { close(); });
    for (auto b : {mini, maxBtn, x}) {
        b->glyphSize = 16;
        b->setFixedSize(36, 32);
        top->addWidget(b);
    }
    col->addWidget(head);
    auto centerRow = new H;
    centerRow->setContentsMargins(0, 0, 0, 0);
    center = new QWidget;
    center->setMaximumWidth(896);
    center->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    hub = rowLayout<V>(center);
    hub->setContentsMargins(24, 0, 24, 16);
    centerRow->addStretch(1);
    centerRow->addWidget(center, 200);
    centerRow->addStretch(1);
    col->addLayout(centerRow, 1);
    // Blank and transcript layouts share a single live editor. Nothing floats over messages.
    hub->addStretch(4);
    art = new Panorama;
    art->setFixedHeight(143);
    hub->addWidget(art);
    promptTitle = label("开始新对话", 22, true);
    promptTitle->setAlignment(Qt::AlignCenter);
    promptTitle->setFixedHeight(48);
    hub->addWidget(promptTitle);
    feed = flow(stack);
    stack->setSpacing(17);
    stack->setContentsMargins(2, 8, 9, 12);
    feed->hide();
    hub->addWidget(feed, 40);
    auto sb = feed->verticalScrollBar();
    connect(sb, &QScrollBar::rangeChanged, this, [this, sb](int, int m) {
        if (sticky)
            sb->setValue(m);
    });
    connect(sb, &QScrollBar::valueChanged, this, [this, sb](int v) {
        if (feed->isVisible())
            sticky = (v >= sb->maximum() - 42);
    });
    ask = new QFrame;
    ask->setObjectName("ask");
    promptBox = rowLayout<V>(ask, 14, 12, 8);
    ask->hide();
    hub->addWidget(ask);
    auto msgRow = new H;
    msgRow->setSpacing(7);
    message = label("", 13, false, true);
    message->setWordWrap(true);
    message->setTextInteractionFlags(Qt::TextSelectableByMouse);
    retry = btn("refresh", "重新连接", "刷新工作位", [this] { discover(); }, Button::Link);
    retry->hide();
    msgRow->addWidget(message, 1);
    msgRow->addWidget(retry);
    hub->addLayout(msgRow);
    hub->addSpacing(13);
    compose = new QFrame;
    compose->setObjectName("compose");
    auto write = rowLayout<V>(compose, 12, 12, 9);
    auto line = new H;
    line->setContentsMargins(9, 6, 8, 0);
    input = new Composer;
    input->setPlaceholderText("给 Agent 分配任务…");
    input->setAccessibleName("消息输入");
    input->submit = [this] {
        if (current && current->waiting()) {
            notice("已保留草稿，等本轮结束后再发送。");
            return;
        }
        send();
    };
    input->references = [this](const QStringList& paths) { reference(paths); };
    input->setToolTip("Enter 发送，Shift+Enter 换行");
    line->addWidget(input);
    write->addLayout(line);
    connect(input, &QPlainTextEdit::textChanged, this, [this] { latch(); });
    controls = new H;
    controls->setSpacing(3);
    accountBtn = btn("users", "选择账号", "切换账号", [this] { accountMenu(); });
    accountBtn->arrow = true;
    accountBtn->glyphSize = 22;
    model = btn("", "默认模型", "选择模型", [this] { modelMenu(); }, Button::Bare);
    model->arrow = true;
    effort = btn("", "", "思考强度", [this] { effortMenu(); }, Button::Link);
    effort->arrow = true;
    submit = btn("send", "", "发送  Enter", [this] { send(); }, Button::Hot);
    submit->setFixedSize(40, 40);
    submit->glyphSize = 21;
    attach = btn("clip", "", "引用项目中的文件，也可以拖入输入框", [this] {
        if (current)
            reference(QFileDialog::getOpenFileNames(this, "引用项目文件", current->folder));
    });
    attach->setFixedSize(32, 32);
    controls->addWidget(attach);
    controls->addWidget(accountBtn);
    controls->addStretch();
    controls->addWidget(model);
    controls->addWidget(effort);
    controls->addSpacing(4);
    controls->addWidget(submit);
    write->addLayout(controls);
    hub->addWidget(compose);
    auto footer = new H;
    footer->setContentsMargins(7, 3, 4, 0);
    status = label("", 12, false, true);
    status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    counter = label("", 12, false, true);
    counter->setFixedHeight(31);
    footer->addWidget(status, 1);
    footer->addWidget(counter);
    hub->addLayout(footer);
    hub->addStretch(6);
    input->fit();
    input->setFocus();
    setNarrow(userNarrow);
}
void Desk::paintTheme() {
    ink.reset();
    setStyleSheet(ink.css());
    brand->setPixmap(ink.icon("brand", {}, 39).pixmap(QSize(37, 37), devicePixelRatioF()));
    setWindowIcon(ink.icon("brand", {}, 64));
    mode->configure("", ink.night ? "sun" : "moon", ink.night ? "切换到浅色" : "切换到深色");
    if (!sample) {
        prefs.setValue("duo", ink.duo);
        prefs.setValue("dark", ink.night);
        prefs.setValue("accent", ink.accent);
    }
    for (auto w : findChildren<QWidget*>()) {
        w->update();
        if (auto body = dynamic_cast<Body*>(w); body && body->mono)
            body->recolor();
    }
    for (auto a : findChildren<QLabel*>("avatar"))
        a->setPixmap(ink.icon(current && current->acp ? "agy" : "codex", {}, 23)
                         .pixmap(QSize(23, 23), devicePixelRatioF()));
    auto palette = input->palette();
    palette.setColor(QPalette::PlaceholderText, ink.hint);
    input->setPalette(palette);
    if (!search->actions().isEmpty())
        search->actions().first()->setIcon(ink.icon("search", ink.hint, 14));
    sync();
    update();
}
void Desk::setNarrow(bool hide) {
    bool hidden = hide || width() < 825;
    rail->setVisible(!hidden);
    railBtn->setVisible(hidden);
    inbox->setVisible(hidden);
    accountBtn->setMaximumWidth(width() < 900 ? 135 : 200);
    model->setMaximumWidth(width() < 900 ? 178 : 256);
    art->setFixedHeight(qBound(76, qMin((width() - (hidden ? 40 : 288)) / 5, (height() - 260) / 2), 168));
}
void Desk::toggle() {
    if (width() < 825) {
        selectionMenu();
        return;
    }
    userNarrow = !userNarrow;
    setNarrow(userNarrow);
    if (!sample)
        prefs.setValue("railHidden", userNarrow);
}
void Desk::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    if (!art)
        return;
    setNarrow(userNarrow);
    maxBtn->configure("", isMaximized() ? "restore" : "max", "最大化或还原");
    updateHead();
    if (current && !cards.isEmpty())
        debounce.start();
}
bool Desk::eventFilter(QObject* o, QEvent* e) {
    if (o == head) {
        if (e->type() == QEvent::MouseButtonDblClick) {
            maxBtn->click();
            return true;
        }
        if (e->type() == QEvent::MouseButtonPress &&
            static_cast<QMouseEvent*>(e)->button() == Qt::LeftButton && windowHandle()) {
            windowHandle()->startSystemMove();
            return true;
        }
    }
    return QWidget::eventFilter(o, e);
}
bool Desk::nativeEvent(const QByteArray& type, void* raw, qintptr* result) {
    auto msg = static_cast<MSG*>(raw);
    if (msg->message == WM_NCHITTEST && !isMaximized()) {
        RECT r;
        GetWindowRect(msg->hwnd, &r);
        int b = int(6 * devicePixelRatioF());
        int x = GET_X_LPARAM(msg->lParam), y = GET_Y_LPARAM(msg->lParam);
        int h = x < r.left + b     ? -1
                : x >= r.right - b ? 1
                                   : 0,
            v = y < r.top + b       ? -1
                : y >= r.bottom - b ? 1
                                    : 0;
        if (h || v) {
            *result = v < 0 ? (h < 0 ? HTTOPLEFT
                               : h   ? HTTOPRIGHT
                                     : HTTOP)
                      : v   ? (h < 0 ? HTBOTTOMLEFT
                               : h   ? HTBOTTOMRIGHT
                                     : HTBOTTOM)
                            : (h < 0 ? HTLEFT : HTRIGHT);
            return true;
        }
    }
    return QWidget::nativeEvent(type, raw, result);
}

void Desk::discover() {
    if (lookup)
        return;
    if (activeAny()) {
        notice("请先等待当前操作完成。");
        return;
    }
    status->setText("正在读取账号…");
    retry->hide();
    auto proc = lookup = new QProcess(this);
    connect(proc, &QProcess::finished, this, [this, proc](int code) {
        auto obj = QJsonDocument::fromJson(proc->readAllStandardOutput()).object()["bozhou"].toObject();
        proc->deleteLater();
        lookup = nullptr;
        if (code || obj["accounts"].toArray().isEmpty()) {
            notice(code ? Chat::error(code) : "没有可用账号，请先在泊舟中登录。");
            status->clear();
            retry->show();
            return;
        }
        apply(obj);
    });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](auto type) {
        if (type != QProcess::FailedToStart)
            return;
        lookup = nullptr;
        proc->deleteLater();
        notice("无法启动泊舟的 WSL 服务。");
        retry->show();
    });
    QTimer::singleShot(24000, proc, [proc] {
        if (proc->state() != QProcess::NotRunning)
            proc->kill();
    });
    Chat::launch(proc, {"--list"});
}
void Desk::apply(Json data) {
    if (activeAny())
        return;
    saveDraft();
    Str choice = current ? current->account.id : prefs.value("last").toString();
    masterPath = data["home"].toString();
    source.clear();
    pool.clear();
    for (auto val : data["accounts"].toArray()) {
        auto obj = val.toObject();
        obj["folder"] = QDir::fromNativeSeparators(obj["folder"].toString());
        auto a = Account::parse(obj);
        if (a.hidden || a.id.isEmpty())
            continue;
        pool << a;
        source[a.id] = obj;
    }
    current = nullptr;
    for (auto c : std::as_const(chats)) {
        c->update = {};
        c->stop();
        c->deleteLater();
    }
    chats.clear();
    if (pool.isEmpty()) {
        notice("请先在泊舟添加账号。");
        return;
    }
    if (!source.contains(choice))
        choice = pool[0].id;
    pick(choice);
}
Str Desk::key() const {
    return current ? current->account.id + '\n' + current->folder + '\n' + current->session : Str();
}
void Desk::saveDraft() {
    if (current)
        drafts[key()] = input->toPlainText();
}
void Desk::pick(Str id) {
    if (!source.contains(id))
        return;
    if (current && current->account.id == id)
        return;
    saveDraft();
    search->clear();
    warning.clear();
    modelRequested = false;
    auto a = Account::parse(source[id]);
    if (!chats.contains(id))
        connectSeat(a, a.folder);
    else
        current = chats[id];
    if (!sample)
        prefs.setValue("last", id);
    syncEditor();
}
void Desk::connectSeat(Account a, Str folder) {
    if (!chats.contains(a.id)) {
        auto c = new Chat(this);
        chats.insert(a.id, c);
        c->update = [this] {
            if (!debounce.isActive())
                debounce.start();
        };
    }
    current = chats[a.id];
    current->open(a, folder);
}
void Desk::syncEditor() {
    input->setPlainText(drafts.value(key()));
    input->moveCursor(QTextCursor::End);
    input->setFocus();
    limit = 65;
    lastListing.clear();
    lastQuestion.clear();
    clearCards();
    sticky = true;
    sync();
}
void Desk::requestNew() {
    if (!current)
        return;
    if (current->waiting()) {
        notice("当前账号正在执行任务，可以切换到其他账号。");
        return;
    }
    if (current->session.isEmpty() && current->lines.isEmpty()) {
        input->setFocus();
        return;
    }
    saveDraft();
    current->fresh();
    search->clear();
    syncEditor();
}
void Desk::openHistory(Str id) {
    if (!current || !current->ready || id == current->session)
        return;
    if (current->waiting()) {
        notice("该账号正在处理任务。");
        return;
    }
    saveDraft();
    current->load(id);
    syncEditor();
}
void Desk::reference(QStringList paths) {
    if (!current)
        return;
    QStringList refs;
    for (auto filename : paths) {
        auto full = QFileInfo(filename).canonicalFilePath();
        auto relative = QDir(current->folder).relativeFilePath(full);
        if (full.isEmpty() || relative == ".." || relative.startsWith("../") ||
            QDir::isAbsolutePath(relative)) {
            notice("只能引用当前项目中的文件。");
            continue;
        }
        refs << ("`" + relative + "`");
    }
    if (refs.isEmpty())
        return;
    input->insertPlainText(refs.join(" ") + " ");
    input->setFocus();
}
void Desk::cite(Button* anchor, int index) {
    if (!current || index >= current->lines.size())
        return;
    auto menu = popup(anchor);
    const auto quoted = current->lines[index].text;
    auto from = current->account.name;
    menu->addAction("引用这条回复到草稿")->setEnabled(false);
    for (const auto& a : pool) {
        auto act = option(
            menu, a.name,
            [this, a, from, quoted] {
                pick(a.id);
                input->moveCursor(QTextCursor::End);
                input->insertPlainText((input->toPlainText().isEmpty() ? Str() : "\n\n") + from +
                                       " 的回复\n> " + Str(quoted).replace("\n", "\n> ") + "\n\n");
                input->setFocus();
                notice("已放到 " + a.name + " 的草稿中，尚未发送。");
            },
            a.google() ? "agy" : "codex");
        if (chats.contains(a.id) && !chats[a.id]->questions.isEmpty())
            act->setEnabled(false);
    }
    pop(menu, anchor, false);
}
void Desk::selectFolder(Str path) {
    if (!current || path.isEmpty() || current->waiting())
        return;
    path = QDir::cleanPath(QDir::fromNativeSeparators(path));
    if (!desk::validFolder(path) || !QFileInfo(path).isDir()) {
        notice("请选择一个可用的本地文件夹。");
        return;
    }
    if (!current->folder.compare(path, Qt::CaseInsensitive))
        return;
    auto obj = source[current->account.id];
    auto base = obj["folder"].toString();
    if (obj["attached"].toBool() && obj["access"].toString() != "all" &&
        path.compare(base, Qt::CaseInsensitive) &&
        !path.startsWith(base + (base.endsWith('/') ? "" : "/"), Qt::CaseInsensitive)) {
        notice("这个窗口当前挂载了 " + desk::winPath(base) + "，请选择其中的文件夹，或切换账号。");
        return;
    }
    saveDraft();
    auto a = current->account;
    connectSeat(a, path);
    syncEditor();
}
void Desk::send() {
    if (!current)
        return;
    if (current->waiting()) {
        if (current->active || current->pendingStart)
            current->cancel();
        return;
    }
    Str text = input->toPlainText().trimmed();
    if (!current->ready || text.isEmpty())
        return;
    sticky = true;
    warning.clear();
    drafts.remove(key());
    current->send(text);
    input->clear();
    sync();
    QTimer::singleShot(
        20, this, [this] { feed->verticalScrollBar()->setValue(feed->verticalScrollBar()->maximum()); });
}
void Desk::latch() {
    bool running = current && (current->active || current->pendingStart);
    submit->configure("", running ? "square" : "send", running ? "停止生成  Esc" : "发送  Enter");
    submit->setEnabled(current && (running ? !current->stopping
                                           : current->ready && !current->restoring &&
                                                 !input->toPlainText().trimmed().isEmpty()));
}
bool Desk::activeAny() const {
    for (auto c : chats)
        if (c->waiting())
            return true;
    return false;
}
void Desk::notice(Str s) {
    warning = s;
    message->setText(s);
    message->setVisible(!s.isEmpty());
    QTimer::singleShot(6000, this, [this, s] {
        if (s == warning) {
            warning.clear();
            sync();
        }
    });
}
void Desk::openBook() {
    if (masterPath.isEmpty() || !QProcess::startDetached(QDir(masterPath).filePath("app/Bozhou.exe"), {}))
        notice("无法打开泊舟管理窗口。");
}
void Desk::selectionMenu() {
    auto m = popup(railBtn);
    option(m, "新对话", [this] { requestNew(); }, "plus");
    if (current)
        for (auto item : current->history.mid(0, 24))
            option(
                m, abbreviated(item.title, 280), [this, item] { openHistory(item.id); }, "bubble",
                item.id == current->session);
    m->addSeparator();
    option(m, "外观", [this] { themeMenu(); }, "palette");
    option(m, "管理泊舟", [this] { openBook(); }, "settings");
    pop(m, railBtn, false);
}
void Desk::themeMenu() {
    auto anchor = rail->isVisible() ? theme : rightInfo;
    auto m = popup(anchor);
    option(
        m, "黑白 · 主题色",
        [this] {
            ink.duo = false;
            paintTheme();
        },
        {}, !ink.duo);
    option(
        m, "纯色 · 粉青",
        [this] {
            ink.duo = true;
            paintTheme();
        },
        {}, ink.duo);
    m->addSeparator();
    for (auto pair : QList<QPair<Str, Str>>{{"湖青", "#20b4bf"},
                                            {"朱橙", "#ff7940"},
                                            {"藤紫", "#ae91f5"},
                                            {"春绿", "#76ce91"},
                                            {"玫红", "#fa6798"}}) {
        auto [name, color] = pair;
        auto a = option(m, name, [this, color] {
            ink.duo = false;
            ink.accent = color;
            paintTheme();
        });
        QPixmap dot(16, 16);
        dot.fill(Qt::transparent);
        QPainter p(&dot);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(Color(color));
        p.drawEllipse(1, 1, 14, 14);
        if (!ink.duo && ink.accent == color) {
            p.setBrush(ink.paper);
            p.drawEllipse(5, 5, 6, 6);
        }
        p.end();
        a->setIcon(QIcon(dot));
    }
    m->addSeparator();
    option(m, ink.night ? "使用浅色" : "使用深色", [this] { mode->click(); }, ink.night ? "sun" : "moon");
    pop(m, anchor, rail->isVisible());
}
void Desk::accountMenu() {
    auto m = popup(accountBtn);
    for (const auto& a : pool) {
        auto c = chats.value(a.id);
        Str label = a.name + "    " + a.vendor();
        if (c && c->waiting())
            label += c->questions.size() ? " · 等待确认" : " · 进行中";
        else if (source[a.id]["busy"].toBool())
            label += " · 已占用";
        auto act =
            option(m, label, [this, a] { pick(a.id); }, a.google() ? "agy" : "codex", c && c == current);
        act->setVisible(!a.hidden);
    }
    m->addSeparator();
    option(m, "刷新账号", [this] { discover(); }, "refresh");
    option(m, "管理泊舟", [this] { openBook(); }, "settings");
    pop(m, accountBtn);
}
void Desk::modelMenu() {
    if (!current || !current->ready || current->waiting())
        return;
    if (current->models.isEmpty() && current->acp && current->session.isEmpty()) {
        modelRequested = true;
        current->prepare();
        return;
    }
    if (current->models.isEmpty()) {
        notice("这个会话只提供默认模型。");
        return;
    }
    auto m = popup(model);
    auto c = current;
    for (auto item : c->models)
        option(
            m, item.label,
            [this, c, item] {
                if (c == current && !c->waiting())
                    c->select(item.id, item.levels.contains(c->level) ? c->level : item.preferred);
            },
            {}, item.id == c->model);
    pop(m, model);
}
void Desk::effortMenu() {
    if (!current || current->waiting())
        return;
    auto m = popup(effort);
    auto c = current;
    for (auto key : c->levels())
        option(
            m, labelLevel(key),
            [this, key, c] {
                if (c == current)
                    c->select(c->model, key);
            },
            {}, key == c->level);
    pop(m, effort);
}
void Desk::folderMenu() {
    if (!current)
        return;
    auto m = popup(location);
    auto label = m->addAction(abbreviated(desk::winPath(current->folder), 355));
    label->setEnabled(false);
    option(
        m, "打开所在文件夹", [this] { QDesktopServices::openUrl(QUrl::fromLocalFile(current->folder)); },
        "folder");
    option(
        m, "复制路径",
        [this] {
            QApplication::clipboard()->setText(desk::winPath(current->folder));
            notice("已复制路径");
        },
        "copy");
    m->addSeparator();
    if (current->folder != current->account.folder)
        option(
            m, "回到 " + abbreviated(desk::winPath(current->account.folder), 268),
            [this] { selectFolder(current->account.folder); }, "home")
            ->setEnabled(!current->waiting());
    option(
        m, "在其他文件夹新建对话",
        [this] {
            Str path = QFileDialog::getExistingDirectory(this, "选择工作目录", current->folder);
            selectFolder(path);
        },
        "plus")
        ->setEnabled(!current->waiting());
    pop(m, location, false);
}
void Desk::actionsMenu() {
    auto m = popup(rightInfo);
    if (current) {
        if (!current->account.quotas.isEmpty()) {
            m->addAction(current->account.name + "  ·  上次同步 " +
                         desk::clockTime(current->account.updated))
                ->setEnabled(false);
            for (auto& q : current->account.quotas.mid(0, 6))
                if (q.left >= 0)
                    m->addAction(q.group + "   " + q.period + "   " + Str::number(q.left, 'f', 0) + "%   " +
                                 desk::whenReset(q.reset))
                        ->setEnabled(false);
            m->addSeparator();
        }
        option(
            m, "复制这段对话",
            [this] {
                QStringList list;
                for (auto& e : current->lines)
                    if (e.kind == Entry::User || e.kind == Entry::Reply)
                        list << (e.kind == Entry::User ? Str("我") : current->account.name) + "\n" + e.text;
                QApplication::clipboard()->setText(list.join("\n\n"));
                notice("已复制对话");
            },
            "copy")
            ->setEnabled(!current->lines.isEmpty());
        option(m, "刷新账号与连接", [this] { discover(); }, "refresh")->setEnabled(!activeAny());
        m->addSeparator();
    }
    option(m, "切换主题", [this] { themeMenu(); }, "palette");
    option(m, ink.night ? "浅色外观" : "深色外观", [this] { mode->click(); }, ink.night ? "sun" : "moon");
    option(m, "管理泊舟", [this] { openBook(); }, "settings");
    pop(m, rightInfo, false);
}
void Desk::threadList() {
    if (!current)
        return;
    Str sig =
        current->account.id + ":" + current->session + ":" + search->text() + Str::number(current->ready);
    for (auto& it : current->history)
        sig += it.id + it.title;
    if (lastListing == sig)
        return;
    lastListing = sig;
    clearLayout(historyList);
    historyCaption->setText(abbreviated(current->account.name, 117) + "  ·  会话");
    int n = 0;
    for (auto& v : current->history) {
        if (!v.title.contains(search->text().trimmed(), Qt::CaseInsensitive))
            continue;
        auto row = btn(
            "", v.title, prettyTime(v.time) + "   " + v.title, [this, id = v.id] { openHistory(id); },
            Button::Row);
        row->setCheckable(v.id == current->session);
        row->setChecked(v.id == current->session);
        row->setAutoExclusive(true);
        row->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        row->setFixedHeight(36);
        historyList->addWidget(row);
        ++n;
    }
    if (!n) {
        auto text = label(!current->ready            ? ""
                          : search->text().isEmpty() ? "还没有对话"
                                                     : "没有匹配的会话",
                          13, false, true);
        text->setMargin(8);
        historyList->addWidget(text);
    }
}

void Desk::clearCards() {
    clearLayout(stack);
    cards.clear();
    texts.clear();
    actions.clear();
    showing.clear();
}
void Desk::refreshMessages() {
    auto& list = current->lines;
    int start = qMax(0, int(list.size()) - limit);
    if (showing != key() || cards.size() > list.size())
        clearCards();
    if (showing.isEmpty()) {
        showing = key();
        if (start > 0) {
            auto more = btn(
                "up", "显示之前的消息", "",
                [this] {
                    limit += 70;
                    clearCards();
                    sticky = false;
                    sync();
                    feed->verticalScrollBar()->setValue(0);
                },
                Button::Link);
            stack->addWidget(more, 0, Qt::AlignHCenter);
        }
        cards.resize(start);
        texts.resize(start);
        actions.resize(start);
    }
    for (int i = 0; i < list.size(); ++i) {
        auto& entry = list[i];
        bool user = entry.kind == Entry::User, reply = entry.kind == Entry::Reply,
             tool = entry.kind == Entry::Action;
        if (i >= cards.size()) {
            auto card = new QWidget;
            auto column = rowLayout<V>(card, 0, 0, 5);
            auto wrap = new QFrame;
            auto inner = rowLayout<V>(wrap, user ? 16 : tool ? 11 : 0, user ? 8 : tool ? 9 : 0, 3);
            auto body = new Body(tool);
            auto copy = [this, i] {
                if (!current || i >= current->lines.size())
                    return;
                auto& e = current->lines[i];
                QApplication::clipboard()->setText(e.kind == Entry::Action ? e.detail : e.text);
                notice("已复制");
            };
            Button* fold = nullptr;
            if (reply) {
                auto bar = new H;
                bar->setSpacing(8);
                auto avatar = new QLabel;
                avatar->setObjectName("avatar");
                avatar->setPixmap(ink.icon(current->acp ? "agy" : "codex", {}, 23)
                                      .pixmap(QSize(23, 23), devicePixelRatioF()));
                bar->addWidget(avatar);
                bar->addWidget(label(current->account.name, 14, true));
                bar->addStretch();
                auto quote = new Button("arrow", "", "引用到其他账号的草稿", Button::Link);
                connect(quote, &Button::clicked, quote, [this, quote, i] { cite(quote, i); });
                quote->setFixedSize(29, 26);
                quote->glyphSize = 16;
                bar->addWidget(quote);
                auto duplicate = btn("copy", "", "复制回复", copy, Button::Link);
                duplicate->setFixedSize(29, 26);
                duplicate->glyphSize = 15;
                bar->addWidget(duplicate);
                column->addLayout(bar);
            } else if (user) {
                wrap->setObjectName("user");
                auto row = new H;
                row->addStretch(1);
                row->addWidget(wrap, 0);
                column->addLayout(row);
            } else if (tool) {
                auto bar = new H;
                bar->setSpacing(0);
                fold = btn(
                    "right", entry.text, "展开操作细节",
                    [this, i] {
                        if (!current || i >= current->lines.size())
                            return;
                        auto& e = current->lines[i];
                        e.expanded = !e.expanded;
                        sync();
                    },
                    Button::Link);
                fold->pad = 4;
                fold->fontSize = 13;
                fold->glyphSize = 14;
                fold->setFixedHeight(28);
                fold->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
                bar->addWidget(fold, 1);
                auto duplicate = btn("copy", "", "复制操作内容", copy, Button::Link);
                duplicate->setFixedSize(28, 25);
                duplicate->glyphSize = 14;
                bar->addWidget(duplicate);
                column->addLayout(bar);
                wrap->setObjectName("code");
            }
            if (entry.kind == Entry::Problem)
                body->setStyleSheet("color:" + ink.alert.name());
            inner->addWidget(body);
            if (!user)
                column->addWidget(wrap);
            stack->addWidget(card);
            cards << card;
            texts << body;
            actions << fold;
        }
        if (!cards[i])
            continue;
        if (user) {
            int available = qMax(230, int(center->width() * .81));
            int desired = QFontMetrics(face(15)).horizontalAdvance(entry.text.left(140)) + 41;
            texts[i]->parentWidget()->setFixedWidth(qBound(86, desired, available));
        }
        if (tool) {
            actions[i]->configure(entry.text, entry.expanded ? "down" : "right", entry.text);
            actions[i]->setEnabled(!entry.detail.isEmpty());
            texts[i]->parentWidget()->setVisible(entry.expanded);
            if (entry.expanded)
                texts[i]->content(entry.detail, false);
        } else
            texts[i]->content(entry.text, reply);
    }
}
void Desk::refreshQuestion() {
    if (current->questions.isEmpty()) {
        ask->hide();
        lastQuestion.clear();
        return;
    }
    auto q = current->questions.first();
    auto token = key() + q.id.toVariant().toString();
    if (token == lastQuestion)
        return;
    lastQuestion = token;
    clearLayout(promptBox);
    promptBox->addWidget(label(q.title, 15, true));
    auto details = new QPlainTextEdit;
    details->setReadOnly(true);
    details->setPlainText(q.body);
    details->setFont(face(13, false, true));
    details->setFixedHeight(67);
    promptBox->addWidget(details);
    auto row = new H;
    row->addStretch();
    auto reject = btn("close", "拒绝", "拒绝本次操作", [this] { current->choose(-1); }, Button::Stroke);
    row->addWidget(reject);
    int allow = current->acp ? -1 : 0;
    for (int n = 0; n < q.options.size(); ++n)
        if (q.options[n].toObject()["kind"] == "allow_once")
            allow = n;
    if (allow >= 0 && !q.body.trimmed().isEmpty())
        row->addWidget(
            btn("check", "允许一次", "", [this, allow] { current->choose(allow); }, Button::Primary));
    promptBox->addLayout(row);
    ask->show();
}
void Desk::updateHead() {
    if (!current)
        return;
    Str path = desk::winPath(current->folder);
    auto shortPath = QFileInfo(current->folder).fileName();
    location->configure(shortPath.isEmpty() ? path : shortPath, "folder", path);
    Str cap;
    for (auto& h : current->history)
        if (h.id == current->session)
            cap = h.title;
    title->setToolTip(cap);
    title->setText(title->fontMetrics().elidedText(cap, Qt::ElideRight, qMax(20, title->width() - 10)));
}
void Desk::sync() {
    latch();
    if (!current)
        return;
    updateHead();
    threadList();
    auto& c = *current;
    if (!c.draft.isEmpty() && input->toPlainText().isEmpty()) {
        input->setPlainText(c.draft);
        c.draft.clear();
    }
    bool empty = c.lines.isEmpty() && !c.waiting();
    if (empty != art->isVisibleTo(center)) {
        art->setVisible(empty);
        promptTitle->setVisible(empty);
        feed->setVisible(!empty);
    }
    hub->setStretch(0, empty ? 4 : 0);
    hub->setStretch(hub->count() - 1, empty ? 6 : 0);
    promptTitle->setText("开始新对话");
    input->setPlaceholderText(empty ? "描述任务，或粘贴一段代码…" : "继续对话…");
    if (!empty)
        refreshMessages();
    else if (!cards.isEmpty())
        clearCards();
    refreshQuestion();
    compose->setVisible(c.questions.isEmpty());
    accountBtn->configure(c.account.name, c.acp ? "agy" : "codex", "切换账号与会话");
    model->configure(c.currentModel(), "", "选择模型");
    model->setEnabled(c.ready && !c.waiting());
    effort->configure(labelLevel(c.level), "", "思考强度");
    effort->setVisible(!c.levels().isEmpty() && !c.level.isEmpty());
    effort->setEnabled(!c.waiting());
    if (!warning.isEmpty())
        message->setText(warning);
    else
        message->setText(!c.ready ? c.failure : Str());
    message->setVisible(!message->text().isEmpty());
    retry->setVisible(!c.ready && !c.failure.isEmpty());
    auto scope = c.scope["scope"].toString(c.account.access);
    Str shell =
        c.scope["host"].toBool(c.account.hostCommands)
            ? "Windows  ·  " +
                  Str(c.scope["shell"].toString(c.account.hostShell) == "bash" ? "Git Bash" : "PowerShell")
            : "容器内执行";
    Str perm = scope == "all" ? "全部目录" : scope == "read" ? "只读" : "项目文件读写";
    status->setToolTip("文件工具范围 · " + perm + "\n" + shell +
                       (c.scope["host"].toBool(c.account.hostCommands)
                            ? "\n命令沿用泊舟的宿主机设置，可能访问项目外的文件。"
                            : ""));
    status->setText(c.loading.isEmpty() ? shell + "   ·   " + perm : c.loading + "…");
    Str others;
    for (auto x : chats)
        if (x != current && x->waiting()) {
            others = x->account.name + (x->questions.isEmpty() ? " 正在处理" : " 等待确认");
            break;
        }
    counter->setText(!others.isEmpty() ? others
                     : c.active        ? "Esc  停止"
                     : empty           ? "Shift + Enter  换行"
                                       : Str());
    newChat->setEnabled(!c.waiting());
    inbox->setEnabled(!c.waiting());
    if (modelRequested && !c.waiting()) {
        modelRequested = false;
        if (!c.models.isEmpty())
            QTimer::singleShot(0, this, [this] { modelMenu(); });
    }
}
void Desk::closeEvent(QCloseEvent* e) {
    if (activeAny()) {
        e->ignore();
        auto m = popup(rightInfo);
        m->addAction("还有对话正在处理")->setEnabled(false);
        option(m, "继续等待", [] {});
        option(
            m, "停止处理并关闭",
            [this] {
                for (auto c : chats) {
                    if (c->waiting())
                        c->cancel();
                }
                QTimer::singleShot(1200, this, [this] {
                    for (auto c : chats)
                        c->stop();
                    qApp->quit();
                });
            },
            "stop");
        pop(m, rightInfo, false);
        return;
    }
    e->accept();
}
} // namespace bz
