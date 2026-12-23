#include "chat.h"
namespace bz {
Str asText(QJsonValue v) {
    if (v.isString())
        return v.toString();
    if (v.isArray()) {
        QStringList bits;
        for (auto j : v.toArray()) {
            Str s = asText(j);
            if (!s.isEmpty())
                bits << s;
        }
        return bits.join("\n");
    }
    auto o = v.toObject();
    for (auto key : {"text", "diff", "content", "command", "newText", "message", "path", "name"}) {
        Str s = asText(o.value(key));
        if (!s.isEmpty())
            return s;
    }
    return {};
}
Str labelLevel(Str l) {
    static const QHash<Str, Str> names = {{"low", "低"},    {"minimal", "最少"}, {"medium", "中"},
                                          {"high", "高"},   {"xhigh", "超高"},   {"max", "最高"},
                                          {"none", "关闭"}, {"auto", "自动"}};
    return names.value(l, l);
}
Str Chat::error(int n) {
    static const QHash<int, Str> msg = {
        {30, "无法连接泊舟服务，请检查 Docker 和代理。"},
        {33, "当前工作目录不可用，请重新选择。"},
        {35, "请先在泊舟检查代理。"},
        {36, "账号配置已变化，请刷新。"},
        {39, "请先在泊舟登录这个账号。"},
        {44, "请先在泊舟检查 Windows 命令组件。"},
        {45, "这个账号正在执行其他任务，稍后再试。"},
        {46, "当前配置与容器不兼容。"},
        {47, "容器版本过旧，请在泊舟更新。"},
        {51, "该账号已有图形会话，请切换到原窗口。"},
        {52, "当前容器没有挂载这个文件夹。请使用已挂载的目录，或在泊舟释放对应窗口后重试。"},
        {53, "该账号尚未支持对话。"}};
    return msg.value(n, "连接已断开，请检查泊舟与对应账号后重试。");
}
void Chat::launch(QProcess* p, QStringList arguments) {
    p->setProgram(qEnvironmentVariable("SystemRoot") + "/System32/wsl.exe");
    p->setCreateProcessArgumentsModifier(
        [](QProcess::CreateProcessArguments* a) { a->flags |= CREATE_NO_WINDOW; });
    auto adapter = QCoreApplication::applicationDirPath() + "/bozhou-chat.py";
    p->setArguments(QStringList{"-d", "Ubuntu-24.04", "--cd", "/opt/worktree-lab", "--exec", "python3",
                                "-IuB", desk::toLinux(adapter)} +
                    arguments);
    p->start();
}
Str Chat::currentModel() const {
    for (auto& m : models)
        if (m.id == model)
            return m.label;
    return model.isEmpty() ? "默认模型" : model;
}
QStringList Chat::levels() const {
    for (auto& m : models)
        if (m.id == model)
            return m.levels;
    return {};
}
void Chat::select(Str id, Str effort) {
    model = id;
    level = effort;
    changed();
}
void Chat::stop() {
    auto p = std::exchange(worker, nullptr);
    if (!p)
        return;
    p->disconnect(this);
    p->closeWriteChannel();
    if (p->state() != QProcess::NotRunning && !p->waitForFinished(1600)) {
        p->terminate();
        if (!p->waitForFinished(400))
            p->kill();
    }
    p->deleteLater();
}
void Chat::open(Account a, Str path) {
    stop();
    account = a;
    folder = QDir::fromNativeSeparators(path);
    acp = a.google();
    ready = false;
    announced = false;
    failure.clear();
    requests.clear();
    history.clear();
    models.clear();
    model.clear();
    level.clear();
    stream.clear();
    scope = {};
    session.clear();
    pending.clear();
    turn.clear();
    lines.clear();
    questions.clear();
    config.clear();
    loading = "正在连接 " + account.name;
    active = restoring = stopping = pendingStart = false;
    auto p = worker = new QProcess(this);
    connect(p, &QProcess::readyReadStandardError, this, [p] { p->readAllStandardError(); });
    connect(p, &QProcess::readyReadStandardOutput, this, [this, p] {
        stream += p->readAllStandardOutput();
        if (stream.size() > 64 * 1024 * 1024) {
            fail("返回的内容太大，请新建对话。");
            stop();
            return;
        }
        int from = 0;
        for (;;) {
            auto e = stream.indexOf('\n', from);
            if (e < 0)
                break;
            auto obj = QJsonDocument::fromJson(stream.mid(from, e - from)).object();
            if (!obj.isEmpty())
                parse(obj);
            from = int(e) + 1;
        }
        stream.remove(0, from);
        changed();
    });
    connect(p, &QProcess::finished, this, [this](int code) {
        ready = false;
        fail(error(code));
        changed();
    });
    connect(p, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            fail("无法启动 WSL。");
            changed();
        }
    });
    QTimer::singleShot(45000, p, [this, p] {
        if (worker == p && !ready && failure.isEmpty()) {
            stop();
            fail("连接超时，请重试。");
            changed();
        }
    });
    launch(p, {a.id, desk::toLinux(folder)});
    changed();
}
void Chat::post(Json obj) {
    if (acp)
        obj["jsonrpc"] = "2.0";
    if (worker && worker->state() == QProcess::Running)
        worker->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n');
}
void Chat::issue(Str method, Json params, bool signalOnly) {
    Json msg{{"method", method}, {"params", params}};
    if (!signalOnly) {
        msg["id"] = ++serial;
        requests[serial] = method;
    }
    post(msg);
}
void Chat::parse(Json obj) {
    if (obj.contains("bozhou") && !announced) {
        announced = true;
        scope = obj["bozhou"].toObject();
        cwd = scope["cwd"].toString();
        if (scope["provider"].toString() != account.provider) {
            fail("账号已更换，请重新连接。");
            return;
        }
        Json params{{"clientInfo", Json{{"name", "bozhou_desk"}, {"version", "1.0.0"}}}};
        if (acp) {
            params["protocolVersion"] = 1;
            params["clientCapabilities"] = Json{};
        } else
            params["capabilities"] = Json{{"experimentalApi", false}};
        issue("initialize", params);
        return;
    }
    if (obj.contains("method")) {
        auto method = obj["method"].toString();
        auto params = obj["params"].toObject();
        if (!obj.contains("id")) {
            notice(method, params);
            return;
        }
        if (method == "session/request_permission" || method == "item/commandExecution/requestApproval" ||
            method == "item/fileChange/requestApproval") {
            Str body = asText(params["command"]);
            if (body.isEmpty())
                body = asText(params["toolCall"].toObject()["title"]);
            Str why = params["reason"].toString();
            if (!why.isEmpty())
                body += "\n" + why;
            if (body.trimmed().isEmpty())
                body = asText(params["grantRoot"]);
            if (body.trimmed().isEmpty())
                for (auto& line : lines)
                    if (line.id == params["itemId"].toString())
                        body = line.detail;
            questions.push_back({obj["id"], method,
                                 method.contains("fileChange") ? "是否允许修改文件？" : "允许这次操作吗？",
                                 body.trimmed(), params["options"].toArray()});
            return;
        }
        post({{"id", obj["id"]},
              {"error", Json{{"code", -32601}, {"message", "Unavailable in this client"}}}});
        lines.push_back({Entry::Info, "这项交互暂未支持，请在原终端操作。"});
        return;
    }
    auto method = requests.take(obj["id"].toInt(-1));
    if (method.isEmpty())
        return;
    if (obj.contains("error")) {
        if (method.endsWith("/list") && method != "model/list") {
            lines.push_back({Entry::Info, "暂时无法读取历史会话。"});
            return;
        }
        Str msg = obj["error"].toObject()["message"].toString("操作失败。").left(420);
        if (method == "turn/interrupt") {
            stopping = false;
            loading = "正在处理";
            lines.push_back({Entry::Problem, msg});
            return;
        }
        if (method == "session/load" || method == "thread/resume") {
            session.clear();
            lines.clear();
        }
        fail(msg);
        return;
    }
    respond(method, obj["result"].toObject());
}
void Chat::choose(int n) {
    if (questions.isEmpty())
        return;
    Question q = questions.takeFirst();
    Json result;
    if (acp) {
        Json outcome{{"outcome", "cancelled"}};
        if (n >= 0 && n < q.options.size())
            outcome = {{"outcome", "selected"}, {"optionId", q.options.at(n).toObject()["optionId"]}};
        result["outcome"] = outcome;
    } else
        result["decision"] = n == 0 ? "accept" : "decline";
    post({{"id", q.id}, {"result", result}});
    changed();
}
void Chat::refresh() {
    if (!ready)
        return;
    Json p{{"cwd", cwd}};
    if (!acp)
        p["limit"] = 80;
    issue(acp ? "session/list" : "thread/list", p);
}
void Chat::acpOptions(Json r) {
    auto available = r["models"].toObject();
    QStringList levels;
    auto next = available["currentModelId"].toString(model);
    QList<Model> found;
    for (auto v : available["availableModels"].toArray()) {
        auto m = v.toObject();
        Str id = m["modelId"].toString();
        found.push_back({id, m["name"].toString(id)});
    }
    for (auto v : r["configOptions"].toArray()) {
        auto o = v.toObject();
        auto id = o["id"].toString();
        if (id == "model") {
            next = o["currentValue"].toString(next);
            if (found.isEmpty())
                for (auto val : o["options"].toArray()) {
                    auto item = val.toObject();
                    auto key = item["value"].toString();
                    if (!key.isEmpty())
                        found.push_back({key, item["name"].toString(key)});
                }
        }
        if (id == "thought_level") {
            level = o["currentValue"].toString();
            for (auto val : o["options"].toArray()) {
                Str key = val.toObject()["value"].toString();
                if (!key.isEmpty())
                    levels << key;
            }
        }
    }
    if (!found.isEmpty())
        models = found;
    if (!levels.isEmpty())
        for (auto& m : models) {
            m.levels = levels;
            m.preferred = level;
        }
    if (!next.isEmpty())
        model = next;
}
void Chat::respond(Str method, Json r) {
    if (method == "initialize") {
        if (!acp) {
            issue("initialized", {}, true);
            issue("model/list");
        } else {
            ready = true;
            loading.clear();
            refresh();
        }
    } else if (method == "model/list") {
        for (auto v : r["data"].toArray()) {
            Json o = v.toObject();
            Str id = o["id"].toString(o["model"].toString());
            if (id.isEmpty() || o["hidden"].toBool())
                continue;
            Model item{id, o["displayName"].toString(id), {}, o["defaultReasoningEffort"].toString()};
            for (auto lvl : o["supportedReasoningEfforts"].toArray())
                item.levels << lvl.toObject()["reasoningEffort"].toString();
            models.push_back(item);
            if (model.isEmpty() || o["isDefault"].toBool()) {
                model = id;
                level = item.preferred;
            }
        }
        ready = true;
        loading.clear();
        refresh();
    } else if (method == "thread/list" || method == "session/list") {
        auto previous = history;
        history.clear();
        for (auto v : r[acp ? "sessions" : "data"].toArray()) {
            auto o = v.toObject();
            auto key = o[acp ? "sessionId" : "id"].toString();
            if (key.isEmpty() || o["cwd"].toString(cwd) != cwd)
                continue;
            Str title = o[acp ? "title" : "name"].toString().trimmed();
            if (title.isEmpty())
                title = o["preview"].toString().simplified();
            if (title.isEmpty())
                for (auto& h : previous)
                    if (h.id == key)
                        title = h.title;
            if (title.isEmpty())
                continue;
            auto stamp = o["updatedAt"];
            auto t = acp ? QDateTime::fromString(stamp.toString(), Qt::ISODate).toSecsSinceEpoch()
                         : stamp.toInteger();
            history.push_back({key, title.left(160), t});
        }
        if (!session.isEmpty())
            for (auto& h : previous)
                if (h.id == session &&
                    std::none_of(history.begin(), history.end(), [&](auto& x) { return x.id == session; }))
                    history.prepend(h);
    } else if (method == "thread/start" || method == "thread/resume") {
        auto t = r["thread"].toObject();
        session = t["id"].toString();
        if (session.isEmpty()) {
            fail("未能创建会话。");
            return;
        }
        if (restoring) {
            model = r["model"].toString(model);
            level = r["reasoningEffort"].toString(level);
            for (auto turnData : t["turns"].toArray())
                for (auto item : turnData.toObject()["items"].toArray())
                    codexItem(item.toObject(), true);
        }
        if (!pending.isEmpty())
            run();
        else
            finish();
    } else if (method == "session/new" || method == "session/load") {
        auto desired = model;
        auto effort = level;
        session = r["sessionId"].toString(session);
        if (session.isEmpty()) {
            fail("未能创建会话。");
            return;
        }
        acpOptions(r);
        if (!restoring && !desired.isEmpty()) {
            model = desired;
            level = effort;
        }
        if (!pending.isEmpty())
            run();
        else
            finish();
    } else if (method == "turn/start") {
        turn = r["turn"].toObject()["id"].toString();
        if (stopping && !turn.isEmpty())
            issue("turn/interrupt", {{"threadId", session}, {"turnId", turn}});
    } else if (method == "session/set_mode" || method == "session/set_config_option") {
        auto keepModel = model, keepLevel = level;
        acpOptions(r);
        if (!config.isEmpty()) {
            model = keepModel;
            level = keepLevel;
        }
        nextAcp();
    } else if (method == "session/prompt") {
        if (r["stopReason"].toString() == "cancelled")
            lines.push_back({Entry::Info, "已停止"});
        finish();
        refresh();
    }
}
void Chat::trackTitle(Str text) {
    for (auto& v : history)
        if (v.id == session)
            return;
    history.prepend({session, text.simplified().left(55), QDateTime::currentSecsSinceEpoch()});
}
void Chat::fresh() {
    if (waiting())
        return;
    session.clear();
    draft.clear();
    lines.clear();
    questions.clear();
    pending.clear();
    failure.clear();
    changed();
}
void Chat::prepare() {
    if (!ready || waiting() || !session.isEmpty())
        return;
    pendingStart = true;
    loading = "正在读取模型";
    thread();
    changed();
}
void Chat::load(Str id) {
    if (waiting() || !ready || id.isEmpty() || id == session)
        return;
    fresh();
    session = id;
    restoring = true;
    loading = "正在恢复会话";
    thread();
    changed();
}
void Chat::thread() {
    Json opts{{"cwd", cwd}};
    if (acp) {
        opts["mcpServers"] = Arr{};
        if (!session.isEmpty())
            opts["sessionId"] = session;
        issue(session.isEmpty() ? "session/new" : "session/load", opts);
    } else {
        if (!session.isEmpty())
            opts["threadId"] = session;
        else if (!model.isEmpty())
            opts["model"] = model;
        bool ro = scope["scope"].toString() == "read";
        opts["sandbox"] = ro ? "read-only" : "workspace-write";
        if (!ro && !scope["roots"].toArray().isEmpty())
            opts["config"] = Json{{"sandbox_workspace_write.additional_writable_roots", scope["roots"]}};
        opts["approvalPolicy"] = ro ? "never" : "on-request";
        issue(session.isEmpty() ? "thread/start" : "thread/resume", opts);
    }
}
void Chat::send(Str text) {
    if (!ready || waiting() || text.trimmed().isEmpty())
        return;
    draft.clear();
    failure.clear();
    pending = text.trimmed();
    pendingStart = true;
    loading = "正在准备会话";
    if (session.isEmpty())
        thread();
    else
        run();
    changed();
}
void Chat::run() {
    if (stopping) {
        draft = pending;
        finish();
        return;
    }
    active = true;
    loading = "正在处理";
    turn.clear();
    if (acp) {
        config.clear();
        if (scope["scope"].toString() == "read")
            config.push_back({"mode", "plan"});
        if (!model.isEmpty())
            config.push_back({"model", model});
        if (!level.isEmpty())
            config.push_back({"thought_level", level});
        nextAcp();
    } else {
        Json opts{{"threadId", session},
                  {"input", Arr{Json{{"type", "text"}, {"text", pending}, {"text_elements", Arr{}}}}}};
        if (!model.isEmpty())
            opts["model"] = model;
        if (!level.isEmpty())
            opts["effort"] = level;
        lines.push_back({Entry::User, pending});
        trackTitle(pending);
        pending.clear();
        pendingStart = false;
        issue("turn/start", opts);
    }
}
void Chat::nextAcp() {
    if (stopping) {
        draft = pending;
        finish();
        return;
    }
    if (!config.isEmpty()) {
        auto [id, value] = config.takeFirst();
        if (id == "mode")
            issue("session/set_mode", {{"sessionId", session}, {"modeId", value}});
        else
            issue("session/set_config_option",
                  {{"sessionId", session}, {"configId", id}, {"value", value}});
        return;
    }
    lines.push_back({Entry::User, pending});
    trackTitle(pending);
    issue("session/prompt",
          {{"sessionId", session}, {"prompt", Arr{Json{{"type", "text"}, {"text", pending}}}}});
    pendingStart = false;
    pending.clear();
}
void Chat::cancel() {
    if (stopping || (!active && !pendingStart))
        return;
    while (!questions.isEmpty())
        choose(-1);
    stopping = true;
    loading = "正在停止";
    if (!pendingStart) {
        if (acp)
            issue("session/cancel", {{"sessionId", session}}, true);
        else if (!turn.isEmpty())
            issue("turn/interrupt", {{"threadId", session}, {"turnId", turn}});
    }
    changed();
}
void Chat::finish() {
    active = restoring = pendingStart = stopping = false;
    questions.clear();
    turn.clear();
    loading.clear();
    pending.clear();
    config.clear();
}
void Chat::fail(Str msg) {
    if (!pending.isEmpty())
        draft = pending;
    else if (active && !lines.isEmpty() && lines.last().kind == Entry::User)
        draft = lines.last().text;
    finish();
    failure = msg;
    if (ready)
        lines.push_back({Entry::Problem, msg});
}

