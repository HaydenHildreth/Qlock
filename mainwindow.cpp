#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QTime>
#include <QTimer>
#include <QFontDialog>
#include <QColorDialog>
#include <QSettings>
#include <QMessageBox>
#include <QDate>
#include <QFontInfo>
#include <QLocale>
#include <QKeyEvent>
#include <QFontMetricsF>
#include <QResizeEvent>
#include <QEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>
#include <QContextMenuEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QWindow>
#include <QActionGroup>
#include <QGraphicsDropShadowEffect>
#include "effectlabel.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    // Constructor
    ui->setupUi(this);
    addAction(ui->actionFullscreen);
    ui->statusbar->hide();   // Frameless mode only
    ui->timeLabel->installEventFilter(this);
    defaultFont = ui->timeLabel->font();
    setupDateFormatMenu();
    setupEffectMenu();
    loadSettings();
    ui->timeLabel->setMinimumSize(autoScale ? QSize(1, 1) : QSize(0, 0));
    QSizePolicy::Policy policy = autoScale ? QSizePolicy::Ignored : QSizePolicy::Preferred;
    ui->timeLabel->setSizePolicy(policy, policy);
    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::updateTime);
    timer->start(1000); // 1 second
    updateTime();
}

MainWindow::~MainWindow()
{
    // Destructor
    delete ui;
}

void MainWindow::updateTime()
{
    // Function: updateTime()
    // Parameters: None
    // Purpose: Refreshes the user screen based upon which options they have enabled/disabled
    // Author: Hayden Hildreth

    // Does not allow user to enable/disable options which do not apply to them
    // eg if user is not showing date, this will not allow them to turn on the
    // short-hand date option, same for 24 hour time and upper/lower AM/PM...
    dateFormatMenu->menuAction()->setEnabled(turnDateOn);
    ui->actionLowercase_AM_PM->setEnabled(!use24HourFormat);

    QString format = use24HourFormat ? "HH:mm" : "h:mm";
    if (showSeconds) {
        format += ":ss";
    }
    if (!use24HourFormat) {
        format += turnLowercaseOn ? " ap" : " AP";
    }

    QString time = QTime::currentTime().toString(format);

    QString date;
    if (turnDateOn) {
        date = QLocale().toString(QDate::currentDate(), dateFormats[dateFormatIndex]);
    }
    if (autoScale) {
        fitText(QTime(10, 0, 0).toString(format), date);
    }

    ui->timeLabel->setClock(time, date);
}

void MainWindow::on_actionChange_Font_triggered()
{
    // Function: on_actionChange_font_triggered()
    // Parameters: None
    // Purpose: Handles when the user selects the "Change font" option under Settings section
    // Author: Hayden Hildreth

    // Change font
    bool ok;
    QFont oldFont = ui->timeLabel->font();
    QFont font = QFontDialog::getFont(&ok, oldFont, this, QString(), QFontDialog::ScalableFonts);
    if (ok) {
        ui->timeLabel->setFont(font);
        QSettings("Qlock", "Qlock").setValue("font", font.toString());

        // If they picked a different size, switch autoscale off and respect it
        if (autoScale && qAbs(font.pointSizeF() - oldFont.pointSizeF()) > 1.0) {
            ui->actionAutoscale_text->setChecked(false);
        } else {
            updateTime();
        }
    }
}


void MainWindow::on_actionChange_Text_Color_triggered()
{
    // Function: on_actionChange_Text_Color_triggered()
    // Parameters: None
    // Purpose: Handles when the user selects the "Change text color" option under Settings section
    // Author: Hayden Hildreth

    // Change font color
    QColor color = QColorDialog::getColor(Qt::black, this);
    if (color.isValid()) {
        ui->timeLabel->setStyleSheet("color: " + color.name() + ";");
        // Save user text color setting
        QSettings("Qlock", "Qlock").setValue("textColor", color.name());
    }
}


void MainWindow::on_actionChange_Background_Color_triggered()
{
    // Function: on_actionChange_Background_Color_triggered()
    // Parameters: None
    // Purpose: Handles when the user selects the "Change background color" option under Settings section
    // Author: Hayden Hildreth

    // Change background
    QColor color = QColorDialog::getColor(Qt::white, this);
    if (color.isValid()) {
        ui->centralwidget->setStyleSheet("#centralwidget { background-color: " + color.name() + "; }");
        // Save user background color setting
        QSettings("Qlock", "Qlock").setValue("bgColor", color.name());
    }
}


