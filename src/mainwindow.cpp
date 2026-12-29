#include <pybind11/embed.h>
#include "../include/mainwindow.h"
#include "../include/customMessageClasses.h"
#include "ui_mainwindow.h"
#include <qevent.h>
#include <QLabel>
#include <QTimer>
#include <QScreen>
#include <QScrollBar>
#include <QSettings>
#include <QMessageBox>
#include <QMediaFormat>
#include <QMediaPlayer>
#include <QMouseEvent>
#include <qOverload.h>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QEvent>
#include <QFile>
#include <memory>
#include <string>
#include <future>
#include <chrono>

//#define DEBUG true

#ifdef Q_OS_WIN

#include <windows.h>
#include <windowsx.h>

void MainWindow::applyClickThroughNative(bool clickThrough) {
    HWND hwnd = reinterpret_cast<HWND>(winId());
    LONG_PTR exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
    exStyle |= WS_EX_LAYERED;
    SetWindowLongPtr(hwnd, GWL_EXSTYLE, exStyle);
}

bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result) {
    MSG* msg = static_cast<MSG*>(message);

    if (msg->message == WM_NCHITTEST && !interactive) {
        POINT pt{ GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam) };
        ScreenToClient(reinterpret_cast<HWND>(winId()), &pt);

        const qreal dpr = devicePixelRatioF();
        QRect menuRect(
            qRound(menuBar()->x() * dpr),
            qRound(menuBar()->y() * dpr),
            qRound(menuBar()->width() * dpr),
            qRound(menuBar()->height() * dpr)
        );

        if (!menuRect.contains(pt.x, pt.y)) {
            *result = HTTRANSPARENT;
            return true;
        }
    }

    return QMainWindow::nativeEvent(eventType, message, result);
}

#endif

namespace py = pybind11;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

