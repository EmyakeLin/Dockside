#include "paint.h"
namespace bz {
QFont face(int px, bool strong, bool mono) {
    QFont f(mono ? "Cascadia Mono" : "Microsoft YaHei UI");
    f.setPixelSize(px);
    f.setWeight(strong ? QFont::DemiBold : QFont::Normal);
    return f;
}
static Color mix(Color a, Color b, double x) {
    return Color::fromRgbF(a.redF() * (1 - x) + b.redF() * x, a.greenF() * (1 - x) + b.greenF() * x,
                           a.blueF() * (1 - x) + b.blueF() * x);
}
void Ink::reset() {
    paper = night ? (duo ? "#19161b" : "#18191a") : "#ffffff";
    rail = night ? (duo ? "#211b22" : "#111213") : (duo ? "#fff5f8" : "#f6f6f6");
    ink = night ? "#f6f6f6" : (duo ? "#281521" : "#17181a");
    hint = night ? "#b3b1b7" : (duo ? "#775f6b" : "#68696c");
    mark = duo ? Color("#42dad6") : Color(accent);
    if (!mark.isValid())
        mark = Color("#20b4bf");
    solid = duo ? Color(night ? "#ff81aa" : "#f65990") : ink;
    reverse = duo ? Color("#26121b") : paper;
    markInk = duo ? Color(night ? "#ff82af" : "#de346e") : mark;
    accentText = night ? mark.lighter(125) : mark.darker(173);
    line = mix(paper, ink, night ? .155 : .11);
    hover = mix(paper, ink, night ? .108 : .065);
    tonal = mix(paper, ink, night ? .06 : .036);
    select = mix(paper, mark, night ? .20 : .17);
    alert = night ? "#ff9c92" : "#b83334";
}
QIcon Ink::icon(Str key, Color color, int size) const {
    if (key.isEmpty())
        return {};
    if (!color.isValid())
        color = ink;
    Str id = key + color.name() + Str::number(size) + mark.name() + solid.name() + paper.name();
    QPixmap pm;
    if (QPixmapCache::find(id, &pm))
        return QIcon(pm);
    static const QHash<Str, Str> paths = {
        {"panel", "M5 3H19Q21 3 21 5V19Q21 21 19 21H5Q3 21 3 19V5Q3 3 5 3ZM9 3V21"},
        {"send", "M12 20V4M4.5 11.5L12 4L19.5 11.5"},
        {"sun", "M17 12a5 5 0 1 1-10 0 5 5 0 1 1 10 0M12 2V4M12 20V22M2 12H4M20 12H22M5 5L6.4 6.4M17.6 "
                "17.6L19 19M5 19L6.4 17.6M17.6 6.4L19 5"},
        {"moon", "M20.8 14.5A9 9 0 0 1 9.5 3.2 9 9 0 1 0 20.8 14.5Z"},
        {"palette", "M21 12a9 9 0 1 0-9 9c4 0-1-6 4-6h2q3 0 3-3M7 10v.8M11 7v.8M16 9v.8"},
        {"bubble", "M6 18H5Q3 18 3 16V6Q3 4 5 4H19Q21 4 21 6V16Q21 18 19 18H11L6 21V18Z"},
        {"more", "M5 12h.5M12 12h.5M19 12h.5"},
        {"square", "M6 6H18V18H6Z"},
        {"clip",
         "M20 11l-8.2 8.2a5.4 5.4 0 0 1-7.6-7.6l9-9a3.7 3.7 0 0 1 5.2 5.2l-9.1 9.1a2 2 0 0 1-2.8-2.8l8-8"}};
    QByteArray data;
    if (paths.contains(key))
        data = ("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\"><path fill=\"none\" "
                "stroke=\"#112233\" stroke-width=\"1.8\" stroke-linecap=\"round\" "
                "stroke-linejoin=\"round\" d=\"" +
                paths[key] + "\"/></svg>")
                   .toUtf8();
    else {
        QFile f(":/icons/" + key + ".svg");
        f.open(QIODevice::ReadOnly);
        data = f.readAll();
    }
    data.replace("#112233", color.name().toLatin1())
        .replace("#3b1828", solid.name().toLatin1())
        .replace("#7a2245", solid.name().toLatin1())
        .replace("#5ec3d4", mark.name().toLatin1());
    if (key == "codex")
        data.replace("stroke=\"white\"", "stroke=\"" + reverse.name().toLatin1() + "\"");
    if (key == "agy")
        data.replace("url(#a)", accentText.name().toLatin1()).replace("#ffffff", select.name().toLatin1());
    QSvgRenderer svg(data);
    pm = QPixmap(size * 2, size * 2);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(2);
    QPainter p(&pm);
    svg.render(&p, QRectF(0, 0, size, size));
    p.end();
    QPixmapCache::insert(id, pm);
    return QIcon(pm);
}
Str Ink::css() const {
    return Str(R"(
    QWidget{color:%1;selection-background-color:%3;selection-color:%1}
    QWidget#root, QWidget#page, QMenu, QDialog {background:%2}
    QFrame#rail{background:%4;border-right:1px solid %5}
    QFrame#compose{background:%2;border:1px solid %6;border-radius:20px}
    QFrame#compose[focus="true"]{border:1px solid %7}
    QFrame#ask{background:%9;border:1px solid %5;border-radius:12px}
    QFrame#user{background:%3;border-radius:15px}
    QFrame#code{background:%9;border-radius:10px}
    QLabel#hint{color:%8}
    QLineEdit {background:%2;border:1px solid %5;border-radius:9px;padding:6px 9px}
    QLineEdit:focus{border-color:%7}
    QPlainTextEdit, QTextBrowser, QScrollArea, QScrollArea > QWidget > QWidget {background:transparent;border:0}
    QPlainTextEdit {padding:0}
    QMenu {padding:5px;border:1px solid %5;border-radius:10px}
    QMenu::item{padding:8px 22px 8px 12px;border-radius:6px}
    QMenu::item:selected{background:%3}
    QMenu::item:disabled{color:%8}
    QMenu::separator{height:1px;background:%5;margin:5px}
    QToolTip{color:%1;background:%2;border:1px solid %5;padding:4px}
    QScrollBar:vertical {width:9px;background:transparent;margin:1px}
    QScrollBar::handle:vertical{background:%6;min-height:28px;border-radius:3px;margin:1px}
    QScrollBar::handle:hover{background:%8}
    QScrollBar::add-line,QScrollBar::sub-line{height:0;width:0}
    QScrollBar::add-page,QScrollBar::sub-page{background:transparent}
    )")
        .arg(ink.name(), paper.name(), select.name(), rail.name(), line.name(), mix(paper, ink, .23).name(),
             mark.name(), hint.name(), tonal.name());
}
Button::Button(Str g, Str label, Str tip, Style style) : role(style) {
    configure(label, g, tip);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    tween.setDuration(110);
    tween.setEasingCurve(QEasingCurve::OutCubic);
    connect(&tween, &QVariantAnimation::valueChanged, this, [this](QVariant v) {
        heat = v.toDouble();
        update();
    });
}
void Button::configure(Str label, Str icon, Str tip) {
    if (text() == label && glyph == icon && toolTip() == tip)
        return;
    glyph = icon;
    setToolTip(tip);
    setText(label);
    setAccessibleName(label.isEmpty() ? tip : label);
    updateGeometry();
    update();
}
void Button::moveTo(double to) {
    tween.stop();
    tween.setStartValue(heat);
    tween.setEndValue(to);
    tween.start();
}
void Button::enterEvent(QEnterEvent* e) {
    moveTo(1);
    QAbstractButton::enterEvent(e);
}
void Button::leaveEvent(QEvent* e) {
    moveTo(0);
    QAbstractButton::leaveEvent(e);
}
QSize Button::sizeHint() const {
    int w = 2 * pad + (glyph.isEmpty() ? 0 : glyphSize) +
            (text().isEmpty() ? 0
                              : QFontMetrics(face(fontSize, role == Primary)).horizontalAdvance(text()) +
                                    (glyph.isEmpty() ? 0 : 7)) +
            (arrow ? 20 : 0);
    return {w, role == Row || role == Primary ? 39 : 34};
}
void Button::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    bool primary = role == Primary, hot = role == Hot;
    Color bg = primary                      ? ink.solid
               : hot                        ? ink.mark
               : role == Fill               ? ink.tonal
               : role == Row && isChecked() ? ink.select
                                            : Color(Qt::transparent);
    Color fg = primary ? ink.reverse : hot ? Color("#111417") : role == Link ? ink.hint : ink.ink;
    if (!isEnabled()) {
        p.setOpacity(.45);
    } else if (heat > 0 || isDown()) {
        auto t = isDown() ? .95 : heat;
        if (!bg.alpha()) {
            bg = ink.ink;
            bg.setAlphaF(t * (isDown() ? .16 : .08));
        } else
            bg = mix(bg, fg, t * (isDown() ? .16 : .085));
    }
    double r = hot ? height() / 2. - 1 : role == Primary ? 11 : 8;
    p.setBrush(bg);
    p.setPen(hasFocus() && focusPolicy() != Qt::NoFocus ? QPen(ink.mark, 1.5)
             : role == Stroke                           ? QPen(ink.line)
                                                        : QPen(Qt::NoPen));
    p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), r, r);
    int x = pad;
    if (text().isEmpty())
        x = (width() - glyphSize) / 2;
    else if (primary || role == Stroke)
        x = qMax(pad, (width() - sizeHint().width()) / 2 + pad);
    if (!glyph.isEmpty()) {
        ink.icon(glyph, fg, glyphSize)
            .paint(&p, QRect(x, (height() - glyphSize) / 2, glyphSize, glyphSize));
        x += glyphSize + 7;
    }
    if (!text().isEmpty()) {
        int right = width() - pad - (arrow ? 18 : 0);
        p.setPen(fg);
        p.setFont(face(fontSize, primary || isChecked()));
        p.drawText(QRect(x, 0, right - x, height()), Qt::AlignVCenter | Qt::AlignLeft,
                   p.fontMetrics().elidedText(text(), Qt::ElideRight, qMax(4, right - x)));
        if (arrow)
            ink.icon("down", fg, 14).paint(&p, QRect(width() - pad - 12, height() / 2 - 7, 14, 14));
    }
}
Composer::Composer() {
    setFont(face(16));
    setTabChangesFocus(true);
    setFrameStyle(0);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    document()->setDocumentMargin(1);
    connect(this, &QPlainTextEdit::textChanged, this, [this] { fit(); });
}
void Composer::inputMethodEvent(QInputMethodEvent* e) {
    preedit = !e->preeditString().isEmpty();
    QPlainTextEdit::inputMethodEvent(e);
}
bool Composer::canInsertFromMimeData(const QMimeData* v) const {
    return v->hasUrls() || QPlainTextEdit::canInsertFromMimeData(v);
}
void Composer::insertFromMimeData(const QMimeData* v) {
    QStringList files;
    for (auto& u : v->urls())
        if (u.isLocalFile())
            files << u.toLocalFile();
    if (!files.isEmpty() && references) {
        references(files);
        return;
    }
    QPlainTextEdit::insertFromMimeData(v);
}
void Composer::keyPressEvent(QKeyEvent* e) {
    if (!preedit && (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) &&
        !e->modifiers().testFlag(Qt::ShiftModifier)) {
        if (submit)
            submit();
        e->accept();
        return;
    }
    QPlainTextEdit::keyPressEvent(e);
}
void Composer::fit() {
    int count = document()->lineCount();
    int h = qBound(52, count * fontMetrics().lineSpacing() + 9, 162);
    if (height() != h)
        setFixedHeight(h);
}
void Composer::resizeEvent(QResizeEvent* e) {
    QPlainTextEdit::resizeEvent(e);
    fit();
}
Body::Body(bool fixed) : mono(fixed) {
    setOpenExternalLinks(false);
    setOpenLinks(false);
    setFrameStyle(0);
    setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    setFont(face(mono ? 13 : 15, false, mono));
    document()->setDocumentMargin(0);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    viewport()->setAutoFillBackground(false);
}
void Body::content(Str s, bool md) {
    if (last == s)
        return;
    last = s;
    if (md)
        document()->setMarkdown(s, QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub) |
                                       QTextDocument::MarkdownNoHTML);
    else
        setPlainText(s);
    if (mono)
        recolor();
    if (!mono) {
        QTextCursor c(document());
        c.select(QTextCursor::Document);
        QTextBlockFormat fmt;
        fmt.setLineHeight(145, QTextBlockFormat::ProportionalHeight);
        fmt.setNonBreakableLines(false);
        c.mergeBlockFormat(fmt);
    }
    fit();
}
void Body::recolor() {
    QList<QTextEdit::ExtraSelection> style;
    for (auto b = document()->begin(); b.isValid(); b = b.next()) {
        Str t = b.text();
        if (t.isEmpty() || (!t.startsWith('+') && !t.startsWith('-')))
            continue;
        auto tone = t.startsWith('+') ? ink.accentText : ink.alert;
        QTextEdit::ExtraSelection sel;
        sel.cursor = QTextCursor(b);
        sel.cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        sel.format.setForeground(tone);
        sel.format.setBackground(mix(ink.tonal, tone, .09));
        sel.format.setProperty(QTextFormat::FullWidthSelection, true);
        style << sel;
    }
    setExtraSelections(style);
}
void Body::resizeEvent(QResizeEvent* e) {
    QTextBrowser::resizeEvent(e);
    fit();
}
void Body::fit() {
    if (width() <= 12)
        return;
    document()->setTextWidth(viewport()->width());
    int h = qMax(22, int(std::ceil(document()->size().height())) + 3);
    if (height() != h)
        setFixedHeight(h);
}

