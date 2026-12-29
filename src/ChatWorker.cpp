#include <pybind11/pybind11.h>
#include "../include/ChatWorker.h"
#include <QDebug>

namespace py = pybind11;

ChatWorker::ChatWorker(QObject* parent) : QObject(parent) {};

void ChatWorker::startBot() {
	try {
		qDebug() << "Starting bot";

		py::gil_scoped_acquire acquire;
	
		twitchAPI = py::module_::import("twitch_api");
		bot = twitchAPI.attr("twitchBot")(getenv("TWITCH_BOT_ID"), getenv("TWITCH_BOT_SECRET"));
		py::module_ asyncio = py::module_::import("asyncio");

		bot.attr("set_listeners")(
			py::cpp_function([this](py::object msg) {MessageCallback(msg); }),
			py::cpp_function([this](py::object msg) {ModActionCallback(msg); }),
			py::cpp_function([this](py::object msg) {AutomodCallback(msg); }),
			py::cpp_function([this](py::object msg) {BitsUsedCallback(msg); }),
			py::cpp_function([this](py::object msg) {FollowOrSubCallback(msg); }),
			py::cpp_function([this](py::object msg) {RaidCallback(msg); }),
			py::cpp_function([this](py::object msg) {AdBreakCallback(msg); }),
			py::cpp_function([this](py::object msg) {FollowOrSubCallback(msg); })
		);

		auto coro = bot.attr("run")();
		asyncio.attr("run")(coro);

	}
	catch (py::error_already_set& e) {
		qDebug() << "Got an error from python! Error: " << e.what();
		return;
	}
}

void ChatWorker::stopBot() {
	try {
		qDebug() << "Waiting to acquire GIL...";
		py::gil_scoped_acquire acquire;

		qDebug() << "Stopping bot";

		py::module_ asyncio = py::module_::import("asyncio");

		auto future = asyncio.attr("run_coroutine_threadsafe")(
			bot.attr("close_bot")(), bot.attr("main_loop")
			);

		future.attr("result")(2);

	}
	catch (py::error_already_set& e) {
		qDebug() << "Got an error from python! Error: " << e.what();
		return;
	}
}

void ChatWorker::ModActionCallback(py::object& message) {
	ModActionMessage msg = ModActionMessage(message, twitchAPI);
	emit messageFetched(msg);
}

void ChatWorker::FollowOrSubCallback(py::object& message) {
	FollowOrSubMessage msg = FollowOrSubMessage(message, twitchAPI);
	emit messageFetched(msg);
}

void ChatWorker::RaidCallback(py::object& message) {
	RaidMessage msg = RaidMessage(message, twitchAPI);
	emit messageFetched(msg);
}

void ChatWorker::BitsUsedCallback(py::object& message) {
	BitsUsedMessage msg = BitsUsedMessage(message, twitchAPI);
	emit messageFetched(msg);
}

void ChatWorker::AutomodCallback(py::object& message) {
	AutomodMessage msg = AutomodMessage(message, twitchAPI);
	emit messageFetched(msg);
}

void ChatWorker::MessageCallback(py::object& message) {
	DisplayMessage msg = DisplayMessage(message, twitchAPI);
	emit messageFetched(msg);
}

void ChatWorker::AdBreakCallback(py::object& message) {
	int length = message.cast<int>();
	emit messageFetched(length);
}