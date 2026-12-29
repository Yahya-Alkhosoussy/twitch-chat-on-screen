#pragma once

#include <pybind11/stl.h>
#include <pybind11/embed.h>
#include <array>
#include <optional>
#include <string_view>
#include <string>

namespace py = pybind11;

enum class ModActions {
	BAN,
	TIMEOUT,
	UNBAN,
	UNTIMEOUT,
	CLEAR,
	EMOTE_ONLY,
	EMOTE_ONLY_OFF,
	FOLLOWERS_ONLY,
	FOLLOWERS_ONLY_OFF,
	UNIQUE_CHAT,
	UNIQUE_CHAT_OFF,
	SLOW,
	SLOW_OFF,
	SUBSCRIBERS_ONLY,
	SUBSCRIBERS_ONLY_OFF,
	UNRAID,
	MESSAGE_DELETE,
	UNVIP,
	VIP,
	RAID,
	ADD_BLOCKED_TERM,
	ADD_PERMITTED_TERM,
	REMOVE_BLOCKED_TERM,
	REMOVE_PERMITTED_TERM,
	ADD_MOD,
	REMOVE_MOD,
	APPROVE_UNBAN_REQUEST,
	DENY_UNBAN_REQUEST,
	WARN,
	SHARED_CHAT_BAN,
	SHARED_CHAT_TIMEOUT,
	SHARED_CHAT_UNBAN,
	SHARED_CHAT_UNTIMEOUT,
	SHARED_CHAT_DELETE_MESSAGE
};

namespace detail {
	inline constexpr std::array<std::pair<ModActions, std::string_view>, 34> ModActionNames{ {
		{ModActions::BAN, "ban"},
		{ModActions::TIMEOUT, "timeout"},
		{ModActions::UNBAN, "unban"},
		{ModActions::UNTIMEOUT, "untimeout"},
		{ModActions::CLEAR, "clear"},
		{ModActions::EMOTE_ONLY, "emoteonly"},
		{ModActions::EMOTE_ONLY_OFF, "emoteonlyoff"},
		{ModActions::FOLLOWERS_ONLY, "followers"},
		{ModActions::FOLLOWERS_ONLY_OFF, "followersoff"},
		{ModActions::UNIQUE_CHAT, "uniquechat"},
		{ModActions::UNIQUE_CHAT_OFF, "uniquechatoff"},
		{ModActions::SLOW, "slow"},
		{ModActions::SLOW_OFF, "sloweoff"},
		{ModActions::SUBSCRIBERS_ONLY, "subscribers"},
		{ModActions::SUBSCRIBERS_ONLY_OFF, "subscribersoff"},
		{ModActions::UNRAID, "unraid"},
		{ModActions::MESSAGE_DELETE, "delete"},
		{ModActions::UNVIP, "unvip"},
		{ModActions::VIP, "vip"},
		{ModActions::RAID, "raid"},
		{ModActions::ADD_BLOCKED_TERM, "add_blocked_term"},
		{ModActions::ADD_PERMITTED_TERM, "add_permitted_term"},
		{ModActions::REMOVE_BLOCKED_TERM, "remove_blocked_term"},
		{ModActions::REMOVE_PERMITTED_TERM, "remove_permitted_term"},
		{ModActions::ADD_MOD, "mod"},
		{ModActions::REMOVE_MOD, "unmod"},
		{ModActions::APPROVE_UNBAN_REQUEST, "approve_unban_request"},
		{ModActions::DENY_UNBAN_REQUEST, "deny_unban_request"},
		{ModActions::WARN, "warn"},
		{ModActions::SHARED_CHAT_BAN, "shared_chat_ban"},
		{ModActions::SHARED_CHAT_TIMEOUT, "shared_chat_timeout"},
		{ModActions::SHARED_CHAT_UNBAN, "shared_chat_unban"},
		{ModActions::SHARED_CHAT_UNTIMEOUT, "shared_chat_untimeout"},
		{ModActions::SHARED_CHAT_DELETE_MESSAGE, "shared_chat_delete"}
	} };
}

constexpr std::string_view toString(ModActions action) {
	for (auto [act, name] : detail::ModActionNames)
		if (act == action) return name;
	return {};
}

constexpr std::optional<ModActions> toModActions(std::string_view action_str) {
	for (auto [action, name] : detail::ModActionNames)
		if (name == action_str) return action;
	return std::nullopt;
}

struct GeneralActionMessage {
	std::string username;
};

