#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
class QActionGroup;
class QMenu;
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_actionChange_Font_triggered();

    void on_actionChange_Text_Color_triggered();

    void on_actionChange_Background_Color_triggered();

    void on_actionChange_Time_Format_toggled(bool checked);

    void on_actionExit_triggered();

    void on_actionAbout_triggered();

    void on_actionTurn_off_seconds_toggled(bool checked);

    void on_actionLowercase_AM_PM_toggled(bool checked);

    void on_actionReset_settings_triggered();

    void on_actionTurn_on_date_toggled(bool checked);

    void on_actionFullscreen_toggled(bool checked);

    void on_actionAutoscale_text_toggled(bool checked);

    void on_actionAlways_on_top_toggled(bool checked);

    void on_actionSet_window_opacity_triggered();

    void on_actionFrameless_mode_toggled(bool checked);

private:
    Ui::MainWindow *ui;
    void updateTime();
    bool use24HourFormat = false;
    void loadSettings();
    bool showSeconds = true;
    bool turnLowercaseOn = false;
    QFont defaultFont;
    bool turnDateOn = false;
    bool autoScale = false;
    void fitText(const QString &sample, const QString &date);
    int dateFormatIndex = 0;
    const QStringList dateFormats = {"dddd, MMMM d", "ddd, MMM d", "M/d/yyyy", "yyyy-MM-dd"};
    QActionGroup *dateFormatGroup = nullptr;
    QMenu *dateFormatMenu = nullptr;
    void setupDateFormatMenu();
    int effectIndex = 0;
    const QStringList effectNames = {"None", "Shadow", "Glow", "Outline", "Neon", "3D", "Emboss", "Gradient"};
    QColor effectColor = QColor(128, 128, 128);
    QActionGroup *effectGroup = nullptr;
    QMenu *effectMenu = nullptr;
    QAction *effectColorAction = nullptr;
    void setupEffectMenu();
    void applyEffect();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
};
#endif // MAINWINDOW_H
