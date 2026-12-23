#pragma once
#include "ui/desk.h"
namespace bz {
inline void settle(int ms = 70) {
    QElapsedTimer time;
    time.start();
    do {
        qApp->processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(4);
    } while (time.elapsed() < ms);
}
inline int checkpoints(Desk& w, Str here) {
    QDir().mkpath(here);
    w.setAttribute(Qt::WA_DontShowOnScreen);
    w.userTest();
    w.show();
    w.resize(1280, 800);
    w.paintTheme();
    settle();
    auto dump = [&](Str name) {
        settle();
        return w.grab().save(here + "/" + name + ".png");
    };
    dump("empty");
    w.input->setPlainText("对比上一次更新，定位搜索没有记住上次输入的原因，先给我看最小改动。");
    if (!w.submit->isEnabled())
        return 2;
    w.input->clear();
    auto c = w.current;
    c->session = "sample";
    c->lines = {{Entry::User, "搜索框在切换会话后就清空了。帮我找找原因，先别改文件。"},
                {Entry::Action, "已读取   desk.cpp、session.cpp",
                 "void Panel::open() {\n    query.clear();\n    restoreSession();\n}", "e1"},
                {Entry::Reply, "找到原因了。每次恢复会话时，都会先清空搜索框。可以把 **搜索词和滚动位置** "
                               "一起保存在各自的会话里，切换回来时再恢复。"},
                {Entry::User, "只保留搜索词。新对话仍然从空白开始。"},
                {Entry::Action, "查看本轮改动   session.cpp",
                 "+ state.query = field->text();\n+ field->setText(next.query);", "e2", true},
                {Entry::Reply, "已更新。切换会话时恢复原来的搜索词，**新对话** 仍然使用空白搜索框。"}};
    w.sync();
    dump("mono");
    ink.duo = true;
    ink.night = true;
    w.paintTheme();
    dump("duo");
    w.resize(635, 560);
    settle();
    dump("narrow");
    c->active = true;
    w.input->setPlainText("保留这条草稿");
    QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    QApplication::sendEvent(w.input, &enter);
    if (c->stopping || w.input->toPlainText() != "保留这条草稿")
        return 8;
    c->questions << Question{
        42, "item/commandExecution/requestApproval", "允许这次操作吗？", "git diff --check", {}};
    w.sync();
    if (w.compose->isVisible())
        return 10;
    w.submit->click();
    if (!c->stopping || !c->questions.isEmpty())
        return 11;
    c->active = c->stopping = false;
    w.sync();
    w.requestNew();
    w.input->setPlainText("测试\n第二行");
    w.input->setFocus();
    settle();
    QKeyEvent k(QEvent::KeyPress, Qt::Key_Return, Qt::ShiftModifier);
    QApplication::sendEvent(w.input, &k);
    bool newline = w.input->toPlainText().count('\n') == 2;
    w.mode->click();
    settle();
    dump("narrow-empty");
    if (!newline)
        return 4;
    w.input->clear();
    w.input->preedit = true;
    QApplication::sendEvent(w.input, &enter);
    return c->waiting() ? 12 : 0;
}
inline int live(Desk& w, Str which, Str path, bool real) {
    w.setAttribute(Qt::WA_DontShowOnScreen);
    w.show();
    QFile log(path);
    if (!log.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return 9;
    auto note = [&](Str t) {
        log.write(t.toUtf8() + '\n');
        log.flush();
    };
    auto until = [](auto condition, int waitMs = 45000) {
        QElapsedTimer timer;
        timer.start();
        while (!condition() && timer.elapsed() < waitMs)
            settle(35);
        return condition();
    };
    w.discover();
    if (!until([&] { return w.current != nullptr; }, 24000)) {
        note("Unable to enumerate");
        return 1;
    }
    if (!until([&] { return w.current->ready || !w.current->failure.isEmpty(); }))
        return 2;
    note("seats " + Str::number(w.pool.size()));
    if (!which.isEmpty())
        w.pick(which);
    auto c = w.current;
    if (!until([&] { return c->ready || !c->failure.isEmpty(); }) || !c->ready) {
        note(c->failure);
        return 3;
    }
    note(c->account.id + " connected " + c->currentModel() + " scope=" + c->scope["scope"].toString());
    if (!real)
        return 0;
    w.input->setPlainText("请只回复 BZ_READY 。不要调用工具、读取文件或改变任何内容。");
    settle();
    w.submit->click();
    settle();
    if (!until([&] { return !c->waiting(); }, 120000)) {
        note("timeout");
        c->cancel();
        settle(1000);
        return 4;
    }
    auto hasAnswer = [c] {
        for (auto& v : c->lines)
            if (v.kind == Entry::Reply && v.text.contains("BZ_READY"))
                return true;
        return false;
    };
    if (!hasAnswer()) {
        note("no expected reply " + c->failure.left(190));
        return 5;
    }
    note("received. model " + c->currentModel());
    auto id = c->session;
    settle(350);
    w.requestNew();
    w.current->load(id);
    if (!until([&] { return !c->waiting(); }) || !hasAnswer()) {
        note("restore failed " + c->failure.left(150));
        return 6;
    }
    note("replayed");
    return 0;
}
} // namespace bz
