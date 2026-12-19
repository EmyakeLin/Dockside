#include "canvas.h"
namespace desk {
// A procedural ink landscape. Rebuild the print only when the physical canvas changes.
QPixmap Theme::landscape(QSize size, double dpr) {
    static QPixmap print;
    QSize pixels = size * dpr;
    if (print.size() == pixels && print.devicePixelRatio() == dpr)
        return print;
    QImage page(pixels, QImage::Format_RGB32);
    page.fill(0xffe7eee6);
    QPainter p(&page);
    p.scale(pixels.width() / 1000., pixels.height() / 188.);
    p.setRenderHint(QPainter::Antialiasing);
    QRandomGenerator rng(17883);
    auto u = [&]() { return rng.generateDouble(); };
    auto brush = [&](QBrush b) {
        p.setBrush(b);
        p.setPen(Qt::NoPen);
    };
    auto pen = [&](Color c, double w) {
        p.setPen(QPen(c, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
    };
    auto rect = [&](double x, double y, double w, double h, Color c) { p.fillRect(R(x, y, w, h), c); };
    QLinearGradient sky(0, 0, 0, 132);
    sky.setColorAt(0, Color("#f6d6e2"));
    sky.setColorAt(.56, Color("#ffebe2"));
    sky.setColorAt(1, Color("#fff0e6"));
    p.fillRect(R(0, 0, 1000, 188), sky);
    QRadialGradient glow(746, 56, 160);
    glow.setColorAt(0, Color("#ffd2be"));
    glow.setColorAt(1, Color(255, 223, 179, 0));
    p.fillRect(R(0, 0, 1000, 142), glow);
    QLinearGradient sun(0, 24, 0, 91);
    sun.setColorAt(0, Color("#e75373"));
    sun.setColorAt(1, Color("#ff9579"));
    brush(sun);
    p.drawEllipse(Pt(746, 56), 29, 29);
    for (int i = 0; i < 62; i++) {
        double x = 445 + 600 * u(), y = 4 + 87 * u();
        rect(x, y, 8 + u() * 116, .2 + u() * 1.4, Color(255, 246, 226, int(u() * 82)));
    }
    // Coarse and fine ridge lines combine two distinct depths of ink wash.
    auto ridge = [&](QList<Pt> nodes, Color hi, Color low, double depth, double rough, bool trees = false) {
        QPolygonF poly;
        double x0 = nodes.first().x(), x1 = nodes.last().x();
        poly << Pt(x0, depth);
        int j = 1;
        double walker = 0;
        for (double x = x0; x < x1; x += .7) {
            while (j + 1 < nodes.size() && x >= nodes[j].x())
                ++j;
            auto a = nodes[j - 1], b = nodes[j];
            double f = (x - a.x()) / (b.x() - a.x());
            walker = walker * .88 + (u() - .5) * 1.65;
            double y =
                a.y() + (b.y() - a.y()) * f + rough * (sin(x * .23) * 1.75 + sin(x * .65) * .55 + walker);
            poly << Pt(x, y);
            if (trees && u() < .48) {
                double h = (1 + u() * 8) * (1 + sin(x / 7) * .35);
                brush(hi);
                p.drawPolygon(QPolygonF{Pt(x - 1.5, y + 2), Pt(x, y - h), Pt(x + 1.4, y + 2)});
            }
        }
        poly << Pt(x1, depth);
        QLinearGradient g(0, poly.boundingRect().top(), 0, depth);
        g.setColorAt(.15, hi);
        g.setColorAt(1, low);
        brush(g);
        p.drawPolygon(poly);
        p.save();
        QPainterPath cut;
        cut.addPolygon(poly);
        p.setClipPath(cut);
        for (int i = 0; i < 460; i++) {
            auto v = poly.at(1 + rng.bounded(int(poly.size() - 2)));
            pen(Color(247, 234, 192, int(6 + u() * 21)), .6 + u() * 1.2);
            p.drawLine(v, v + Pt(-5 - u() * 12, 2 + u() * 18));
        }
        p.restore();
    };
    ridge({{305, 119},
           {415, 76},
           {449, 86},
           {513, 42},
           {546, 62},
           {570, 54},
           {603, 77},
           {638, 65},
           {650, 70},
           {683, 53},
           {712, 69},
           {725, 67},
           {751, 80},
           {790, 60},
           {820, 50},
           {871, 56},
           {950, 0},
           {1004, -5}},
          Color("#d4a9ba"), Color("#fae4df"), 126, 1);
    ridge({{325, 108},
           {443, 74},
           {495, 86},
           {543, 61},
           {571, 85},
           {595, 76},
           {633, 93},
           {695, 72},
           {730, 92},
           {764, 92},
           {811, 72},
           {859, 45},
           {892, 53},
           {938, 38},
           {1005, -3}},
          Color("#b28da5"), Color("#f6dedc"), 119, 1.2);
    ridge({{387, 115},
           {471, 87},
           {514, 94},
           {569, 71},
           {592, 89},
           {616, 94},
           {645, 107},
           {696, 100},
           {738, 109},
           {800, 85},
           {823, 88},
           {874, 55},
           {895, 56},
           {974, 3},
           {1004, 15}},
          Color("#8a657d"), Color("#ecd0d3"), 122, .85);
    ridge({{686, 122},
           {744, 114},
           {808, 100},
           {844, 81},
           {875, 84},
           {898, 69},
           {930, 63},
           {980, 32},
           {1006, 13}},
          Color("#734463"), Color("#cba4b2"), 127, 1, true);
    QLinearGradient water(0, 117, 0, 188);
    water.setColorAt(0, Color("#f7e6de"));
    water.setColorAt(.55, Color("#c9e5e4"));
    water.setColorAt(1, Color("#72bcca"));
    p.fillRect(R(0, 117, 1000, 80), water);
    for (int i = 0; i < 820; i++) {
        double x = 370 + u() * 650, y = 116 + u() * 73;
        rect(x, y, 2 + u() * 42, .18 + .62 * u(),
             i % 3 ? Color(255, 246, 226, int(35 + u() * 115)) : Color(17, 110, 104, int(6 + u() * 55)));
    }
    for (int i = 0; i < 103; i++) {
        double y = u() * 70;
        rect(736 + (u() - .5) * (32 + y * .65), 117 + y, 1 + u() * 24, .25 + u() * .9,
             Color(255, 224, 162, int(40 + u() * 145)));
    }
    ridge({{320, 130}, {490, 86}, {526, 98}, {545, 97}, {558, 106}, {597, 110}, {640, 127}, {677, 130}},
          Color("#99657d"), Color("#d6a6b1"), 132, .62, true);
    ridge({{752, 137}, {801, 132}, {842, 115}, {875, 110}, {924, 80}, {986, 49}, {1003, 56}},
          Color("#633a59"), Color("#ad758b"), 139, .86, true);
    ridge({{858, 155}, {892, 134}, {928, 124}, {965, 86}, {1002, 69}}, Color("#52213d"), Color("#894459"),
          155, 1.2, true);
    for (int i = 0; i < 160; i++) {
        double x = 805 + u() * 200;
        rect(x, 140 + u() * 40, u() * 33, .5, Color(28, 86, 76, int(u() * 90)));
    }
    auto pine = [&](double x, double y, double h, Color c) {
        p.save();
        p.translate(x, y);
        p.scale(h / 54, h / 54);
        pen(c, 1.4);
        p.drawLine(Pt(0, 1), Pt(-2, -51));
        for (int k = 1; k <= 12; k++) {
            double span = (k + 1) * .76;
            for (int side : {-1, 1}) {
                double dx = span * side * (.6 + u() * .7), dy = -51 + 3 * k;
                pen(c, 1.1);
                p.drawLine(Pt(-2 + k * .15, dy), Pt(dx, dy + 3));
                for (int v = 0; v < 14; v++) {
                    double f = u();
                    p.drawLine(Pt(-1 + f * dx, dy + 3 * f),
                               Pt(-1 + f * dx + side * (u() * 4), dy + 3 * f - 3 + u() * 5));
                }
            }
        }
        p.restore();
    };
    auto dark = Color("#411a31");
    for (int i = 0; i < 34; i++) {
        double x = 903 + 105 * u();
        pine(x, 184 - (x - 903) * .55, (14 + u() * 63) * (.48 + (x - 903) / 108), dark);
    }
    ridge({{818, 193}, {869, 179}, {893, 173}, {913, 164}, {945, 162}, {977, 125}, {1005, 109}}, dark,
          Color("#321328"), 201, .8, true);
    auto boat = [&](double x, double y, double k) {
        p.save();
        p.translate(x, y);
        p.scale(k, k);
        for (int i = 0; i < 33; i++) {
            double z = u() * 16;
            rect(-18 + u() * 31, z, 2 + u() * 11, .8, Color(34, 82, 72, int(109 - z * 5)));
        }
        pen(dark, 1.15);
        p.drawLine(Pt(0, 0), Pt(0, -57));
        p.drawLine(Pt(2, -52), Pt(27, -3));
        QPainterPath sail;
        sail.moveTo(-2, -54);
        sail.quadTo(-17, -43, -23, -12);
        sail.quadTo(-13, -15, -2, -12);
        sail.closeSubpath();
        brush(Color("#fff3e4"));
        p.drawPath(sail);
        brush(Color("#c66b74"));
        p.drawPolygon(QPolygonF{Pt(2, -44), Pt(20, -11), Pt(2, -14)});
        pen(Color("#c98b80"), .7);
        for (int i = 0; i < 5; i++)
            p.drawLine(Pt(-2, -44 + i * 7), Pt(-11 - i * 2.7, -44 + i * 7));
        brush(Color("#c72656"));
        p.drawPolygon(QPolygonF{Pt(-1, -57), Pt(-12, -56), Pt(-1, -53)});
        QPainterPath hull;
        hull.moveTo(-30, -6);
        hull.quadTo(1, 0, 31, -7);
        hull.lineTo(21, 0);
        hull.quadTo(-5, 4, -23, 0);
        hull.closeSubpath();
        brush(Color("#33172a"));
        p.drawPath(hull);
        rect(-16, -8, 10, 5, dark);
        pen(dark, .9);
        p.drawLine(Pt(-19, -7), Pt(-34, 1));
        p.restore();
    };
    boat(653, 139, .32);
    boat(710, 159, 1.03);
    for (Pt pt : QList<Pt>{{597, 35}, {622, 24}, {642, 32}, {575, 47}, {631, 42}, {661, 17}}) {
        p.save();
        p.translate(pt);
        double k = .53 + u() * .65;
        p.scale(k, k);
        pen(Color("#713755"), 1.5);
        QPainterPath wing;
        wing.moveTo(-6, -3);
        wing.quadTo(-1, -2, 0, 1);
        wing.quadTo(1, -2, 5, -3);
        p.drawPath(wing);
        p.restore();
    }
    QLinearGradient mist(0, 0, 595, 0);
    mist.setColorAt(0, Color("#f8e2eb"));
    mist.setColorAt(.53, Color("#fce6ed"));
    mist.setColorAt(.69, Color(253, 230, 237, 239));
    mist.setColorAt(.91, Color(255, 233, 235, 116));
    mist.setColorAt(1, Color(255, 227, 228, 0));
    p.fillRect(R(0, 0, 620, 188), mist);
    p.end();
    for (int y = 0; y < page.height(); y++) {
        auto row = (QRgb*)page.scanLine(y);
        for (int x = 0; x < page.width(); x++) {
            auto a = row[x];
            int k = int((u() - .5) * (6 + 13 * qBound(0., (double(x) / page.width() - .37) * 6., 1.)));
            row[x] = qRgb(qBound(0, qRed(a) + k, 255), qBound(0, qGreen(a) + k, 255),
                          qBound(0, qBlue(a) + k, 255));
        }
    }
    print = QPixmap::fromImage(page);
    print.setDevicePixelRatio(dpr);
    return print;
}

// Render the setup wizard from the same vector artwork as the desktop.
// This path runs before opening the account store or starting a CLI.
bool Theme::renderInstaller(const Str& folder) {
    QSvgRenderer logo(QString(":/icons/brand.svg"));
    if (!logo.isValid() || !QDir().mkpath(folder))
        return false;
    QImage mark(192, 192, QImage::Format_ARGB32_Premultiplied);
    mark.fill(Qt::transparent);
    QPainter stamp(&mark);
    logo.render(&stamp, QRectF(10, 10, 172, 172));
    stamp.end();

    constexpr int scale = 3;
    QImage cover(164 * scale, 314 * scale, QImage::Format_RGB32);
    QPainter p(&cover);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    p.scale(scale, scale);
    QLinearGradient sky(0, 0, 0, 144);
    sky.setColorAt(0, QColor("#fff9fb"));
    sky.setColorAt(1, QColor("#f6d6e2"));
    p.fillRect(QRectF(0, 0, 164, 314), sky);
    p.drawPixmap(-630, 126, landscape(QSize(1000, 188), scale));
    QLinearGradient haze(0, 126, 0, 144);
    haze.setColorAt(0, QColor("#f7dae5"));
    haze.setColorAt(1, QColor(246, 214, 226, 0));
    p.fillRect(QRectF(0, 126, 164, 18), haze);
    logo.render(&p, QRectF(63, 26, 38, 38));
    p.setPen(ink::accent);
    p.setFont(font(22, 600));
    p.drawText(QRectF(0, 68, 164, 32), Qt::AlignCenter, "泊 舟");
    p.setFont(font(8, 600, true));
    p.drawText(QRectF(0, 99, 164, 14), Qt::AlignCenter, "B  O  Z  H  O  U");
    p.end();
    return cover.save(folder + "/wizard.png") && mark.save(folder + "/mark.png");
}
} // namespace desk
