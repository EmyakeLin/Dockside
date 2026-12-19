#include "tools.h"
#include "canvas.h"
namespace desk {
namespace {
using namespace ink;
class ToolsDialog final : public QDialog {
    bool automatic, stopping = false, success = false, attempted = false;
    QPushButton *action, *back;
    QList<QCheckBox*> selection;
    ToolStatus rows[3];
    QThread* worker = nullptr;
    QTimer tick;
    QElapsedTimer started;
    QSet<Tool> requested;
    static bool missing(const ToolStatus& s) {
        return s.stage == ToolStage::Missing || s.stage == ToolStage::Failed;
    }
    QSet<Tool> chosen() const {
        QSet<Tool> result;
        for (const auto& p : Toolchain::specs())
            if (selection[int(p.id)]->isChecked() && missing(rows[int(p.id)]))
                result.insert(p.id);
        return result;
    }
    void refresh() {
        qint64 size = 0;
        for (const auto& p : Toolchain::specs()) {
            const int i = int(p.id);
            selection[i]->setEnabled(!worker && missing(rows[i]));
            if (chosen().contains(p.id))
                size += p.bytes;
        }
        back->setText(stopping ? "正在取消" : worker ? "取消" : automatic ? "稍后再试" : "关闭");
        back->setEnabled(!stopping);
        action->setEnabled(!worker);
        if (worker)
            action->setText(requested.isEmpty() ? "正在检测…" : "正在准备…");
        else if (success)
            action->setText("完成");
        else if (size)
            action->setText((attempted ? "重试安装  " : "安装所选  ") +
                            Str::number((size + 999999) / 1000000) + " MB");
        else
            action->setText("重新检测");
        update();
    }
    void start(QSet<Tool> tools) {
        if (worker)
            return;
        stopping = false;
        success = false;
        requested = tools;
        attempted |= !tools.isEmpty();
        for (auto& s : rows)
            s = {};
        started.restart();
        worker = QThread::create([this, tools] {
            Toolchain::prepare(tools, [this](Tool id, ToolStatus status) {
                QMetaObject::invokeMethod(
                    this,
                    [this, id, status] {
                        const int i = int(id);
                        rows[i] = status;
                        if (status.stage == ToolStage::Ready)
                            selection[i]->setChecked(false);
                        refresh();
                    },
                    Qt::QueuedConnection);
            });
        });
        connect(worker, &QThread::finished, this, [this] {
            tick.stop();
            worker->deleteLater();
            worker = nullptr;
            success = std::all_of(std::begin(rows), std::end(rows),
                                  [](auto& r) { return r.stage == ToolStage::Ready; });
            refresh();
            if (stopping) {
                QDialog::reject();
                return;
            }
            if (automatic && success)
                QTimer::singleShot(500, this, [this] {
                    if (!worker && success)
                        accept();
                });
        });
        tick.start(75);
        refresh();
        worker->start();
    }
    void reject() override {
        if (worker) {
            stopping = true;
            worker->requestInterruption();
            refresh();
            return;
        }
        QDialog::reject();
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        QList<Hit> hits;
        QHash<Str, double> heat;
        Canvas c(p, hits, heat, {}, {}, started.elapsed(), rect());
        p.fillRect(rect(), paper);
        c.icon({25, 24, 48, 48}, "brand");
        c.label({86, 18, 470, 35}, automatic ? "准备运行环境" : "运行依赖", 22, text, 600);
        c.label({86, 53, 480, 23}, "复用现有安装，仅为泊舟补齐缺少的工具。", 13, sub);
        for (const auto& tool : Toolchain::specs()) {
            int i = int(tool.id);
            double y = 96 + i * 92;
            const auto& row = rows[i];
            auto phase = row.stage;
            c.box({23, y, 514, 82}, panel, 13, line);
            c.icon({72, y + 20, 39, 39}, i == 0 ? "monitor" : i == 1 ? "codex" : "agy", accent);
            c.label({124, y + 10, 304, 28}, tool.name, 15, text, 600);
            const bool error = phase == ToolStage::Failed, ready = phase == ToolStage::Ready;
            const bool active = phase == ToolStage::Checking || phase == ToolStage::Download ||
                                phase == ToolStage::Verify || phase == ToolStage::Extract;
            if (active)
                c.spin({506, y + 24}, accent);
            else if (ready)
                c.icon({495, y + 13, 22, 22}, "check", green);
            else if (error)
                c.icon({495, y + 13, 22, 22}, "alert", danger);
            Str note = row.note;
            if (phase == ToolStage::Waiting)
                note = "等待检测";
            if (phase == ToolStage::Missing)
                note += "  ·  " + tool.host + "  " + tool.version;
            if (phase == ToolStage::Download) {
                note += Str("     %1 / %2 MB")
                            .arg(row.bytes / 1.e6, 0, 'f', 1)
                            .arg(tool.bytes / 1.e6, 0, 'f', 1);
                c.gauge({124, y + 65, 387, 4}, 100. * row.bytes / tool.bytes, blue);
            }
            c.label({124, y + 38, 392, 22}, note, 13, error ? danger : ready ? green : sub);
        }
        auto hint = success               ? Str("工具已就绪。打开账号池，点击「登录」完成授权。")
                    : worker && attempted ? Str("正在从官方源下载并校验文件。可取消，已安装的工具会保留。")
                                          : Str("下载后校验 SHA-256，保存在安装目录的 runtime 文件夹。");
        c.label({25, 374, 513, 27}, hint, 13, sub);
        c.line({24, 413}, {536, 413}, line);
    }