#ifndef Q_OS_WIN
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
#endif

    connect(ui->actionExit, &QAction::triggered, this, &QApplication::quit);
    connect(ui->actionPreferences, &QAction::triggered, this, [this]() {
        preferences dialog(this);


        if (dialog.exec() == QDialog::Accepted) {
            int size = dialog.getFontSize();
            
            QColor color = dialog.getTextColour();
            QColor important_color = dialog.getImportantColour();
            QColor mod_action_color = dialog.getModActionColour();
            QString color_name = dialog.getColourName();
            QString important_color_name = dialog.getImportantColourName();
            QString mod_action_color_name = dialog.getModActionColourName();
            
            bool transparent = dialog.getTransparency();
            messageLifeTime = dialog.getLifeTime();
            int rValue = dialog.getRValue();
            int gValue = dialog.getGValue();
            int bValue = dialog.getBValue();
            int aValue = dialog.getAValue();

            int importantRValue = dialog.getImportantRValue();
            int importantGValue = dialog.getImportantGValue();
            int importantBValue = dialog.getImportantBValue();
            int importantAValue = dialog.getImportantAValue();

            int modActionRValue = dialog.getModActionRValue();
            int modActionGValue = dialog.getModActionGValue();
            int modActionBValue = dialog.getModActionBValue();
            int modActionAValue = dialog.getModActionAValue();


            int audioValue = dialog.getAudioValue();
            RGBA backgroundColour(rValue, gValue, bValue, aValue);
            bool interactible = dialog.getInteractible();

            applySettingsChanges(size, color, important_color, mod_action_color, transparent, backgroundColour, audioValue, interactible);

            QSettings settings;
            settings.setValue("preferences/fontSize", QVariant::fromValue(size));
            settings.setValue("preferences/textColor", color_name);
            settings.setValue("preferences/importantColor", important_color);
            settings.setValue("preferences/modActionColor", mod_action_color);
            settings.setValue("preferences/transparentBackground", transparent);
            settings.setValue("preferences/messageLifeTime", QVariant::fromValue(messageLifeTime));
            settings.setValue("preferences/rValue", QVariant::fromValue(rValue));
            settings.setValue("preferences/gValue", QVariant::fromValue(gValue));
            settings.setValue("preferences/bValue", QVariant::fromValue(bValue));
            settings.setValue("preferences/aValue", QVariant::fromValue(aValue));
            settings.setValue("preferences/importantRValue", QVariant::fromValue(importantRValue));
            settings.setValue("preferences/importantGValue", QVariant::fromValue(importantGValue));
            settings.setValue("preferences/importantBValue", QVariant::fromValue(importantBValue));
            settings.setValue("preferences/importantAValue", QVariant::fromValue(importantAValue));
            settings.setValue("preferences/modActionRValue", QVariant::fromValue(modActionRValue));
            settings.setValue("preferences/modActionGValue", QVariant::fromValue(modActionGValue));
            settings.setValue("preferences/modActionBValue", QVariant::fromValue(modActionBValue));
            settings.setValue("preferences/modActionAValue", QVariant::fromValue(modActionAValue));
            settings.setValue("preferences/audioValue", QVariant::fromValue(audioValue));
            settings.setValue("preferences/interactible", interactible);
        }
    });

    QSettings settings;
    int size = settings.value("preferences/fontSize", QVariant::fromValue(14)).toInt();

    QColor color = settings.value("preferences/textColor", QColor(QString("White"))).toString();
    QColor importantColor = settings.value("preferences/importantColor", QColor(QString("White"))).toString();
    QColor modActionColor = settings.value("Preferences/modActionColor", QColor(QString("Red"))).toString();
    bool transparent = settings.value("preferences/transparentBackground", true).toBool();
    messageLifeTime = settings.value("preferences/messageLifeTime", QVariant::fromValue(messageLifeTime)).toInt();

    RGBA backgroundColor(
        settings.value("preferences/rValue", QVariant::fromValue(0)).toInt(), settings.value("preferences/gValue", QVariant::fromValue(0)).toInt(),
        settings.value("preferences/bValue", QVariant::fromValue(0)).toInt(), settings.value("preferences/aValue", QVariant::fromValue(80)).toInt()
    );
    
    RGBA importantBackgroundColor(
        settings.value("preferences/importantRValue", QVariant::fromValue(0)).toInt(), settings.value("preferences/importantGValue", QVariant::fromValue(0)).toInt(),
        settings.value("preferences/importantBValue", QVariant::fromValue(0)).toInt(), settings.value("preferences/importantAValue", QVariant::fromValue(0)).toInt()
    );
    
    RGBA modActionBackgroundColor(
        settings.value("preferences/modActionRValue", QVariant::fromValue(0)).toInt(), settings.value("preferences/modActionGValue", QVariant::fromValue(0)).toInt(),
        settings.value("preferences/modActionBValue", QVariant::fromValue(0)).toInt(), settings.value("preferences/modActionAValue", QVariant::fromValue(0)).toInt()
    );
    
    int audioValue = settings.value("preferences/audioValue", QVariant::fromValue(50)).toInt();
    bool interactible = settings.value("preferences/interactible", false).toBool();

    m_audioOutput = new QAudioOutput(this);
    m_notificationPlayer = new QMediaPlayer(this);
    m_notificationPlayer->setAudioOutput(m_audioOutput);
    m_notificationPlayer->setSource(QUrl("qrc:/ping/sounds/universfield-message-ping-351298.wav"));

    connect(m_notificationPlayer, &QMediaPlayer::errorOccurred, this,
        [](QMediaPlayer::Error, const QString& error) {
            qWarning() << "Audio error:" << error;
        });
    qDebug() << "Sound file found:"
        << QFile::exists(":/ping/sounds/universfield-message-ping-351298.wav");

    applySettingsChanges(size, color, importantColor, modActionColor, transparent, backgroundColor, audioValue, interactible);

    QScreen* screen = QGuiApplication::primaryScreen();
    QRect available = screen->availableGeometry();
    resize(width(), available.height());
    move(x(), available.top());

    ui->scrollArea_messages->viewport()->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    try {
        qRegisterMetaType<ModActionMessage>("ModActionMessage");
        qRegisterMetaType<FollowOrSubMessage>("FollowOrSubMessage");
        qRegisterMetaType<RaidMessage>("RaidMessage");
        qRegisterMetaType<BitsUsedMessage>("BitsUsedMessage");
        qRegisterMetaType<AutomodMessage>("AutomodMessage");
        qRegisterMetaType<DisplayMessage>("DisplayMessage");

        worker = new ChatWorker();
        worker->moveToThread(&worker_thread);

        connect(&worker_thread, &QThread::started, worker, &ChatWorker::startBot);

        connect(worker, qOverload<const ModActionMessage>(&ChatWorker::messageFetched), this, &MainWindow::handle<ModActionMessage>);
        connect(worker, qOverload<const FollowOrSubMessage>(&ChatWorker::messageFetched), this, &MainWindow::handle<FollowOrSubMessage>);
        connect(worker, qOverload<const RaidMessage>(&ChatWorker::messageFetched), this, &MainWindow::handle<RaidMessage>);
        connect(worker, qOverload<const BitsUsedMessage>(&ChatWorker::messageFetched), this, &MainWindow::handle<BitsUsedMessage>);
        connect(worker, qOverload<const AutomodMessage>(&ChatWorker::messageFetched), this, &MainWindow::handle<AutomodMessage>);
        connect(worker, qOverload<const DisplayMessage>(&ChatWorker::messageFetched), this, &MainWindow::handle<DisplayMessage>);

        worker_thread.start();
    }
    catch (const py::error_already_set& e) {
        QMessageBox::critical(this, "Startup Error", QString("Failed to connect to twitch chat: \n%1").arg(e.what()));
    }
}

