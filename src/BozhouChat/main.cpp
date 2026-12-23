#include "ui/desk.h"
#ifdef BOZHOU_CHECKS
#include "tests/check.h"
#include "tests/film.h"
#endif
using namespace bz;
int main(int argc, char** argv) {
    QApplication a(argc, argv);
    a.setApplicationName("BozhouChat");
    a.setStyle("Fusion");
    a.setFont(face(14));
#ifdef BOZHOU_CHECKS
    auto args = a.arguments();
    if (args.value(1) == "--check") {
        Desk win(true);
        return checkpoints(win, args.value(2));
    }
    if (args.value(1) == "--film") {
        Desk win(true);
        return win.film(args.value(2));
    }
    if (args.value(1) == "--probe" || args.value(1) == "--live") {
        Desk win(true);
        return live(win, args.value(2), args.value(3), args.value(1) == "--live");
    }
#endif
    auto path = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(path);
    QLockFile lease(path + "/active.lock");
    if (!lease.tryLock(0)) {
        if (auto wnd = FindWindowW(nullptr, L"泊舟对话")) {
            if (IsIconic(wnd))
                ShowWindowAsync(wnd, SW_RESTORE);
            SetForegroundWindow(wnd);
            return 0;
        }
        if (lease.error() == QLockFile::LockFailedError)
            return 0;
    }
    Desk w;
    if (auto display = QGuiApplication::primaryScreen()) {
        auto area = display->availableGeometry();
        w.resize(qMin(1220, area.width() - 40), qMin(815, area.height() - 44));
        w.move(area.center() - w.rect().center());
    }
    w.show();
    return a.exec();
}
