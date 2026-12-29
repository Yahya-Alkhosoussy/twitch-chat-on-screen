import asyncio
import json
from abc import ABCMeta
from collections.abc import Callable
from dataclasses import dataclass
from enum import StrEnum
from math import e
from pathlib import Path
from typing import Any, Awaitable, Literal, NamedTuple
from typing_extensions import runtime

from twitchAPI.chat import Chat, ChatMessage, ChatUser, EventData
from twitchAPI.eventsub.websocket import EventSubWebsocket
from twitchAPI.helper import first
from twitchAPI.oauth import (
    UserAuthenticationStorageHelper,
    refresh_access_token,
    validate_token,
)
from twitchAPI.object.eventsub import (
    AutomodMessageHoldEvent,
    ChannelAdBreakBeginEvent,
    ChannelBitsUseEvent,
    ChannelFollowEvent,
    ChannelModerateEvent,
    ChannelRaidEvent,
    ChannelSubscribeEvent,
    ChannelSubscriptionGiftEvent,
)
from twitchAPI.twitch import Twitch
from twitchAPI.type import (
    AuthScope,
    ChatEvent,
    InvalidRefreshTokenException,
    UnauthorizedException,
)


class Listeners(NamedTuple):
    messageListener: Callable  # covers on_message
    modActionListener: Callable  # covers bans, unbans, unban requests and warnings
    automodActionListener: Callable
    bitsListener: Callable
    subListener: Callable  # covers gifted and non-gifted subs
    raidListener: Callable
    adBreakListener: Callable
    followListener: Callable


@dataclass()
class DisplayMessage:
    content: str
    username: str
    badge_urls: list[str]


class ModActions(StrEnum):
    BAN = "ban"
    TIMEOUT = "timeout"
    UNBAN = "unban"
    UNTIMEOUT = "untimeout"
    CLEAR = "clear"
    EMOTE_ONLY = "emoteonly"
    EMOTE_ONLY_OFF = "emoteonlyoff"
    FOLLOWERS_ONLY = "followers"
    FOLLOWERS_ONLY_OFF = "followersoff"
    UNIQUE_CHAT = "uniquechat"
    UNIQUE_CHAT_OFF = "uniquechatoff"
    SLOW = "slow"
    SLOW_OFF = "slowoff"
    SUBSCRIBERS_ONLY = "subscribers"
    SUBSCRIBERS_ONLY_OFF = "subscribersoff"
    UNRAID = "unraid"
    MESSAGE_DELETE = "delete"
    UNVIP = "unvip"
    VIP = "vip"
    RAID = "raid"
    ADD_BLOCKED_TERM = "add_blocked_term"
    ADD_PERMITTED_TERM = "add_permitted_term"
    REMOVE_BLOCKED_TERM = "remove_blocked_term"
    REMOVE_PERMITTED_TERM = "remove_permitted_term"
    ADD_MOD = "mod"
    REMOVE_MOD = "unmod"
    APPROVE_UNBAN_REQUEST = "approve_unban_request"
    DENY_UNBAN_REQUEST = "deny_unban_request"
    WARN = "warn"
    SHARED_CHAT_BAN = "shared_chat_ban"
    SHARED_CHAT_TIMEOUT = "shared_chat_timeout"
    SHARED_CHAT_UNBAN = "shared_chat_unban"
    SHARED_CHAT_UNTIMEOUT = "shared_chat_untimeout"
    SHARED_CHAT_DELETE_MESSAGE = "shared_chat_delete"


@dataclass()
class GeneralActionMessage(metaclass=ABCMeta):
    username: str


@dataclass()
class ModActionMessage(GeneralActionMessage):
    action: ModActions


@dataclass()
class FollowOrSubMessage(GeneralActionMessage):
    type: Literal["FOLLOW", "SUB", "GIFTSUB"]
    gift_count: int | None = None
    "It is None if type is FOLLOW or SUB"


@dataclass()
class RaidMessage(GeneralActionMessage):
    viewer_count: int


