#pragma once
#include "canvas.h"
#include "runtime.h"
namespace desk {
struct Scroll {
    double y = 0, max = 0, goal = 0;
    R track, thumb;
    void reset() { *this = {}; }
    void move(double by) { goal = qBound(0., goal + by, max); }
};
struct Draft {
    Account a;
    Str machine;
    bool attach = false, creating = false;
    Act confirm;
    Str title, description;
};
class Desk : public QWidget {
    Backend& b;
    State& s;
    Page page = Page::Home;
    Sheet sheet = Sheet::None;
    Draft d;
    int filter = 0;
    Scroll content, side;
    double reveal = 0, navTop = 0;
    bool closing = false, dragging = false;
    double dragOffset = 0;
    QHash<Str, double> heat;
    Str hover, down, kbd, message;
    QPointF cursor;
    QList<Hit> hits;
    QElapsedTimer elapsed;
    QTimer animation, toast, tooltip;
    QLineEdit *alias, *path, *search;
    double left = 0, span = 0, railW = 0, bodyY = 0, modalX = 0, modalW = 0;
    void advance();
    void say(Str);
    void navigate(Page);
    void dispatch(Act);
    void present(Sheet, Str id = {});
    void dismiss();
    void confirm(Act, Str, Str);
    void commit(Act);
    void open(Act);

    void field(QLineEdit*, R);
    void chooseFolder();
    void setScroll(Canvas&, Scroll&, R, double);
    Hit at(Pt) const;
    Qt::Edges edges(Pt) const;
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void leaveEvent(QEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    bool eventFilter(QObject*, QEvent*) override;
    void chrome(Canvas&);
    void mainPage(Canvas&);
    double home(Canvas&, double);
    double accounts(Canvas&, double);
    double accountList(Canvas&, double, const QList<Account>&, bool);
    double docker(Canvas&, double);
    double windows(Canvas&, double, bool brief = false);
    double settings(Canvas&, double);
    void drawer(Canvas&);
    double accountDetail(Canvas&, R);
    double form(Canvas&, R);

    double picker(Canvas&, R);
    double machine(Canvas&, R);
    void segments(Canvas&, R, QStringList, int, Str, Op op = Op::Field);

  public:
    Desk(Backend&);
    void shortcut(int);
    bool nativeEvent(const QByteArray&, void*, qintptr*) override;
    bool capture(Str, Str);
};
Str percent(double);
Str windowType(Str);
} // namespace desk