void MainWindow::on_actionChange_Time_Format_toggled(bool checked)
{
    // Function: on_actionChange_Time_Format_toggled()
    // Parameters: checked (boolean)
    // Purpose: Handles when the user selects the "Use 24-hour time" option under Settings section
    // Author: Hayden Hildreth

    // Switch time format
    use24HourFormat = checked;
    updateTime(); // Refresh to new format
    // Save user's time format setting
    QSettings("Qlock", "Qlock").setValue("use24HourFormat", checked);
}

void MainWindow::loadSettings()
{
    // Function: loadSettings()
    // Parameters: None
    // Purpose: Loads user settings via QSettings
    // Author: Hayden Hildreth

    QSettings settings("Qlock", "Qlock");

    // Load font settings
    if (settings.contains("font"))
    {
        QFont font;
        font.fromString(settings.value("font").toString());
        ui->timeLabel->setFont(font);
    }

    // Load font color settings
    if (settings.contains("textColor")) {
        ui->timeLabel->setStyleSheet("color: " + settings.value("textColor").toString() + ";");
    }

    // Load bg color settings
    if (settings.contains("bgColor")) {
        ui->centralwidget->setStyleSheet("#centralwidget { background-color: "
                                         + settings.value("bgColor").toString() + "; }");
    }

    // Load user settings for Time Format
    ui->actionChange_Time_Format->setChecked(settings.value("use24HourFormat", false).toBool());

    // Load if user wants seconds or not
    showSeconds = settings.value("showSeconds", true).toBool();
    ui->actionTurn_off_seconds->setChecked(settings.value("showSeconds", true).toBool());

    // Load if user wants uppercase or lowercase AM/PM
    ui->actionLowercase_AM_PM->setChecked(settings.value("turnLowercaseOn", false).toBool());

    // Load if user wants to show date or not
    ui->actionTurn_on_date->setChecked(settings.value("turnDateOn", false).toBool());

    // Load if user has fullscreen enabled or not
    ui->actionFullscreen->setChecked(settings.value("fullscreenOn", false).toBool());

    // Load user autoscale settings
    autoScale = settings.value("autoScale", false).toBool();
    ui->actionAutoscale_text->setChecked(autoScale);

    // Load users always on top setting
    ui->actionAlways_on_top->setChecked(settings.value("alwaysOnTop", false).toBool());

    // Load user's opacity settings
    setWindowOpacity(settings.value("opacity", 100).toInt() / 100.0);

    // Load user's frameless mode settings
    ui->actionFrameless_mode->setChecked(settings.value("framelessMode", false).toBool());

    // Load user's date format selection
    dateFormatIndex = qBound(0, settings.value("dateFormatIndex", 0).toInt(), int(dateFormats.size()) - 1);
    dateFormatGroup->actions().at(dateFormatIndex)->setChecked(true);

    // Load user's text effect selection
    effectIndex = qBound(0, settings.value("effectIndex", 0).toInt(), int(effectNames.size()) - 1);
    effectColor = QColor(settings.value("effectColor", "#808080").toString());
    effectGroup->actions().at(effectIndex)->setChecked(true);
    applyEffect();
}

void MainWindow::on_actionExit_triggered()
{
    // Function: on_actionExit_triggered()
    // Parameters: None
    // Purpose: Closes the program window when user uses the File > Exit button
    // Author: Hayden Hildreth

    // Close window
    this->close();
}

void MainWindow::on_actionAbout_triggered()
{
    // Function: on_actionAbout_triggered()
    // Parameters: None
    // Purpose: Displays a message about software/version no for user, using QMessageBox
    // Author: Hayden Hildreth

    QMessageBox::about(this, tr("About Qlock"),
                        tr("<h3>Qlock v0.0.3</h3>"
                        "<p>Customizable clock for any OS built with QT.</p>"));
}