@dataclass()
class BitsUsedMessage(GeneralActionMessage):
    count: int
    type: Literal["CHEER", "POWER UP", "COMBO"] = "CHEER"

    power_up_type: Literal["MESSAGE EFFECT", "CELEBRATION", "GIGANTIFY EMOTE"] | None = None
    "This is None if the type isn't POWER_UP"

    power_up_emote_url: str | None = None
    "This is None if the type isn't POWER_UP or if there were no emotes"


@dataclass()
class AutomodMessage(GeneralActionMessage):
    category: str
    level: int
    message: str


class twitchBot:
    def __init__(self, app_id: str, app_secret: str):
        self.app_id = app_id
        self.app_secret = app_secret
        self.scopes = [
            AuthScope.MODERATOR_MANAGE_AUTOMOD,
            AuthScope.BITS_READ,
            AuthScope.CHANNEL_MODERATE,
            AuthScope.MODERATOR_READ_WARNINGS,
            AuthScope.MODERATOR_READ_FOLLOWERS,
            AuthScope.CHANNEL_READ_SUBSCRIPTIONS,
            AuthScope.CHANNEL_READ_ADS,
            AuthScope.MODERATOR_READ_BLOCKED_TERMS,
            AuthScope.MODERATOR_READ_CHAT_SETTINGS,
            AuthScope.MODERATOR_READ_UNBAN_REQUESTS,
            AuthScope.MODERATOR_READ_BANNED_USERS,
            AuthScope.MODERATOR_READ_CHAT_MESSAGES,
            AuthScope.MODERATOR_READ_MODERATORS,
            AuthScope.MODERATOR_READ_VIPS,
            AuthScope.CHAT_READ,
        ]

        self.badge_urls: dict[tuple[str, str], str] = {}
        self.animated_emotes: set[str] = set()
        self.emote_ids: dict[str, str] = {}
        self.eventsub: EventSubWebsocket | None = None
        self.twitch: Twitch | None = None
        self.chat: Chat | None = None
        self.user_id: str | None = None
        self.username: str | None = None
        self.messageListener: Callable | None = None  # covers on_message
        self.modActionListener: Callable | None  # covers bans, unbans, unban requests and warnings
        self.automodActionListener: Callable | None = None
        self.bitsListener: Callable | None = None
        self.subListener: Callable | None = None  # covers gifted and non-gifted subs
        self.raidListener: Callable | None = None
        self.adBreakListener: Callable | None = None
        self.followListener: Callable | None

        self.stopEvent = asyncio.Event()

    async def setup(self):
        self.twitch = await Twitch(self.app_id, self.app_secret)
        twitch_helper = UserAuthenticationStorageHelper(self.twitch, self.scopes, Path("twitch.json"))
        await twitch_helper.bind()

        user = await first(self.twitch.get_users())
        if user is None:
            raise ValueError("Could not find registered user.")
        self.user_id = user.id
        self.username = user.login

        if not self.twitch.get_user_auth_token():
            raise RuntimeError(f"Twitch instance still has no user token after bind(). Type {type(self.twitch)}.")

        self.eventsub = EventSubWebsocket(self.twitch)
        self.eventsub.start()

        self.chat = await Chat(self.twitch)

    async def on_message(self, message: ChatMessage, message_listener: Callable):
        text = message.text

        for emote_id, positions in (message.emotes or {}).items():
            for pos in positions:
                name = message.text[int(pos["start_position"]) : int(pos["end_position"]) + 1]
                url = self.get_emote_url(emote_id)
                text = text.replace(name, url)

        url_for_badges: list[str] = [
            url for set_id, version in (message.user.badges or {}).items() if (url := self.badge_urls.get((set_id, version)))
        ]
        message_listener(DisplayMessage(text, message.user.display_name, url_for_badges))

    async def on_ready(self, ready_event: EventData):
        if self.username is None:
            raise LookupError("I could not find the person's Username.")
        print("Bot is ready, joining channels")
        await ready_event.chat.join_room(self.username)
        print("Bot has joined the channels")

    async def on_automod_msg_hold(self, msg: AutomodMessageHoldEvent, automod_listener: Callable):
        automod_listener(AutomodMessage(msg.event.user_name, msg.event.category, msg.event.level, msg.event.message.text))
        return

    async def on_channel_bits_used(self, bits: ChannelBitsUseEvent, bits_used_listener: Callable):

        msg = BitsUsedMessage(bits.event.user_name, bits.event.bits)

        match bits.event.type:
            case "cheer":
                msg.type = "CHEER"
            case "power_up":
                msg.type = "POWER UP"
            case _:
                msg.type = "COMBO"

        event = bits.event

        if msg.type == "POWER UP" and event.power_up:
            match event.power_up.type:
                case "message_effect":
                    msg.power_up_type = "MESSAGE EFFECT"
                case "celebration":
                    msg.power_up_type = "CELEBRATION"
                case _:
                    msg.power_up_type = "GIGANTIFY EMOTE"

            if event.power_up.emote:
                msg.power_up_emote_url = self.get_emote_url(
                    event.power_up.emote.id, event.power_up.emote.id in self.animated_emotes
                )

        bits_used_listener(msg)
        return

    async def on_follow(self, follow: ChannelFollowEvent, follow_listener: Callable):
        follow_listener(FollowOrSubMessage(follow.event.user_name, "FOLLOW"))
        return

    async def on_raid(self, raid: ChannelRaidEvent, raid_listener: Callable):
        raid_listener(RaidMessage(raid.event.from_broadcaster_user_name, raid.event.viewers))
        return

    async def on_channel_sub(self, sub: ChannelSubscribeEvent, sub_listener: Callable):
        sub_listener(FollowOrSubMessage(sub.event.user_name, "SUB"))
        return

    async def on_channel_gift_sub(self, gift_sub: ChannelSubscriptionGiftEvent, sub_listener: Callable):
        gifter = gift_sub.event.user_name if not gift_sub.event.is_anonymous and gift_sub.event.user_name else "Anonymous"
        count = gift_sub.event.cumulative_total
        sub_listener(FollowOrSubMessage(gifter, "GIFTSUB", count))
        return

    async def on_ad_break(self, ad_break: ChannelAdBreakBeginEvent, ad_break_listener: Callable):
        length = ad_break.event.duration_seconds
        ad_break_listener(length)
        return

    async def on_moderation_action(self, action: ChannelModerateEvent, mod_action_listener: Callable):
        mod_action = ModActions(action.event.action)
        message = ModActionMessage(action=mod_action, username=action.event.moderator_user_name)
        mod_action_listener(message)
        return

    async def _cleanup(self):
        if self.eventsub:
            try:
                await self.eventsub.stop()
            except RuntimeError as e:
                print(f"Eventsub stop: {e}", flush=True)
        if self.chat:
            try:
                self.chat.stop()
            except RuntimeError as e:
                print(f"Chat stop: {e}", flush=True)
        if self.twitch:
            await self.twitch.close()

    async def close_bot(self):
        self.stopEvent.set()

    def get_listeners(self) -> Listeners:
        if not (
            self.messageListener
            and self.modActionListener
            and self.automodActionListener
            and self.bitsListener
            and self.subListener
            and self.raidListener
            and self.adBreakListener
            and self.followListener
        ):
            raise RuntimeError("Listeners are not set!!")
        return Listeners(
            self.messageListener,
            self.modActionListener,
            self.automodActionListener,
            self.bitsListener,
            self.subListener,
            self.raidListener,
            self.adBreakListener,
            self.followListener,
        )

    def set_listeners(
        self,
        messageListener: Callable,
        modActionListener: Callable,
        automodActionListener: Callable,
        bitsListener: Callable,
        subListener: Callable,
        raidListener: Callable,
        adBreakListener: Callable,
        followListener: Callable,
    ):
        self.messageListener = messageListener
        self.modActionListener = modActionListener
        self.automodActionListener = automodActionListener
        self.bitsListener = bitsListener
        self.subListener = subListener
        self.raidListener = raidListener
        self.adBreakListener = adBreakListener
        self.followListener = followListener

    def _bind(
        self, handler: Callable[[Any, Callable], Awaitable[None]], listener: Callable
    ) -> Callable[[Any], Awaitable[None]]:
        async def wrapper(event: Any) -> None:
            await handler(event, listener)

        return wrapper

    async def load_badges(self):
        assert self.twitch and self.user_id

        global_badges = list(await self.twitch.get_global_chat_badges())
        channel_badges = list(await self.twitch.get_chat_badges(self.user_id))

        for badge_set in (*global_badges, *channel_badges):
            for version in badge_set.versions:
                self.badge_urls[(badge_set.set_id, version.id)] = version.image_url_2x

    async def load_emotes(self):
        assert self.twitch and self.user_id

        global_emotes = list(await self.twitch.get_global_emotes())
        channel_emotes = list(await self.twitch.get_channel_emotes(self.user_id))

        for emote in (*global_emotes, *channel_emotes):
            self.emote_ids[emote.name] = emote.id
            if "animated" in emote.format:
                self.animated_emotes.add(emote.id)

    def get_badges_url(self, user: ChatUser):
        return [url for set_id, version in (user.badges or {}).items() if (url := self.badge_urls.get((set_id, version)))]

    def get_emote_url(self, emote_id: str, animated: bool = False):
        fmt = "animated" if animated else "static"
        return f"https://static-cdn.jtvnw.net/emoticons/v2/{emote_id}/{fmt}/dark/2.0"

    async def run(self):
        try:
            await self.setup()

            assert self.chat, "Chat instance is None"
            assert self.twitch, "Twitch instance is None"
            assert self.eventsub, "Eventsub instance is None"
            assert self.user_id, "The user ID is None"
            assert self.username, "The username is None"

            self.main_loop = asyncio.get_running_loop()

            await self.load_badges()
            await self.load_emotes()

            listeners = self.get_listeners()

            self.chat.register_event(ChatEvent.READY, self.on_ready)
            self.chat.register_event(ChatEvent.MESSAGE, self._bind(self.on_message, listeners.messageListener))

            await self.eventsub.listen_automod_message_hold(
                self.user_id, self.user_id, self._bind(self.on_automod_msg_hold, listeners.automodActionListener)
            )
            await self.eventsub.listen_channel_bits_use(
                self.user_id, self._bind(self.on_channel_bits_used, listeners.bitsListener)
            )
            await self.eventsub.listen_channel_follow_v2(
                self.user_id, self.user_id, self._bind(self.on_follow, listeners.followListener)
            )
            await self.eventsub.listen_channel_raid(self._bind(self.on_raid, listeners.raidListener), self.user_id)
            await self.eventsub.listen_channel_subscribe(self.user_id, self._bind(self.on_channel_sub, listeners.subListener))
            await self.eventsub.listen_channel_subscription_gift(
                self.user_id, self._bind(self.on_channel_gift_sub, listeners.subListener)
            )
            await self.eventsub.listen_channel_ad_break_begin(
                self.user_id, self._bind(self.on_ad_break, listeners.adBreakListener)
            )
            await self.eventsub.listen_channel_moderate(
                self.user_id, self.user_id, self._bind(self.on_moderation_action, listeners.modActionListener)
            )

            self.chat.start()

            await self.stopEvent.wait()
        finally:
            await self._cleanup()

    def _scope_str(self, scope: AuthScope | str) -> str:
        return scope.value if isinstance(scope, AuthScope) else scope

    async def check_for_missing_tokens(self) -> bool:
        "If true then a token is missing, else up to date"
        with open("twitch.json", "r") as f:
            tokens = json.load(f)

        access = tokens["token"]

        result = await validate_token(access)

        if "scopes" not in result:
            try:
                token, _ = await refresh_access_token(tokens["refresh"], self.app_id, self.app_secret)
            except (InvalidRefreshTokenException, UnauthorizedException):
                return True  # needs reauth, so treat as missing

            result = await validate_token(token)

        granted = {self._scope_str(s) for s in result["scopes"]}
        required = {self._scope_str(s) for s in self.scopes}
        missing = sorted(required - granted)
        return bool(missing)