void Panorama::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setWindow(0, 0, 840, 168);
    Color paper = ink.paper, black = ink.ink, wave = ink.mark;
    Color ridge = ink.duo ? ink.markInk : black;
    auto fill = [&](Color c) {
        p.setPen(Qt::NoPen);
        p.setBrush(c);
    };
    auto line = [&](Color c, double w = 1.) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(c, w, Qt::SolidLine, Qt::RoundCap));
    };
    auto path = [&](std::initializer_list<QPointF> pts, Color c) {
        fill(c);
        QPolygonF q(pts);
        p.drawPolygon(q);
    };
    QRandomGenerator dice(17883);
    auto u = [&] { return dice.generateDouble(); };
    fill(ink.duo ? ink.markInk : wave);
    p.drawEllipse(QPointF(543, 62), 34, 34);
    // A cut-paper shore. Keep the scene within the blank state, away from the transcript.
    auto mountain = [&](QList<Pt> peaks, Color c, double amp) {
        QPolygonF q;
        q << Pt(peaks.front().x(), 122);
        for (int i = 0; i < peaks.size() - 1; i++) {
            auto a = peaks[i], b = peaks[i + 1];
            for (double x = a.x(); x < b.x(); x += 2.2) {
                double t = (x - a.x()) / (b.x() - a.x());
                q << Pt(x, (1 - t) * a.y() + t * b.y() + amp * (u() - .5));
            }
        }
        q << Pt(peaks.last().x(), 122);
        fill(c);
        p.drawPolygon(q);
    };
    mountain({{78, 121},
              {146, 99},
              {190, 108},
              {289, 60},
              {347, 93},
              {408, 83},
              {448, 95},
              {494, 80},
              {521, 92},
              {567, 75},
              {621, 98},
              {710, 122}},
             mix(paper, ink.duo ? wave : black, .135), 2.5);
    mountain({{43, 122}, {155, 85}, {198, 97}, {237, 79}, {314, 108}, {348, 100}, {405, 113}, {434, 121}},
             mix(paper, ink.duo ? wave : black, .34), 2.2);
    mountain({{375, 122}, {498, 108}, {556, 94}, {605, 59}, {644, 86}, {707, 104}, {774, 122}},
             mix(paper, ridge, ink.duo ? .57 : .28), 2.);
    mountain({{414, 122}, {553, 112}, {601, 88}, {630, 94}, {697, 62}, {710, 79}, {759, 101}, {819, 122}},
             mix(paper, ink.duo ? wave : black, .59), 2);
    auto trees = [&](double x, double start, double end, double rise, Color c) {
        for (; x < end; x += 1.6 + u() * 3.3) {
            double y = 122 - (x - start) / (end - start) * rise;
            double h = (.3 + u()) * (7 + 9 * (x - start) / (end - start));
            path({{x - h * .18, y + 1}, {x, y - h}, {x + h * .18, y + 1}}, c);
        }
    };
    Color shore = mix(paper, black, .92);
    trees(521, 521, 662, 25, shore);
    path({{504, 122}, {663, 96}, {679, 105}, {735, 122}}, shore);
    path({{54, 122}, {129, 98}, {184, 111}, {251, 122}}, shore);
    for (int i = 0; i < 15; i++) {
        double x = 103 + u() * 68, h = 5 + u() * 22, y = 99 + std::abs(x - 129) * .39;
        path({{x - h * .15, y + 1}, {x, y - h}, {x + h * .15, y + 1}}, shore);
    }
    path({{33, 122}, {810, 122}, {616, 130}, {541, 133}, {556, 137}, {308, 138}, {239, 131}},
         mix(paper, wave, .60));
    for (int i = 0; i < 120; i++) {
        double y = 122 + 27 * u(), w = (26 + u() * 270) * (1 - (y - 122) / 36), x = 410 + w * (2 * u() - 1);
        line(i % 3 ? paper : mix(paper, wave, .74), .5 + u() * 1.3);
        p.drawLine(Pt(x, y), Pt(x + 3 + u() * 34, y));
    }
    path({{328, 130}, {348, 117}, {372, 65}, {370, 127}}, black);
    path({{334, 127}, {367, 90}, {365, 124}}, paper);
    path({{375, 81}, {402, 122}, {374, 121}}, ink.duo ? ink.markInk : black);
    path({{325, 127}, {394, 124}, {408, 125}, {395, 131}, {340, 134}}, black);
    line(black, 1.4);
    p.drawLine(Pt(372, 65), Pt(372, 128));
    for (auto a : {Pt(414, 52), Pt(441, 43), Pt(462, 51), Pt(478, 35), Pt(220, 60)}) {
        double k = 4 + u() * 4;
        line(black, 1.2);
        QPainterPath bird(a - Pt(k, k * .45));
        bird.quadTo(a - Pt(2, 3), a);
        bird.quadTo(a + Pt(1, -3), a + Pt(k, -k * .55));
        p.drawPath(bird);
    }
}
} // namespace bz
