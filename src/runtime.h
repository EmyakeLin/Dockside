#pragma once
#include "domain.h"
namespace desk {
struct Native {
    static quintptr handle(const Session&);
    static bool alive(const Session&);
    static bool focus(quintptr, bool minimize = false);
    static bool close(const Session&);
    static void tile(QList<quintptr>);
    static qint64 terminal(const QStringList&, const Account&, const Str&);
    static Str binary(bool google);
    static QProcessEnvironment environment(const Account&);
    static QStringList base();
};
struct Reply {
    int code;
    QByteArray data;
};
struct Transport : QObject {
    void request(QStringList args, std::function<void(Reply)> then, bool limits = false,
                 const Account* local = nullptr);
};
struct Backend : QObject {
    State state;
    AccountBook book;
    Transport bus;
    QTimer polling, autofetch, monitor;
    std::function<void()> changed = [] {};
    std::function<void(Str)> notify = [](Str) {};
    bool init();
    void timers();
    void switchTo(bool local);
    void scan();
    void tick();
    void sync(Str id = {});
    void check();
    void cleanup();
    void focusSession(Str token, bool minimize);
    void open(const Account&, Str mode, Str hold = {});
    void closeSession(const Str&);
    void tiles();
    bool accountSave(Account a, bool login = false);
    void refreshAfter();
    void stop(const Str&);
    void logout(const Str&);
    bool save(std::function<void(State&)>);

  private:
    void command(QStringList, Str done, Str busy = {});
    static QStringList args(const Account&, Str mode, Str token);
    static QString error(int);
};
} // namespace desk