void MainWindow::stopWorkerGracefully() {
    if (worker) {
        auto future = std::async(std::launch::async, [this]() {
            worker->stopBot();
        });

        if (future.wait_for(std::chrono::seconds(5)) == std::future_status::timeout) { // give it 5 seconds to shut down
            qWarning() << "requesting stop did not complete in time - proceeding with forced shutdown.";
        }
    }

    worker_thread.quit();
    if (!worker_thread.wait(5000)) {
        qDebug() << "Shutting down worker thread forcefully";
        worker_thread.terminate();
        worker_thread.wait();
    }
}

void MainWindow::shutdownAndExit() {
    stopWorkerGracefully();
    qApp->quit();
}

MainWindow::~MainWindow()
{
    stopWorkerGracefully();
    delete ui;
}

void MainWindow::renderImages(QLabel* label, const QString& html, const QStringList& urls, const QString& content) {
    auto apply = [this, label, html, urls, content]() {
        QString out = html;
        for (const QString& url : urls) {
            out.replace(
                "src='" + url + "'",
                "src='" + m_images.value(url) + "' width='20' height='20'"
            );
        }
        label->setText(out + "   " + content);
    };
    apply(); // show the text

    auto pending = std::make_shared<int>(0);
    for (const QString& url : urls) {
        if (m_images.contains(url)) continue;
        ++*pending;
        QNetworkReply* reply = m_network.get(QNetworkRequest(QUrl(url)));
        connect(reply, &QNetworkReply::finished, label, [this, reply, url, pending, apply]() {
            if (reply->error() == QNetworkReply::NoError)
                m_images.insert(url, "data:image/png;base64,"
                    + QString::fromLatin1(reply->readAll().toBase64()));
            if (--*pending == 0) apply();
            });
        connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    }
}

void MainWindow::addMessage(const QString& text, MESSAGE_TYPES type, QStringList urls, int s) {

    QString style;

    switch (type) {

    case MESSAGE_TYPES::STANDARD:
        style = QString("background: rgba(0, 0, 0, 80); padding: 8px; border-radius: 6px; margin: 2px; color: %1;").arg(current_color.name());
        break;
    case MESSAGE_TYPES::IMPORTANT:
        style = QString("background: rgba(0, 255, 0, 80); padding: 8px; border-radius: 6px; margin: 2px; color: %1;").arg(important_color.name());
        break;
    case MESSAGE_TYPES::MOD:
        style = QString("background: rgba(255, 0, 0, 80); padding: 8px; border-radius: 6px; margin: 2px; color: %1; font-weight: bold;").arg(mod_action_color.name());
        break;
    }
    auto* label = new QLabel(text, ui->layout_messages);
    label->setWordWrap(true);
    label->setMaximumWidth(420);
    label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    label->setStyleSheet(style);
    label->setFont(current_font);
    label->setAttribute(Qt::WA_TransparentForMouseEvents, interactive);
    label->setTextInteractionFlags(Qt::NoTextInteraction);

    QString html;
    for (const QString& badge : urls) {
        html += QString("<img src='%1'> ").arg(badge);
    }

    QString body = text.toHtmlEscaped();
    static const QRegularExpression emote(
        R"((https://static-cdn\.jtvnw\.net/emoticons/v2/[\w\-/]+/2/.0))"
    );

    auto matches = emote.globalMatch(body);
    while (matches.hasNext()) urls << matches.next().captured(1);
    body.replace(emote, "<img src='\\1'>");

    urls.removeDuplicates();
    label->setTextFormat(Qt::RichText);
    renderImages(label, html, urls, text);

    ui->verticalLayout_messages->insertWidget(
        ui->verticalLayout_messages->count() - 1, label
    );

    QTimer::singleShot(0, this, [this]() {
        auto* bar = ui->scrollArea_messages->verticalScrollBar();
        bar->setValue(bar->maximum());
    });

    QTimer::singleShot(s * 1000, this, [this, label]() {
        ui->verticalLayout_messages->removeWidget(label);
        label->deleteLater();
        });
}

