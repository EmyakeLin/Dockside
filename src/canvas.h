#pragma once
#include "domain.h"
namespace desk {
namespace ink {
inline const Color paper("#fdf5f8"), panel("#ffffff"), rail("#fffafc"), text("#2b1f24"), sub("#785965"),
    muted("#8b6d77"), line("#f2dbe5"), accent("#3b1828"), green("#248459"), soft("#f8e5ee"),
    orange("#b65a3e"), warm("#ffefe8"), danger("#b42c4c"), pale("#fcf2f6"), blue("#278898");
constexpr double unit = 4, base = 30, rad = base / 2, pad = 24, smallRadius = rad / 2, large = rad + 2;
} // namespace ink
enum Align { Left, Center, Right };
enum Btn { Light, Strong, Ghost, Quiet, Red, Tint };
struct Hit {
    R rect;
    Act act;
    Str id, tip;
};
struct Theme {
    static QFont font(double px, int weight = 400, bool numeral = false);
    static double width(const Str&, int px = 14, int wt = 400);
    static QPixmap landscape(QSize size, double dpr);
    static bool renderInstaller(const Str& folder);
};
class Canvas {
  public:
    QPainter& p;
    QList<Hit>& targets;
    QHash<Str, double>& heat;
    Str pressed, focus;
    double t;
    R clip;
    Canvas(QPainter& p, QList<Hit>& v, QHash<Str, double>& h, Str down, Str focused, double tm, R area)
        : p(p), targets(v), heat(h), pressed(down), focus(focused), t(tm), clip(area) {}
    void box(R r, Color fill, double rad = ink::rad, Color stroke = Qt::transparent, double w = 1);
    void diamond(Pt c, double radius, Color);
    void circle(Pt c, double radius, Color);
    void line(Pt, Pt, Color c = ink::line, double w = 1);
    void label(R r, Str s, int size = 14, Color c = ink::text, int wt = 400, Align a = Left,
               bool digits = false);
    void paragraph(R, Str, int size = 14, Color c = ink::sub);
    void icon(R, Str name, Color c = ink::text, double angle = 0);
    void hit(R, Act a, Str id, Str tip = {});
    void btn(R, Str text, Str icon, Act a, Str id, Btn style = Light, Str tip = {}, bool spin = false);
    void gauge(R, double val, Color fill = ink::accent);
    void badge(R, Str, Color fg = ink::accent, Color bg = ink::soft, bool dot = true);
    void spin(Pt c, Color color = ink::accent);
    void toggle(R, bool state, Act, Str id);
    void hot(R, Str id, double rad = ink::smallRadius);
};
Color mix(Color, Color, double);
} // namespace desk