struct ModActionMessage : GeneralActionMessage {
	ModActions action;
	ModActionMessage(py::object& obj, py::module_ twitchAPI) {
		auto python_class = twitchAPI.attr("ModActionMessage");
		if (!py::isinstance(obj, python_class)) {
			throw std::runtime_error(
				"Expected python object to be of type 'ModActionMessage', but got type " 
				+ py::type::of(obj).attr("__name__").cast<std::string>()
			);
		}

		username = obj.attr("username").cast<std::string>();
		py::object obj_action = obj.attr("action");
		std::string_view str_action = obj_action.attr("value").cast<std::string_view>();

		auto converted = toModActions(str_action);

		if (!converted) throw std::runtime_error("Could not find action " + std::string(str_action));

		action = converted.value();
	}
};

struct FollowOrSubMessage : GeneralActionMessage {
	std::string type; // will be "FOLLOW", "SUB", or "GIFTSUB"
	std::optional<int> gift_count;

	FollowOrSubMessage(py::object& obj, py::module_ twitchAPI) {
	
		auto python_class = twitchAPI.attr("FollowOrSubMessage");
		if (!py::isinstance(obj, python_class)) {
			throw std::runtime_error(
				"Expected python object to be of type 'FollowOrSubMessage', but got type "
				+ py::type::of(obj).attr("__name__").cast<std::string>()
			);
		}

		username = obj.attr("username").cast<std::string>();
		type = obj.attr("type").cast<std::string>();

		auto gift_type = obj.attr("gift_count");
		if (gift_type.is_none()) {
			gift_count = std::nullopt; // case where gift type was None
			return;
		}
		gift_count = gift_type.cast<int>();
	}
};

struct RaidMessage : GeneralActionMessage {
	int viewer_count;

	RaidMessage(py::object& obj, py::module_ twitchAPI) {
		auto python_class = twitchAPI.attr("RaidMessage");
		if (!py::isinstance(obj, python_class)) {
			throw std::runtime_error(
				"Expected python object to be of type 'RaidMessage', but got type "
				+ py::type::of(obj).attr("__name__").cast<std::string>()
			);
		}

		username = obj.attr("username").cast<std::string>();
		viewer_count = obj.attr("viewer_count").cast<int>();
	}
};

struct BitsUsedMessage : GeneralActionMessage {
	int count;
	std::string type; // will be "CHEER", "POWER UP", or "COMBO"
	std::optional<std::string> power_up_type; // will be Null or "MESSAGE EFFECT", "CELEBRATION", or "GIGANTIFY EMOTE"
	std::optional<std::string> power_up_emote_url; // will be null if type is not "POWER UP"

	BitsUsedMessage(py::object& obj, py::module_ twitchAPI) {
		auto python_class = twitchAPI.attr("BitsUsedMessage");
		if (!py::isinstance(obj, python_class)) {
			throw std::runtime_error(
				"Expected python object to be of type 'BitsUsedMessage', but got type "
				+ py::type::of(obj).attr("__name__").cast<std::string>()
			);
		}

		username = obj.attr("username").cast<std::string>();
		count = obj.attr("count").cast<int>();
		type = obj.attr("type").cast<std::string>();

		auto put = obj.attr("power_up_type");
		if (put.is_none()) {
			power_up_type = std::nullopt;
			power_up_emote_url = std::nullopt;
			return;
		}

		power_up_type = put.cast<std::string>();
		auto power_up_emote_url_t = obj.attr("power_up_emote_url");
		if (power_up_emote_url_t.is_none()) {
			power_up_emote_url = std::nullopt;
			return;
		}
		power_up_emote_url = power_up_emote_url_t.cast<std::string>();
	}
};

struct AutomodMessage : GeneralActionMessage {
	std::string category;
	int level;
	std::string message;

	AutomodMessage(py::object& obj, py::module_ twitchAPI) {

		auto python_class = twitchAPI.attr("AutomodMessage");
		if (!py::isinstance(obj, python_class)) {
			throw std::runtime_error(
				"Expected python object to be of type 'AutomodMessage', but got type "
				+ py::type::of(obj).attr("__name__").cast<std::string>()
			);
		}

		username = obj.attr("username").cast<std::string>();
		category = obj.attr("category").cast<std::string>();
		level = obj.attr("level").cast<int>();
		message = obj.attr("message").cast<std::string>();

	}
};

struct DisplayMessage {
	std::string content;
	std::string author;
	std::vector<std::string> badge_urls;

	DisplayMessage(py::object& obj, py::module_ twitchAPI) {
		auto python_class = twitchAPI.attr("DisplayMessage");
		if (!py::isinstance(obj, python_class)) {
			throw std::runtime_error(
				"Expected python object to be of type 'DisplayMessage', but got type "
				+ py::type::of(obj).attr("__name__").cast<std::string>()
			);
		}

		author = obj.attr("username").cast<std::string>();
		content = obj.attr("content").cast<std::string>();
		badge_urls = obj.attr("badge_urls").cast<std::vector<std::string>>();
	}
};