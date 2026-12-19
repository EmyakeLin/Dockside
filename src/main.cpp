#include "desk.h"
#include "version.h"
#include "tools.h"
#ifdef BOZHOU_CHECKS
#include "checks.h"
#endif
namespace desk {
bool Desk::capture(Str view, Str out) {
    if (view.startsWith("container")) {
        s.local = false;
        view = view.mid(9);
    }
    if (view == "accounts")
        page = Page::Accounts;
    if (view == "docker")
        page = Page::Docker;
    if (view == "settings")
        page = Page::Settings;
    if (view == "windows")
        page = Page::Windows;
    if (view == "new")
        dispatch({Op::NewWindow, s.local ? "pc-codex" : "ui"});
    if (view == "add")
        dispatch({Op::Create});
    if (view == "detail")
        dispatch({Op::Inspect, s.local ? "pc-agy" : "api"});
    if (view == "assign")
        dispatch({Op::Assign, "ui"});
    if (view == "narrow")
        resize(950, 680);
    if (view != "narrow")
        resize(1240, 820);
    if (sheet != Sheet::None)
        reveal = 1;
    navTop = int(page) * 52.;
    auto pm = grab();
    return pm.save(out, "PNG");
}
} // namespace desk
using namespace desk;
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setApplicationName("Bozhou");
    app.setApplicationVersion(BOZHOU_VERSION);
    auto args = app.arguments();
    if (args.size() == 2 && args[1] == "--setup-tools")
        return Toolchain::dialog(nullptr, true) ? 0 : 1;
    if (args.size() == 2 && (args[1] == "--check-tools" || args[1] == "--setup-tools-silent"))
        return Toolchain::unattended(args[1] == "--setup-tools-silent");
    if (args.size() == 3 && args[1] == "--render-installer")
        return Theme::renderInstaller(args[2]) ? 0 : 6;
    Backend backend;
#ifdef BOZHOU_CHECKS
    if (args.contains("--icon")) {
        QSvgRenderer svg(QString(":/icons/brand.svg"));
        QList<QByteArray> bits;
        for (int i : {16, 24, 32, 48, 64, 96, 128, 256}) {
            QImage im(i, i, QImage::Format_ARGB32_Premultiplied);
            im.fill(Qt::transparent);
            QPainter p(&im);
            svg.render(&p);
            p.end();
            QBuffer png;
            png.open(QIODevice::WriteOnly);
            im.save(&png, "PNG");
            bits << png.data();
        }
        QFile f(app.applicationDirPath() + "/../src/logo.ico");
        if (!f.open(QIODevice::WriteOnly))
            return 5;
        QDataStream st(&f);
        st.setByteOrder(QDataStream::LittleEndian);
        st << quint16(0) << quint16(1) << quint16(bits.size());
        int i = 0, at = 6 + 16 * bits.size();
        for (int n : {16, 24, 32, 48, 64, 96, 128, 256}) {
            auto l = bits[i++].size();
            st << quint8(n) << quint8(n) << quint16(0) << quint16(1) << quint16(32) << quint32(l)
               << quint32(at);
            at += l;
        }
        for (auto& v : bits)
            f.write(v);
        return 0;
    }
#endif
    int choice =
        QStringList{"", "--host", "--codex-a", "--antigravity", "--codex-b"}.indexOf(args.value(1));
    auto dir = app.applicationDirPath();
    QDir().mkpath(dir + "/../data");
    QLockFile lock(dir + "/../data/instance.lock");
    lock.setStaleLockTime(0);
    if (args.size() >= 4 && args[1] == "--shot") {
        if (!backend.book.load(backend.state))
            return 5;
        Desk w(backend);
        return w.capture(args[2], args[3]) ? 0 : 6;
    }
    if (!lock.tryLock(5)) {
        if (lock.error() != QLockFile::LockFailedError) {
            QMessageBox::critical(nullptr, "泊舟", "无法写入数据目录，请将泊舟安装在当前用户可写的目录。");
            return 5;
        }
        if (auto hw = FindWindowW(nullptr, L"泊舟")) {
            Native::focus(quintptr(hw));
            if (choice > 0)
                PostMessageW(hw, WM_APP + 772, choice, 0);
        }
        return 0;
    }
#ifdef BOZHOU_CHECKS
    if (args.contains("--check-native") || args.contains("--check-docker")) {
        if (!backend.book.load(backend.state))
            return 5;
        return checkTerminals(app, backend, args.contains("--check-docker"));
    }
#endif
    if (!backend.init()) {
        QMessageBox::critical(nullptr, "泊舟",
                              "无法读取账号配置，已保留原文件。请检查 data/accounts.json。");
        return 5;
    }
    Desk w(backend);
#ifdef BOZHOU_CHECKS
    if (args.contains("--probe")) {
        QTimer::singleShot(45000, &app, &QCoreApplication::quit);
        QTimer poll;
        QObject::connect(&poll, &QTimer::timeout, &app, [&] {
            if (backend.state.refreshing.isEmpty()) {
                QFile f(dir + "/../build/native-test.log");
                f.open(QIODevice::WriteOnly);
                for (auto& a : backend.state.accounts)
                    if (a.host())
                        f.write(
                            (a.name + " " + a.status() + " " + a.issue + " " + a.groups().join(",") + "\n")
                                .toUtf8());
                app.quit();
            }
        });
        poll.start(1300);
        return app.exec();
    }
#endif
    w.show();
    if (choice > 0)
        w.shortcut(choice);
    return app.exec();
}
