#pragma once
#include "check.h"
namespace bz {
// Render the actual Qt widgets, with an isolated deterministic conversation fixture.
// No network. Mouse positions come from the live widget layout, not a second UI.
int Desk::film(Str directory) {
    setAttribute(Qt::WA_DontShowOnScreen);
    userTest();
    show();
    resize(1280, 800);
    settle();
    for (bool duo : {false, true}) {
        auto c = current;
        QString name = duo ? "duo" : "mono";
        Str out = directory + "/" + name;
        QDir().mkpath(out);
        c->session.clear();
        c->lines.clear();
        c->history.clear();
        c->account.name = duo ? "Antigravity" : "Codex A";
        c->acp = duo;
        c->account.provider = duo ? "agy" : "codex";
        c->account.hostCommands = true;
        c->models = {{"active", duo ? "Gemini Neon" : "GPT-6.3 Astra", {"high"}, "high"}};
        c->model = "active";
        c->level = "high";
        c->history = {{"1", "整理工作台导航"}, {"2", "修复窄窗口的输入框"}, {"3", "改进文件预览"}};
        ink.night = duo;
        ink.duo = duo;
        ink.accent = "#20b4bf";
        input->clear();
        clearCards();
        paintTheme();
        qApp->setCursorFlashTime(0);
        input->setFocus();
        settle();
        Arr frames;
        Json points;
        auto pos = [&](Str id, QWidget* w, int dx = 0, int dy = 0) {
            auto p = w->mapTo(this, w->rect().center()) + QPoint(dx, dy);
            points[id] = Arr{p.x(), p.y()};
        };
        auto shot = [&](int t) {
            sync();
            settle(15);
            QImage frame(1920, 1200, QImage::Format_RGB32);
            frame.setDevicePixelRatio(1.5);
            frame.fill(ink.paper);
            render(&frame);
            auto file = Str::number(t) + ".png";
            if (!frame.save(out + "/" + file, "PNG", 14))
                throw std::runtime_error("cannot save scene");
            frames.append(Arr{t, name + "/" + file});
        };
        shot(0);
        pos("send", submit);
        pos("input", input, -200, -9);
        pos("mode", mode);
        pos("new", newChat);
        Str task =
            duo ? "让回车发送消息，按住 Shift 再回车就换行。" : "打开新对话时，让光标直接落在输入框。";
        for (int i = 1; i <= task.size(); ++i) {
            input->setPlainText(task.left(i));
            input->moveCursor(QTextCursor::End);
            shot(68 + 2 * i);
        }
        submit->setDown(true);
        shot(144);
        submit->setDown(false);
        submit->click();
        if (!c->pendingStart)
            return 13;
        c->pendingStart = false;
        c->pending.clear();
        c->session = "new";
        c->active = true;
        c->loading = "正在处理";
        c->history.prepend({"new", duo ? "输入与换行" : "新对话自动聚焦"});
        c->lines = {{Entry::User, task}};
        shot(149);
        c->lines.push_back({Entry::Action, duo ? "已读取   ui/paint.cpp" : "已读取   ui/desk.cpp",
                            duo ? "Composer::keyPressEvent" : "Desk::syncEditor", "read"});
        shot(174);
        Str first = duo ? "保留中文输入法的选词行为，只有完成选词后，回车才发送。"
                        : "在切换会话后恢复输入焦点。这样可以直接打字，之前的草稿也会保留。";
        c->lines.push_back({Entry::Reply, ""});
        for (int i = 1; i <= 16; ++i) {
            c->lines.last().text = first.left(first.size() * i / 16);
            shot(192 + i * 3);
        }
        c->lines.push_back(
            {Entry::Action, duo ? "查看本轮改动   ui/paint.cpp" : "查看本轮改动   ui/desk.cpp",
             duo ? "- if (enter) submit();\n+ if (enter && !preedit && !shift)\n+     submit();"
                 : "  input->setPlainText(drafts.value(key()));\n+ input->moveCursor(QTextCursor::End);\n+ "
                   "input->setFocus();",
             "patch"});
        c->lines.push_back({Entry::Reply, duo ? "已更新，**Shift + Enter** 可以换行。"
                                              : "已更新。现在点击 **新对话** 就能直接输入。"});
        c->active = false;
        c->loading.clear();
        shot(249);
        pos("fold", actions[3], -actions[3]->width() / 2 + 52);
        actions[3]->click();
        shot(304);
        if (!c->lines[3].expanded)
            return 14;
        mode->click();
        shot(398);
        newChat->click();
        shot(482);
        if (!c->lines.isEmpty())
            return 15;
        for (int i = 1; i <= 8; ++i) {
            input->insertPlainText(Str("接下来，试试这个").mid(i - 1, 1));
            shot(498 + i * 3);
        }
        QFile file(out + "/track.json");
        if (!file.open(QIODevice::WriteOnly))
            return 16;
        file.write(
            QJsonDocument(Json{{"frames", frames}, {"points", points}}).toJson(QJsonDocument::Compact));
    }
    return 0;
}
} // namespace bz
