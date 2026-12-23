#ifndef EFFECTLABEL_H
#define EFFECTLABEL_H
#include <QColor>
#include <QLabel>

class EffectLabel : public QLabel
{
public:
    enum Effect { None, Outline, Neon, Extrude, Emboss, Gradient };

    explicit EffectLabel(QWidget *parent = nullptr);

    void setClock(const QString &time, const QString &date);
    void setEffect(Effect effect);
    void setEffectColor(const QColor &color);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QFont dateFont() const;

    QString m_time;
    QString m_date;
    Effect m_effect = None;
    QColor m_effectColor = QColor(128, 128, 128);
};

#endif // EFFECTLABEL_H