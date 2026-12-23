#pragma once
#include "domain.h"
namespace bz {
using desk::Account;
using Arr = QJsonArray;
struct Entry {
    enum Kind { User, Reply, Action, Problem, Info } kind;
    Str text, detail, id;
    bool expanded = false;
};
struct Archive {
    Str id, title;
    qint64 time = 0;
};
struct Model {
    Str id, label;
    QStringList levels;
    Str preferred;
};
struct Question {
    QJsonValue id;
    Str method, title, body;
    Arr options;
};
struct Chat : QObject {
    Account account;
    Str folder, cwd, model, level, session, turn, pending, draft, loading, failure;
    QList<Entry> lines;
    QList<Archive> history;
    QList<Model> models;
    QList<Question> questions;
    Json scope;
    bool ready = false, active = false, restoring = false, stopping = false, acp = false,
         pendingStart = false;
    std::function<void()> update;
    explicit Chat(QObject* owner) : QObject(owner) {}
    void open(Account a, Str path);
    void send(Str);
    void cancel();
    void choose(int);
    void refresh();
    void load(Str id);
    void prepare();
    void fresh();
    void stop();
    void select(Str id, Str effort);
    Str currentModel() const;
    QStringList levels() const;
    bool waiting() const { return active || restoring || pendingStart; }
    void changed() {
        if (update)
            update();
    }
    static void launch(QProcess*, QStringList arguments);
    static Str error(int);
    ~Chat() { stop(); }

  private:
    QProcess* worker = nullptr;
    QHash<int, Str> requests;
    int serial = 0;
    QByteArray stream;

    bool announced = false;
    void issue(Str, Json = {}, bool signalOnly = false);
    void post(Json);
    void parse(Json);
    void notice(Str, Json);
    void respond(Str, Json);
    void run();
    void thread();
    void fail(Str);
    void finish();
    void patch(Str, Str, Str);
    void append(Str id, Str text, bool complete = false);
    void codexItem(Json, bool completed);
    void acpOptions(Json);
    void trackTitle(Str);
    void nextAcp();
    QList<QPair<Str, Str>> config;
};
Str labelLevel(Str);
Str asText(QJsonValue);
} // namespace bz
