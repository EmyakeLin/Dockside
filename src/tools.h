#pragma once
#include "prefix.h"

namespace desk {
enum class Tool { Terminal, Codex, Antigravity };
enum class ToolStage { Waiting, Checking, Ready, Missing, Download, Verify, Extract, Failed };
struct ToolStatus {
    ToolStage stage = ToolStage::Waiting;
    Str note;
    qint64 bytes = 0;
};
struct ToolSpec {
    Tool id;
    Str name, version, host, folder, executable;
    QStringList urls;
    QByteArray digest;
    qint64 bytes;
};
struct Toolchain {
    using Feedback = std::function<void(Tool, ToolStatus)>;
    static const QList<ToolSpec>& specs();
    static Str executable(Tool);
    static bool prepare(const QSet<Tool>& requested, const Feedback& update);
    static int unattended(bool install);
    static bool dialog(QWidget* parent, bool automatic);
};
} // namespace desk
