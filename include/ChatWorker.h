#pragma once

#include "customMessageClasses.h"
#include <QObject>
#include <optional>
#include <QThread>
#include <QTimer>

class ChatWorker : public QObject {
	Q_OBJECT

public:
	explicit ChatWorker(QObject* parent = nullptr);

public slots:
	void startBot();
	void stopBot();

signals:
	void messageFetched(ModActionMessage message);
	void messageFetched(FollowOrSubMessage message);
	void messageFetched(RaidMessage message);
	void messageFetched(BitsUsedMessage message);
	void messageFetched(AutomodMessage message);
	void messageFetched(DisplayMessage message);
	void messageFetched(int AdBreakLength);

	void errorOccurred(QString message);

private:

	void ModActionCallback(py::object& message);
	void FollowOrSubCallback(py::object& message);
	void RaidCallback(py::object& message);
	void BitsUsedCallback(py::object& message);
	void AutomodCallback(py::object& message);
	void MessageCallback(py::object& message);
	void AdBreakCallback(py::object& message);

	py::module_ twitchAPI;
	py::object bot;
};