  public:
    explicit ToolsDialog(QWidget* parent, bool autostart) : QDialog(parent), automatic(autostart) {
        setWindowTitle("泊舟 · 运行依赖");
        setWindowFlag(Qt::WindowContextHelpButtonHint, false);
        setFixedSize(560, 490);
        setFont(Theme::font(14));
        setStyleSheet(
            "QPushButton{background:white;color:#3b1828;border:1px solid #efd5e3;border-radius:9px;}"
            "QPushButton:hover{background:#f8e5ee;}QPushButton#primary{background:#3b1828;color:white;}"
            "QPushButton#primary:hover{background:#60263f;}QPushButton:disabled,QPushButton#primary:"
            "disabled{background:#f1e5eb;color:#896674;}"
            "QPushButton:focus{border:2px solid #5ec3d4;}QCheckBox::indicator{width:17px;height:17px;}");
        action = new QPushButton(this);
        action->setObjectName("primary");
        action->setGeometry(350, 431, 185, 39);
        action->setCursor(Qt::PointingHandCursor);
        back = new QPushButton(this);
        back->setGeometry(25, 431, 115, 39);
        back->setCursor(Qt::PointingHandCursor);
        connect(back, &QPushButton::clicked, this, [this] { reject(); });
        connect(action, &QPushButton::clicked, this, [this] {
            if (success)
                accept();
            else
                start(chosen());
        });
        QSet<Tool> tasks;
        for (const auto& spec : Toolchain::specs()) {
            auto box = new QCheckBox(this);
            box->setGeometry(42, 124 + int(spec.id) * 92, 26, 26);
            box->setAccessibleName(spec.name);
            box->setCursor(Qt::PointingHandCursor);
            box->setChecked(true);
            selection << box;
            connect(box, &QCheckBox::toggled, this, [this] { refresh(); });
            if (automatic)
                tasks.insert(spec.id);
        }
        connect(&tick, &QTimer::timeout, this, [this] { update(); });
        start(tasks);
    }
    ~ToolsDialog() override {
        if (worker) {
            worker->requestInterruption();
            worker->wait();
            delete worker;
        }
    }
};
} // namespace
bool Toolchain::dialog(QWidget* parent, bool automatic) {
    ToolsDialog view(parent, automatic);
    return view.exec() == QDialog::Accepted;
}
} // namespace desk