void MainWindow::on_actionTurn_off_seconds_toggled(bool checked)
{
    // Function: on_actionTurn_off_seconds_toggled()
    // Parameters: checked (boolean)
    // Purpose: Adds or removes the seconds from the time based upon users selection
    // Author: Hayden Hildreth

    // Switch seconds format
    showSeconds = checked;
    updateTime(); // Refresh to new format
    // Save user's time format setting
    QSettings("Qlock", "Qlock").setValue("showSeconds", checked);
}


void MainWindow::on_actionLowercase_AM_PM_toggled(bool checked)
{
    // Function: on_actionLowercase_AM_PM_toggled()
    // Parameters: checked (boolean)
    // Purpose: Changes the case of the users AM/PM signifier
    // Author: Hayden Hildreth

    // Switch time format
    turnLowercaseOn = checked;
    updateTime(); // Refresh to new format
    // Save user's time format setting
    QSettings("Qlock", "Qlock").setValue("turnLowercaseOn", checked);
}


void MainWindow::on_actionReset_settings_triggered()
{
    // Function: on_actionReset_settings_triggered()
    // Parameters: None
    // Purpose: Resets the user's saved settings to the defaults
    // Author: Hayden Hildreth

    // Clear saved settings to restore original/default values to all settings across app
    auto answer = QMessageBox::question(this, tr("Reset to Defaults"),
                                        tr("Reset all settings?"));
    if (answer != QMessageBox::Yes) {
        return;
    }

    // Reset all options
    ui->timeLabel->setFont(defaultFont);
    ui->timeLabel->setStyleSheet("");
    ui->centralwidget->setStyleSheet("");
    ui->actionChange_Time_Format->setChecked(false);
    ui->actionTurn_off_seconds->setChecked(true); // This logic is backwards from the rest now after flipping from Turn off seconds to Show seconds
    ui->actionTurn_on_date->setChecked(false);
    ui->actionLowercase_AM_PM->setChecked(false);
    ui->actionFullscreen->setChecked(false);
    ui->actionAutoscale_text->setChecked(false);
    ui->actionAlways_on_top->setChecked(false);
    setWindowOpacity(1.0);
    ui->actionFrameless_mode->setChecked(false);
    // setLanguage(QLocale::system().name());
    dateFormatIndex = 0;
    dateFormatGroup->actions().at(0)->setChecked(true);
    updateTime();
    effectIndex = 0;
    effectColor = QColor(128, 128, 128);
    effectGroup->actions().at(0)->setChecked(true);
    applyEffect();

    QSettings("Qlock", "Qlock").clear();
}


void MainWindow::on_actionTurn_on_date_toggled(bool checked)
{
    // Function: on_actionTurn_on_date_toggled()
    // Parameters: checked (boolean)
    // Purpose: Controls if the date is displayed below the time or not
    // Author: Hayden Hildreth

    // Switch date format
    turnDateOn = checked;
    updateTime(); // Refresh to new format
    // Save user's time format setting
    QSettings("Qlock", "Qlock").setValue("turnDateOn", checked);
}


void MainWindow::on_actionFullscreen_toggled(bool checked)
{
    // Function: on_actionFullscreen_toggled()
    // Parameters: checked (boolean)
    // Purpose: Makes the program window fullscreen. F11 is the shortcut for this. F11 or Esc to exit Fullscreen mode
    // Author: Hayden Hildreth

    // Turn on fullscreen
    if (checked)
    {
        showFullScreen();
    }
    else {
        showNormal();
    }

    // Save settings to QSettings
    QSettings("Qlock", "Qlock").setValue("fullscreenOn", checked);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // Function: keyPressEvent()
    // Parameters: *event (Pointer for QKeyEvent)
    // Purpose: Listens for Esc keybind event
    // Author: Hayden Hildreth

    if (event->key() == Qt::Key_Escape && isFullScreen()) {
        ui->actionFullscreen->setChecked(false);
    } else {
        QMainWindow::keyPressEvent(event);
    }
}