void Chat::append(Str id, Str text, bool complete) {
    if (text.isEmpty())
        return;
    if (!lines.isEmpty() && lines.last().kind == Entry::Reply && lines.last().id == id) {
        if (complete)
            lines.last().text = text;
        else
            lines.last().text += text;
    } else
        lines.push_back({Entry::Reply, text, {}, id});
}
void Chat::patch(Str id, Str title, Str body) {
    if (!id.isEmpty())
        for (auto it = lines.rbegin(); it != lines.rend(); ++it) {
            if (it->kind != Entry::Action || it->id != id)
                continue;
            if (!body.isEmpty())
                it->detail = body.right(80000);
            if (!title.isEmpty())
                it->text = title;
            return;
        }
    if (!title.isEmpty())
        lines.push_back({Entry::Action, title, body.right(80000), id});
}
void Chat::codexItem(Json item, bool done) {
    auto type = item["type"].toString(), id = item["id"].toString();
    if (type == "userMessage" && restoring)
        lines.push_back({Entry::User, asText(item["content"])});
    if (type == "agentMessage" && done)
        append(id, item["text"].toString(), true);
    if (type == "commandExecution") {
        Str cmd = item["command"].toString();
        Str head = done ? (item["exitCode"].toInt() == 0 ? "已运行" : "命令出错") : "正在执行";
        patch(id, head + "   " + cmd.simplified().left(96),
              cmd + "\n" + item["aggregatedOutput"].toString());
    }
    if (type == "fileChange") {
        QStringList paths, details;
        for (auto v : item["changes"].toArray()) {
            auto c = v.toObject();
            auto path = c["path"].toString();
            paths << path.section('/', -1);
            details << path + "\n" + c["diff"].toString();
        }
        patch(id, "文件改动   " + paths.join("、"), details.join("\n"));
    }
    if (type == "mcpToolCall")
        patch(id, (done ? "已调用   " : "调用中   ") + item["tool"].toString(),
              asText(item["result"].toObject()["content"]));
    if (type == "webSearch")
        patch(id, "搜索   " + item["query"].toString(), {});
}
void Chat::notice(Str key, Json p) {
    if (acp) {
        if (key != "session/update")
            return;
        if (!session.isEmpty() && p["sessionId"].toString() != session)
            return;
        auto o = p["update"].toObject();
        auto k = o["sessionUpdate"].toString();
        if (k == "agent_message_chunk")
            append({}, asText(o["content"]));
        if (k == "user_message_chunk" && restoring)
            lines.push_back({Entry::User, asText(o["content"])});
        if (k == "config_option_update")
            acpOptions(o);
        if (k == "tool_call" || k == "tool_call_update") {
            Str detail = asText(o["content"]);
            if (detail.isEmpty())
                detail = asText(o["rawInput"]);
            patch(o["toolCallId"].toString(), o["title"].toString(), detail);
        }
        return;
    }
    if (p.contains("threadId") && p["threadId"].toString() != session)
        return;
    if (!active)
        return;
    if (key == "item/agentMessage/delta")
        append(p["itemId"].toString(), p["delta"].toString());
    if (key == "item/started" || key == "item/completed")
        codexItem(p["item"].toObject(), key == "item/completed");
    if (key == "turn/diff/updated")
        patch("diff:" + p["turnId"].toString(), "查看本轮改动", p["diff"].toString());
    if (key == "turn/completed") {
        auto t = p["turn"].toObject();
        auto status = t["status"].toString();
        if (status == "interrupted")
            lines.push_back({Entry::Info, "已停止"});
        if (status == "failed")
            fail(t["error"].toObject()["message"].toString("这轮没有成功，请重试。"));
        else
            finish();
        refresh();
    }
}
} // namespace bz
