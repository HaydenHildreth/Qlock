#include "effectlabel.h"
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

EffectLabel::EffectLabel(QWidget *parent)
    : QLabel(parent)
{
}

void EffectLabel::setClock(const QString &time, const QString &date)
{
    m_time = time;
    m_date = date;
    updateGeometry();
    update();
}

void EffectLabel::setEffect(Effect effect)
{
    m_effect = effect;
    update();
}

void EffectLabel::setEffectColor(const QColor &color)
{
    m_effectColor = color;
    update();
}

QFont EffectLabel::dateFont() const
{
    QFont f = font();
    f.setPointSizeF(qMax(1.0, font().pointSizeF() / 3));
    return f;
}

QSize EffectLabel::sizeHint() const
{
    QFontMetricsF tfm(font());
    qreal w = tfm.horizontalAdvance(m_time);
    qreal h = tfm.height();
    if (!m_date.isEmpty()) {
        QFontMetricsF dfm(dateFont());
        w = qMax(w, dfm.horizontalAdvance(m_date));
        h += dfm.height();
    }
    int pad = qRound(font().pointSizeF() * 0.1);
    return QSize(qCeil(w) + 2 * pad, qCeil(h) + 2 * pad);
}

QSize EffectLabel::minimumSizeHint() const
{
    return sizeHint();
}

void EffectLabel::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QFont tFont = font();
    QFont dFont = dateFont();
    QFontMetricsF tfm(tFont);
    QFontMetricsF dfm(dFont);

    qreal totalH = tfm.height() + (m_date.isEmpty() ? 0 : dfm.height());
    QRectF area = contentsRect();
    qreal top = area.top() + (area.height() - totalH) / 2;
    qreal cx = area.center().x();

    QPainterPath path;
    path.addText(cx - tfm.horizontalAdvance(m_time) / 2, top + tfm.ascent(), tFont, m_time);
    if (!m_date.isEmpty()) {
        path.addText(cx - dfm.horizontalAdvance(m_date) / 2,
                     top + tfm.height() + dfm.ascent(), dFont, m_date);
    }

    const QColor textColor = palette().color(foregroundRole());
    const qreal unit = qMax(1.0, tfm.height() / 60.0);   // Scale effect with text size
    QBrush fill = textColor;

    auto stroke = [&](const QColor &color, qreal width) {
        p.strokePath(path, QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    };

    switch (m_effect) {
    case Outline:
        stroke(m_effectColor, unit * 4);
        break;

    case Neon:
        for (int i = 10; i >= 1; --i) {
            QColor c = m_effectColor;
            c.setAlpha(18);
            stroke(c, unit * i * 1.5);
        }
        stroke(m_effectColor, unit * 1.5);
        break;

    case Extrude: {
        int depth = qMax(2, qRound(unit * 5));
        for (int i = depth; i >= 1; --i) {
            p.fillPath(path.translated(i, i), m_effectColor.darker(100 + 6 * i));
        }
        break;
    }

    case Emboss: {
        qreal d = qMax(1.0, unit * 1.2);
        p.fillPath(path.translated(d, d), m_effectColor); // Dark side
        p.fillPath(path.translated(-d, -d), QColor(255, 255, 255, 200)); // Light side
        break;
    }

    case Gradient: {
        QLinearGradient g(0, top, 0, top + totalH);
        g.setColorAt(0, textColor);
        g.setColorAt(1, m_effectColor);
        fill = QBrush(g);
        break;
    }

    case None:
        break;
    }

    p.fillPath(path, fill);
}