void MainWindow::on_actionAutoscale_text_toggled(bool checked)
{
    // Function: on_actionAutoscale_text_toggled()
    // Parameters: checked (boolean)
    // Purpose: Controls whether the clock's text auto scales to window size or not
    // Author: Hayden Hildreth

    // Turn on autoscaling text feature
    autoScale = checked;

    // Auto: label may shrink/grow freely
    // Manual: window can't shrink past text
    QSizePolicy::Policy policy = checked ? QSizePolicy::Ignored : QSizePolicy::Preferred;
    ui->timeLabel->setSizePolicy(policy, policy);
    ui->timeLabel->setMinimumSize(checked ? QSize(1, 1) : QSize(0, 0));

    updateTime();

    QSettings settings("Qlock", "Qlock");
    settings.setValue("autoScale", checked);
    settings.setValue("font", ui->timeLabel->font().toString());
}

void MainWindow::fitText(const QString &sample, const QString &date)
{
    // Function: fitText()
    // Parameters: &sample (constant QString reference), &date (constant QString reference)
    // Purpose: Handles logic to resize the text to the screen based upon window size
    // Author: Hayden Hildreth

    QFont font = ui->timeLabel->font();
    font.setPointSizeF(100);
    QFontMetricsF fm(font);

    qreal width = fm.horizontalAdvance(sample);
    qreal height = fm.height();
    if (!date.isEmpty()) {
        width = qMax(width, fm.horizontalAdvance(date) / 3);
        height *= 1.4;
    }

    QRectF area = ui->timeLabel->contentsRect();
    qreal scale = qMin(area.width() / width, area.height() / height);

    font.setPointSizeF(qMax(8.0, 100 * scale * 0.9));
    ui->timeLabel->setFont(font);
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    // Function: eventFilter()
    // Parameters: *obj (pointer to QObject object), *event (pointer to QEvent object)
    // Purpose:
    // Author: Hayden Hildreth

    if (obj == ui->timeLabel && event->type() == QEvent::Resize && autoScale) {
        updateTime();
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::on_actionAlways_on_top_toggled(bool checked)
{
    // Function: on_actionAlways_on_top_toggled()
    // Parameters: checked (boolean)
    // Purpose:
    // Author: Hayden Hildreth

    bool wasVisible = isVisible();

    setWindowFlag(Qt::WindowStaysOnTopHint, checked);

    if (wasVisible) {
        if (isFullScreen()) {
            showFullScreen();
        } else {
            show();
        }
    }

    // Save user's setting
    QSettings("Qlock", "Qlock").setValue("alwaysOnTop", checked);
}

void MainWindow::on_actionSet_window_opacity_triggered()
{
    // Function:
    // Parameters:
    // Purpose:
    // Author: Hayden Hildreth

    // Old opacity value in case of cancel, etc...
    int oldValue = qRound(windowOpacity() * 100);

    // Dialog window
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Window Opacity"));
    QVBoxLayout *layout = new QVBoxLayout(&dialog);

    QLabel *label = new QLabel(tr("Opacity: %1%").arg(oldValue), &dialog);
    QSlider *slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(20, 100);   // Range it from 20% min to 100% max
    slider->setValue(oldValue);
    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    layout->addWidget(label);
    layout->addWidget(slider);
    layout->addWidget(buttons);

    // Update opacity live while changing slider
    connect(slider, &QSlider::valueChanged, &dialog, [this, label](int value) {
        label->setText(tr("Opacity: %1%").arg(value));
        setWindowOpacity(value / 100.0);
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        QSettings("Qlock", "Qlock").setValue("opacity", slider->value());
    } else {
        setWindowOpacity(oldValue / 100.0);   // Cancel will set back to oldValue
    }
}

void MainWindow::on_actionFrameless_mode_toggled(bool checked)
{
    // Function:
    // Parameters:
    // Purpose:
    // Author: Hayden Hildreth

    // Turn on Frameless mode
    bool wasVisible = isVisible();

    setWindowFlag(Qt::FramelessWindowHint, checked);
    ui->menubar->setVisible(!checked);
    ui->statusbar->setVisible(checked);

    if (wasVisible) {
        if (isFullScreen()) {
            showFullScreen();
        } else {
            show();
        }
    }

    QSettings("Qlock", "Qlock").setValue("framelessMode", checked);
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    // Function:
    // Parameters:
    // Purpose:
    // Author: Hayden Hildreth

    // Lets user drag the window around by clicking anywhere in it and moving cursor
    if (event->button() == Qt::LeftButton
        && windowFlags().testFlag(Qt::FramelessWindowHint)
        && !isFullScreen()) {
        windowHandle()->startSystemMove();
    }
    QMainWindow::mousePressEvent(event);
}

void MainWindow::contextMenuEvent(QContextMenuEvent *event)
{
    // Function:
    // Parameters:
    // Purpose:
    // Author: Hayden Hildreth

    // Adds right click menu for frameless mode so user can swap settings without toolbar/titlebar
    QMenu menu(this);
    menu.addMenu(ui->menuFile);
    menu.addMenu(ui->menuSettings);
    menu.addMenu(ui->menuHelp);
    menu.exec(event->globalPos());
}

void MainWindow::setupDateFormatMenu()
{
    // Function:
    // Parameters:
    // Purpose:
    // Author: Hayden Hildreth

    // Creates submenu for "Date format" section under "Settings" section
    dateFormatMenu = new QMenu(tr("Date format"), this);
    dateFormatGroup = new QActionGroup(this);

    for (int i = 0; i < dateFormats.size(); ++i) {
        // Each item shows today's date in that format as a preview
        QAction *action = dateFormatMenu->addAction(
            QLocale().toString(QDate::currentDate(), dateFormats[i]));
        action->setCheckable(true);
        action->setData(i);
        dateFormatGroup->addAction(action);
    }

    connect(dateFormatGroup, &QActionGroup::triggered, this, [this](QAction *action) {
        dateFormatIndex = action->data().toInt();
        QSettings("Qlock", "Qlock").setValue("dateFormatIndex", dateFormatIndex);
        updateTime();
    });

    ui->menuSettings->insertMenu(ui->actionFullscreen, dateFormatMenu);
}

void MainWindow::setupEffectMenu()
{
    // Function:
    // Parameters:
    // Purpose:
    // Author: Hayden Hildreth

    effectMenu = new QMenu(tr("Text effect"), this);
    effectGroup = new QActionGroup(this);   // Limit to one effect at a time

    for (int i = 0; i < effectNames.size(); ++i) {
        QAction *action = effectMenu->addAction(tr(effectNames[i].toUtf8().constData()));
        action->setCheckable(true);
        action->setData(i);
        effectGroup->addAction(action);
    }

    connect(effectGroup, &QActionGroup::triggered, this, [this](QAction *action) {
        effectIndex = action->data().toInt();
        QSettings("Qlock", "Qlock").setValue("effectIndex", effectIndex);
        applyEffect();
    });

    effectMenu->addSeparator();
    effectColorAction = effectMenu->addAction(tr("Effect color..."));
    connect(effectColorAction, &QAction::triggered, this, [this]() {
        QColor color = QColorDialog::getColor(effectColor, this);
        if (color.isValid()) {
            effectColor = color;
            QSettings("Qlock", "Qlock").setValue("effectColor", color.name());
            applyEffect();
        }
    });

    ui->menuSettings->insertMenu(ui->actionFullscreen, effectMenu);
}

void MainWindow::applyEffect()
{
    // Function:
    // Parameters:
    // Purpose:
    // Author: Hayden Hildreth

    effectColorAction->setEnabled(effectIndex != 0);

    // Shadow / Glow
    if (effectIndex == 1 || effectIndex == 2) {
        auto *effect = new QGraphicsDropShadowEffect(ui->timeLabel);
        effect->setColor(effectColor);
        if (effectIndex == 1) {
            effect->setOffset(4, 4);
            effect->setBlurRadius(8);
        } else {
            effect->setOffset(0, 0);
            effect->setBlurRadius(40);
        }
        ui->timeLabel->setGraphicsEffect(effect);
    } else {
        ui->timeLabel->setGraphicsEffect(nullptr);
    }

    // The rest are painted by EffectLabel
    EffectLabel::Effect labelEffect = EffectLabel::None;
    switch (effectIndex) {
    case 3: labelEffect = EffectLabel::Outline;  break;
    case 4: labelEffect = EffectLabel::Neon;     break;
    case 5: labelEffect = EffectLabel::Extrude;  break;
    case 6: labelEffect = EffectLabel::Emboss;   break;
    case 7: labelEffect = EffectLabel::Gradient; break;
    }
    ui->timeLabel->setEffect(labelEffect);
    ui->timeLabel->setEffectColor(effectColor);
}