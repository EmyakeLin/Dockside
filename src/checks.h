#pragma once
#include "desk.h"
namespace desk {
// Opt-in integration checks. This harness only ever closes its own fresh sessions.
inline int checkTerminals(QApplication& app, Backend& b, bool docker) {
    auto root = QCoreApplication::applicationDirPath() + "/../build/";
    QFile f(root + (docker ? "check-docker.log" : "check-terminal.log"));
    f.open(QIODevice::WriteOnly);
    auto log = [&](Str str) {
        f.write(str.toUtf8() + "\n");
        f.flush();
    };
    b.notify = log;
    Desk w(b);
    w.show();
    w.activateWindow();
    b.state.sessions.clear();
    b.state.local = !docker;
    b.book.file = root + "test-state.json";
    Str testID = nonce();
    Str expected;
    if (docker) {
        auto test = *b.state.by("review");
        test.access = "read";
        test.memory = 512;
        expected = "agent-" + test.lane + "-bz-" + test.id + "-" + testID;
        b.bus.request(
            {"hold", test.id, test.provider, test.lane, "512", "read", toLinux(test.folder), testID},
            [&](Reply reply) {
                if (reply.code)
                    app.exit(9);
                else
                    b.scan();
            });
    } else {
        for (auto id : {"pc-codex", "pc-agy"}) {
            auto test = *b.state.by(id);
            b.open(test, "window");
        }
    }
    QString held;
    int tick = 0;
    bool done = false;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, &app, [&] {
        ++tick;
        b.tick();
        if (docker) {
            if (tick % 2 == 0)
                b.scan();
            if (held.isEmpty() && b.state.machine(expected) && b.state.launching.isEmpty()) {
                held = expected;
                log("hold " + held);
                b.open(*b.state.by("review"), "attach", held);
                tick = 0;
            }
        }
        if (tick % 2 == 0)
            log("time " + Str::number(tick) + " sessions " + Str::number(b.state.sessions.size()) +
                " containers " + Str::number(b.state.tasks().size()));
        for (auto win : b.state.sessions)
            if (tick == 1 || tick == 4 || tick == 9)
                log(win.account + " pid=" + Str::number(win.pid) + " hwnd=" + Str::number(win.handle));
        if (tick == 7 && (!docker || !held.isEmpty()))
            for (auto w : b.state.sessions)
                log("minimize=" + Str::number(Native::focus(w.handle, true)));
        if (tick == 8) {
            w.raise();
            w.activateWindow();
        }
        if (tick == 9 && (!docker || !held.isEmpty()))
            for (auto w : b.state.sessions)
                log("focus=" + Str::number(Native::focus(w.handle)));
        if (tick >= 14 && (!docker || !held.isEmpty()) && !done) {
            done = true;
            auto group = b.state.sessions;
            for (auto w : group)
                b.closeSession(w.token);
            if (docker)
                b.stop(held);
        }
        if (tick > 55 || (done && b.state.sessions.isEmpty() &&
                          (!docker || (b.state.launching.isEmpty() && !b.state.machine(expected))))) {
            log("done " + Str::number(b.state.sessions.size()));
            app.quit();
        }
    });
    timer.start(1000);
    return app.exec();
}
} // namespace desk
