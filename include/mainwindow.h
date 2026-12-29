#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "ChatWorker.h"
#include "preferences.h"
#include <QColor>
#include <QMainWindow>
#include <QQueue>
#include <QThread>
#include <qmediaplayer.h>
#include <QAudioOutput>
#include <QNetworkAccessManager>
#include <QHash>
#include <QSizeGrip>

enum MESSAGE_TYPES {
    STANDARD,
    IMPORTANT,
    MOD
};


QT_BEGIN_NAMESPACE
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

    void playNotificationSound(int audioLevel);
    void previewMessage(MESSAGE_TYPES type, int r, int g, int b, int a, QString color);

#ifdef Q_OS_WIN
    void applyClickThroughNative(bool clickThrough);
protected:
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result);
#endif


private:
    Ui::MainWindow *ui;
    QFont current_font;
    QColor current_color;
    QColor important_color;
    QColor mod_action_color;
    
    QSizeGrip* m_sizeGrip = nullptr;

    struct RGBA {
        int rValue, gValue, bValue, aValue;
        RGBA(int r, int g, int b, int a) : rValue(r), gValue(g), bValue(b), aValue(a) {};
    };

    RGBA normal_background = RGBA(0, 0, 255, 80);
    RGBA important_background = RGBA(0, 255, 0, 80);
    RGBA mod_action_background = RGBA(255, 0, 0, 80);

    QThread worker_thread;
    ChatWorker* worker = nullptr;
    QMediaPlayer* m_notificationPlayer = nullptr;
    QAudioOutput* m_audioOutput = nullptr;
    QPoint dragPosition;
    int messageLifeTime = 5;
    bool interactive = true;

    QNetworkAccessManager m_network;
    QHash<QString, QString> m_images; // url -> downloaded image
    void renderImages(QLabel* label, const QString& html, const QStringList& urls, const QString& content);


    void addMessage(const QString& text, MESSAGE_TYPES type, QStringList urls, int s, bool preview = false, int r = 0, int g = 0, int b = 0, int a = 0, QString color = QString());
    void applySettingsChanges(int fontSize, QColor colour, QColor importantColour, QColor modActionColour, bool transparent, RGBA backgroundColor, RGBA importantBackgroundColor, RGBA modActionBackgroundColor, int audioValue, bool interactible);
    void stopWorkerGracefully();

    template<class T>
    void handle(const T& msg) {
        if constexpr (std::is_same_v<T, ModActionMessage> || std::is_same_v<T, AutomodMessage>) {
            // highlight message as mod action.
        }
        else if constexpr (
            std::is_same_v<T, FollowOrSubMessage> || 
            std::is_same_v<T, BitsUsedMessage> || 
            std::is_same_v<T, RaidMessage>
        ) {
            // highlight as important action
        }
        else { // only type left is display message
            std::string all_urls = "";
            for (auto url : msg.badge_urls) {
                all_urls += url + " | ";
            }
            qDebug() << "message content: " << msg.content << " || Author: " << msg.author << " || Badge Urls: " << all_urls;
            QStringList badges;
            badges.reserve(msg.badge_urls.size());
            for (auto& badge : msg.badge_urls) badges.append(QString::fromStdString(badge));
            addMessage(QString::fromStdString(msg.author + ": " + msg.content), MESSAGE_TYPES::STANDARD, badges, messageLifeTime);
        }
    }

private slots:

    void onErrorOccured(QString error);
    void toggleInteractive();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

public slots:
    void shutdownAndExit();

};

#endif // MAINWINDOW_H