void MainWindow::applySettingsChanges(int fontSize, QColor colour, QColor importantColour, QColor modActionColour, bool transparent, RGBA backgroundColor, int audioValue, bool interactible) {
    QFont font;
    font.setPointSize(fontSize);

    QString background = QString("background: rgba(%1 ").arg(backgroundColor.rValue) + QString(", %1,").arg(backgroundColor.gValue)
        + QString("%1, ").arg(backgroundColor.bValue) + QString("%1); ").arg(backgroundColor.aValue);

    QString colourStyle = background + QString("padding: 8px; border-radius: 6px; margin: 2px; color: %1;").arg(colour.name());

    QString oldStyle;

    current_color = colour;
    important_color = importantColour;
    mod_action_color = modActionColour;
    current_font = font;

    for (int i = 0; i < ui->verticalLayout_messages->count(); i++) {
        QWidget* widget = ui->verticalLayout_messages->itemAt(i)->widget();
        if (widget) {
            oldStyle = widget->styleSheet();

            if (oldStyle.contains("background: rgba(0, 255, 0, 80);", Qt::CaseInsensitive)) { // the message is important, change text colour but not background
                colourStyle = "background: rgba(0, 255, 0, 80);" + QString("padding: 8px; border-radius: 6px; margin: 2px; color: %1;").arg(importantColour.name());
            }
            else if (oldStyle.contains("background: rgba(255, 0, 0, 80);", Qt::CaseInsensitive)) { // mod action, don't change
                colourStyle = "background: rgba(255, 0, 0, 80);" + QString("padding: 8px; border-radius: 6px; margin: 2px; color: %1; font-weight: bold;").arg(modActionColour.name());
            }

            qDebug() << "Colour style: " << colourStyle;

            widget->setFont(font);
            widget->setStyleSheet(colourStyle);
        }
    }

    // Toggle transparent
    if (transparent) {
        centralWidget()->setStyleSheet("background: transparent;");
    }
    else {
        centralWidget()->setStyleSheet("background: rgb(30, 30, 30);");
    }

    if (interactible != interactive) {
        toggleInteractive();
    }

    m_audioOutput->setVolume(audioValue / 100.0);
}

void MainWindow::toggleInteractive() {
    setAttribute(Qt::WA_TransparentForMouseEvents, interactive);
    for (int i = 0; i < ui->verticalLayout_messages->count(); i++) {
        QWidget* widget = ui->verticalLayout_messages->itemAt(i)->widget();
        if (widget) {
            widget->setAttribute(Qt::WA_TransparentForMouseEvents, interactive);
        }
    }
#ifdef Q_OS_WIN
    applyClickThroughNative(interactive);
#endif
    interactive = !interactive;
}

void MainWindow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}
void MainWindow::mouseMoveEvent(QMouseEvent* event) {
    if (event->buttons() & Qt::LeftButton) {
        move(event->globalPosition().toPoint() - dragPosition);
        event->accept();
    }
}

void MainWindow::playNotificationSound(int audioLevel) {
    m_audioOutput->setVolume(audioLevel / 100.0);
    m_notificationPlayer->setPosition(0);
    m_notificationPlayer->play();
}

void MainWindow::onErrorOccured(QString error) {
    qWarning() << "An error occurred while getting chats from twitch: " << error;
}