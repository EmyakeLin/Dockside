#include "canvas.h"
namespace desk {
using namespace ink;
Color mix(Color a, Color b, double f) {
    f = qBound(0., f, 1.);
    auto x = [&](int l, int r) { return int(l + (r - l) * f + .5); };
    return Color(x(a.red(), b.red()), x(a.green(), b.green()), x(a.blue(), b.blue()),
                 x(a.alpha(), b.alpha()));
}
QFont Theme::font(double px, int weight, bool num) {
    QFont f(num ? "Segoe UI" : "Microsoft YaHei UI");
    f.setPixelSize(int(px));
    f.setWeight(static_cast<QFont::Weight>(weight));
    f.setHintingPreference(QFont::PreferNoHinting);
    return f;
}
double Theme::width(const Str& s, int px, int w) {
    return QFontMetricsF(font(px, w)).horizontalAdvance(s);
}
void Canvas::box(R r, Color fill, double radius, Color stroke, double w) {
    p.setPen(stroke.alpha() ? QPen(stroke, w) : QPen(Qt::NoPen));
    p.setBrush(fill);
    if (stroke.alpha())
        r.adjust(w / 2, w / 2, -w / 2, -w / 2);
    p.drawRoundedRect(r, radius, radius);
}
void Canvas::diamond(Pt a, double r, Color color) {
    p.save();
    p.translate(a);
    p.rotate(45);
    box({-r * .72, -r * .72, r * 1.44, r * 1.44}, color, .75);
    p.restore();
}
void Canvas::circle(Pt c, double radius, Color f) {
    p.setPen(Qt::NoPen);
    p.setBrush(f);
    p.drawEllipse(c, radius, radius);
}
void Canvas::line(Pt a, Pt b, Color c, double w) {
    p.setPen(QPen(c, w, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(a, b);
}
void Canvas::label(R r, Str s, int size, Color c, int wt, Align align, bool digits) {
    if (r.width() <= 1 || s.isEmpty())
        return;
    auto f = Theme::font(size, wt, digits);
    QFontMetricsF m(f);
    p.setFont(f);
    p.setPen(c);
    if (m.horizontalAdvance(s) > r.width() + .5)
        s = m.elidedText(s, Qt::ElideRight, r.width());
    p.drawText(r,
               Qt::AlignVCenter | Qt::TextSingleLine |
                   (align == Center  ? Qt::AlignHCenter
                    : align == Right ? Qt::AlignRight
                                     : Qt::AlignLeft),
               s);
}
void Canvas::paragraph(R r, Str s, int size, Color c) {
    p.setFont(Theme::font(size));
    p.setPen(c);
    p.drawText(r, Qt::AlignLeft | Qt::AlignTop | Qt::TextWrapAnywhere, s);
}
void Canvas::icon(R r, Str name, Color c, double angle) {
    auto dpr = p.device()->devicePixelRatioF();
    int dim = qRound(dpr * r.height());
    if (dim <= 0)
        return;
    auto key = "bozhou/" + name + c.name() + Str::number(dim);
    QPixmap pm;
    if (!QPixmapCache::find(key, &pm)) {
        QFile file(":/icons/" + name + ".svg");
        if (!file.open(QIODevice::ReadOnly))
            return;
        QSvgRenderer svg(file.readAll().replace("#112233", c.name().toLatin1()));
        pm = QPixmap(dim, dim);
        pm.fill(Qt::transparent);
        QPainter tmp(&pm);
        svg.render(&tmp);
        tmp.end();
        QPixmapCache::insert(key, pm);
    }
    p.save();
    if (angle) {
        p.translate(r.center());
        p.rotate(angle);
        p.translate(-r.center());
    }
    p.drawPixmap(r, pm, pm.rect());
    p.restore();
}
void Canvas::hit(R r, Act a, Str id, Str tip) {
    auto target = r.intersected(clip);
    if (target.isEmpty())
        return;
    targets << Hit{target, a, id, tip};
    if (id == focus)
        box(target.adjusted(2, 2, -2, -2), Qt::transparent, 9, Color("#5ec3d4"), 1.7);
}
void Canvas::hot(R r, Str id, double radius) {
    auto f = heat.value(id);
    if (f > 0)
        box(r, Color(160, 44, 91, int(17 * f)), radius);
}
void Canvas::btn(R r, Str s, Str ico, Act a, Str id, Btn style, Str tip, bool loading) {
    double h = heat.value(id);
    bool down = pressed == id;
    Color fg = style == Strong  ? panel
               : style == Red   ? danger
               : style == Quiet ? sub
               : style == Tint  ? accent
                                : text;
    Color bg = style == Strong  ? accent
               : style == Red   ? Color("#fcedf1")
               : style == Tint  ? soft
               : style == Light ? panel
                                : Color(255, 255, 255, 0);
    auto hotbg = style == Strong ? Color("#522238")
                 : style == Red  ? Color("#fbd7df")
                 : style == Tint ? Color("#f2d5e3")
                                 : Color("#f8e5ee");
    p.save();
    if (down)
        p.translate(0, 1);
    double radius = qMin(10., r.height() * .24);
    box(r, mix(bg, hotbg, down ? 1 : h), radius,
        style == Light ? mix(ink::line, Color("#dfc2cf"), h) : Color(Qt::transparent));
    bool both = !ico.isEmpty() && !s.isEmpty();
    int px = r.height() >= 38 ? 14 : 13;
    int wt = style == Strong ? 600 : 500;
    double w = Theme::width(s, px, wt),
           ix = ico.isEmpty() ? 0
                              : (s.isEmpty()        ? 18
                                 : r.height() >= 38 ? 18
                                                    : 16),
           gap = both ? 7 : 0;
    double x = r.center().x() - (ix + w + gap) * .5, y = r.center().y();
    if (loading)
        spin({x + ix / 2, y}, fg);
    else if (ix)
        icon({x, y - ix / 2, ix, ix}, ico, fg);
    if (!s.isEmpty())
        label(R(x + ix + gap - 1, r.y(), w + 3, r.height()), s, px, fg, wt, Center);
    p.restore();
    hit(r, a, id, tip);
}
void Canvas::gauge(R r, double val, Color fill) {
    box(r, Color("#f5e9ef"), r.height() / 2);
    if (val > 0) {
        r.setWidth(qMax(r.height(), r.width() * qMin(1., val / 100)));
        box(r, val < 15 ? orange : fill, r.height() / 2);
    }
}
void Canvas::badge(R r, Str s, Color fg, Color bg, bool dot) {
    box(r, bg, r.height() / 2);
    if (dot)
        diamond({r.left() + 12, r.center().y()}, 4, fg);
    label(r.adjusted(dot ? 11 : 0, 0, 0, 0), s, 12, fg, 500, Center);
}
void Canvas::spin(Pt c, Color col) {
    p.setPen(QPen(col, 2, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawArc(R(c.x() - 6, c.y() - 6, 12, 12), -int(t / 2) % 360 * 16, 252 * 16);
}
void Canvas::toggle(R r, bool on, Act a, Str id) {
    box(r,
        on ? mix(accent, Color("#7a2245"), heat.value(id)) : mix(Color("#dfcbd4"), muted, heat.value(id)),
        r.height() / 2);
    circle({on ? r.right() - r.height() / 2 : r.left() + r.height() / 2, r.center().y()},
           r.height() / 2 - 3, panel);
    hit(r.adjusted(-5, -5, 5, 5), a, id);
}
} // namespace desk
