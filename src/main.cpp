#include <pybind11/embed.h>
#include "../include/mainwindow.h"
#include "../include/updateChecker.h"
#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>
#include <QProcess>
#include <filesystem>

namespace py = pybind11;

#ifdef Q_OS_WIN
    #ifdef _DEBUG
        QString findPythonHome() {
            QProcess process;
            process.start("python", QStringList() << "-c" << "import sys; print(sys.base_prefix)");
            process.waitForFinished();
            QString result = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
            std::cout << result.toStdString() << std::endl;
            return result;
        }
    #endif
#endif

int main(int argc, char *argv[])
{

    QApplication a(argc, argv);
    QApplication::setOrganizationName("spiderbyte");
    QApplication::setApplicationName("twitch-chat");

    QString appDir = QCoreApplication::applicationDirPath();


    //bool update = checkForNewVersion();
    //auto version = get_update();
    //auto current = parseTags(APP_VERSION);
    //if (version && update && current) {
    //    auto reply = QMessageBox::question(nullptr, "Update available!",
    //        QString("Version %1 is available (You have %2). Download and install now?")
    //            .arg(
    //                QString::fromStdString(std::to_string(version->version[0]) + "." + std::to_string(version->version[1]) + "." + std::to_string(version->version[2])),
    //                QString::fromStdString(std::to_string(current.value()[0]) + "." + std::to_string(current.value()[1]) + "." + std::to_string(current.value()[2]))
    //            )
    //    );

    //    if (reply == QMessageBox::Yes) {
    //        QString installer = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
    //            .filePath("twitch-chat.exe");
    //        if (updateApp(version->downloadUrl, installer)) {
    //            QProcess::startDetached(installer, {});
    //            return 0; // so the installer can overwrite the exe.
    //        }
    //        QMessageBox::warning(nullptr, "Update failed", "Could not download the update.");
    //    }
    //}

#ifdef Q_OS_MAC
QString resourcesDir = QDir(appDir).filePath("../Resources");
QString pythonRoot = QDir(resourcesDir).filePath("python");
#elif Q_OS_LINUX
QString resourcesDir = QDir(appDir).filePath("../Resources");
QString pythonRoot = QDir(resourcesDir).filePath("python");
#elif defined(Q_OS_WIN)
#ifndef _DEBUG 
QString pythonRoot = QDir(appDir).filePath("../python"); // sibling of bin/, matches your install layout
#else
QString pythonRoot = QDir(appDir).filePath("../venv");
#endif
#endif

    QString sitePackages = QDir(pythonRoot).filePath("site-packages");
    QString scriptsDir = QDir(pythonRoot).filePath("scripts");

#ifdef Q_OS_WIN
#ifndef _DEBUG
    qputenv("PYTHONHOME", pythonRoot.toUtf8().constData());
#else
    sitePackages = QDir(appDir).filePath("../../../.venv/Lib/site-packages");
    scriptsDir = QDir(appDir).filePath("../../../python");
    qputenv("PYTHONHOME", findPythonHome().toUtf8().constData());
    qDebug() << "DEBUG MODE: PATHS OVERWRITTEN";
    qDebug() << "found site packages: " << sitePackages.toStdString();
    qDebug() << "found scripts: " << scriptsDir.toStdString();
#endif
#endif
    
    QByteArray pathEnv = (sitePackages + QDir::listSeparator() + scriptsDir).toUtf8();
    qputenv("PYTHONPATH", pathEnv);
    
    // python stuff
    py::scoped_interpreter guard{};

    try {
        py::module_ sys = py::module_::import("sys");
        qDebug() << "Embedded Python version:" << QString::fromStdString(sys.attr("version").cast<std::string>());
        qDebug() << "Embedded Python executable:" << QString::fromStdString(sys.attr("executable").cast<std::string>());

        py::module_ twitch_api = py::module_::import("twitch_api");

        std::filesystem::path token_path = "twitch.json";
        if (!std::filesystem::exists(token_path)) {
            QMessageBox::StandardButton reply = QMessageBox::question(
                nullptr,
                "Connect to twitch",
                "The app needs to connect to your twitch account to read live chat.\n\n"
                "Click OK to open your browser and sign in.",
                QMessageBox::Ok | QMessageBox::Cancel,
                QMessageBox::Ok
            );

            if (reply == QMessageBox::Cancel) {
                return 0;
            }

        }
        else {

            bool is_missing_tokens = twitch_api.attr("check_for_missing_tokens")().cast<bool>(); // can only check if json exists
            if (is_missing_tokens) {
                QMessageBox::StandardButton reply = QMessageBox::question(
                    nullptr,
                    "This app needs to reconnect to your twitch.",
                    "There has been an update to the app and some scopes are missing.\n\n"
                    "Click OK to open your browser and sign in.",
                    QMessageBox::Ok | QMessageBox::Cancel,
                    QMessageBox::Ok
                );

                if (reply == QMessageBox::Cancel) {
                    return 0;
                }
            }
        }

        try {
            std::string app_id = std::getenv("TWITCH_BOT_ID");
            std::string app_secret = std::getenv("TWITCH_BOT_SECRET");
            py::object bot = twitch_api.attr("twitchBot")(app_id, app_secret);
            auto coro_obj = bot.attr("setup")();
            
            py::module_ asyncio = py::module_::import("asyncio");
            asyncio.attr("run")(coro_obj);
        }
        catch (const py::error_already_set& err) {
            QMessageBox::critical(
                nullptr, "Authentication Failed",
                QString("Could not authenticate with twitch:\n%1").arg(err.what())
            );

            return 1;
        }
    }
    catch (py::error_already_set& e) {
        qDebug() << "Got an error from python! Error: " << e.what();
        return 1;
    }

    MainWindow w;
    w.show();
    return QCoreApplication::exec();
}
