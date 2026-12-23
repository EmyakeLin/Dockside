#pragma once
#include "core/chat.h"
namespace bz {
struct Ink {
    bool duo = false, night = false;
    Str accent = "#20b4bf";
    Color paper, rail, line, ink, hint, hover, tonal, mark, markInk, solid, reverse, accentText, select,
        alert;
    void reset();
    QIcon icon(Str key, Color tint = {}, int size = 20) const;
    Str css() const;
};
inline Ink ink;
QFont face(int px, bool strong = false, bool mono = false);
class Panorama : public QWidget {
  public:
    using QWidget::QWidget;
    void paintEvent(QPaintEvent*) override;
};
class Button : public QAbstractButton {
  public:
    enum Style { Bare, Fill, Stroke, Primary, Link, Row, Hot };
    Str glyph;
    Style role = Bare;
    bool arrow = false;
    int fontSize = 14, glyphSize = 18, pad = 10;
    Button(Str icon, Str label, Str hint, Style role = Bare);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return {qMin(36, sizeHint().width()), sizeHint().height()}; }
    void paintEvent(QPaintEvent*) override;
    void enterEvent(QEnterEvent*) override;
    void leaveEvent(QEvent*) override;
    void configure(Str label, Str glyph, Str tip = {});

  private:
    QVariantAnimation tween;
    double heat = 0;
    void moveTo(double);
};
struct Composer : QPlainTextEdit {
    std::function<void()> submit;
    std::function<void(QStringList)> references;
    bool canInsertFromMimeData(const QMimeData*) const override;
    void insertFromMimeData(const QMimeData*) override;
    bool preedit = false;
    Composer();
    void inputMethodEvent(QInputMethodEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    void fit();
};
struct Body : QTextBrowser {
    Str last;
    bool mono = false;
    Body(bool fixed);
    void content(Str, bool markdown);
    void recolor();
    void resizeEvent(QResizeEvent*) override;
    void fit();
    QVariant loadResource(int, const QUrl&) override { return {}; }
};
} // namespace bz
