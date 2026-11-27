import json
from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path
from typing import NamedTuple

from twitchAPI.chat import Chat, ChatMessage, EventData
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
    ChannelBanEvent,
    ChannelBitsUseEvent,
    ChannelFollowEvent,
    ChannelModerateEvent,
    ChannelRaidEvent,
    ChannelSubscribeEvent,
    ChannelSubscriptionGiftEvent,
    ChannelUnbanEvent,
    ChannelWarningSendEvent,
)
from twitchAPI.twitch import Twitch
from twitchAPI.type import (
    AuthScope,
    ChatEvent,
    InvalidRefreshTokenException,
    UnauthorizedException,
)


class Listeners(NamedTuple):
    messageListener: Callable # covers on_message
    modActionListener: Callable # covers bans, unbans, unban requests and warnings
    automodActionListener: Callable
    bitsListener: Callable
    subListener: Callable # covers gifted and non-gifted subs
    raidListener: Callable
    adBreakListener: Callable
    followListener: Callable
        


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

        self.eventsub: EventSubWebsocket | None = None
        self.twitch: Twitch | None = None
        self.chat: Chat | None = None
        self.user_id: str | None = None
        self.username: str | None = None
        self.messageListener: Callable | None = None # covers on_message
        self.modActionListener: Callable | None # covers bans, unbans, unban requests and warnings
        self.automodActionListener: Callable | None = None
        self.bitsListener: Callable | None = None
        self.subListener: Callable | None = None # covers gifted and non-gifted subs
        self.raidListener: Callable | None = None
        self.adBreakListener: Callable | None = None
        self.followListener: Callable | None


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

        self.chat = await Chat(self.twitch)

    async def on_message(self, message: ChatMessage, message_listener: Callable):
        pass

    async def on_ready(self, ready_event: EventData):
        if self.username is None:
            raise LookupError("I could not find the person's Username.")
        print("Bot is ready, joining channels")
        await ready_event.chat.join_room(self.username)
        print("Bot has joined the channels")

    async def on_ban(self, ban: ChannelBanEvent, ban_listener: Callable):
        event = ban.event
        if event.is_permanent:
            pass  # Do something
            return
        if event.ends_at is None:
            pass
        # Do something else

    async def on_unban(self, unban: ChannelUnbanEvent, unban_listener: Callable):
        event = unban.event
        return  # Do something

    async def on_warning(self, warning: ChannelWarningSendEvent, warning_listener: Callable):
        event = warning.event
        return  # Do something

    async def on_automod_msg_hold(self, msg: AutomodMessageHoldEvent, autmod_listener: Callable):
        # do something
        return

    async def on_channel_bits_used(self, bits: ChannelBitsUseEvent, bits_used_listener: Callable):
        # do something
        return

    async def on_follow(self, follow: ChannelFollowEvent, follow_listener: Callable):
        # do something
        return

    async def on_raid(self, raid: ChannelRaidEvent, raid_listener: Callable):
        # do something
        return

    async def on_channel_sub(self, sub: ChannelSubscribeEvent, sub_listener: Callable):
        # do something
        return

    async def on_channel_gift_sub(self, gift_sub: ChannelSubscriptionGiftEvent, sub_listener: Callable):
        # do something
        return

    async def on_ad_break(self, ad_break: ChannelAdBreakBeginEvent, ad_break_listener: Callable):
        # do something
        return

    async def on_moderation_action(self, action: ChannelModerateEvent, mod_action_listener: Callable):
        # do something
        return

    async def close_bot(self):
        if self.eventsub:
            await self.eventsub.stop()
        if self.chat:
            self.chat.stop()
        if self.twitch:
            await self.twitch.close()

    def get_listeners(self) -> Listeners:
        if not (
            self.messageListener and self.modActionListener and
            self.automodActionListener and self.bitsListener and
            self.subListener and self.raidListener and
            self.adBreakListener and self.followListener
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

    async def run(self):
        try:
            assert self.chat, "Chat instance is None"
            assert self.twitch, "Twitch instance is None"
            assert self.eventsub, "Eventsub instance is None"
            assert self.user_id, "The user ID is None"
            assert self.username, "The username is None"

            listeners = self.get_listeners()

            self.chat.register_event(ChatEvent.READY, self.on_ready)
            self.chat.register_event(ChatEvent.MESSAGE, lambda event: self.on_message(event, listeners.messageListener))

            await self.eventsub.listen_automod_message_hold(self.user_id, self.user_id, lambda msg : self.on_automod_msg_hold(msg, listeners.automodActionListener))
            await self.eventsub.listen_channel_bits_use(self.user_id, lambda bits : self.on_channel_bits_used(bits, listeners.bitsListener))
            await self.eventsub.listen_channel_ban(self.user_id, lambda ban: self.on_ban(ban, listeners.modActionListener))
            await self.eventsub.listen_channel_unban(self.user_id, lambda unban: self.on_unban(unban, listeners.modActionListener))
            await self.eventsub.listen_channel_warning_send(self.user_id, self.user_id, lambda warning: self.on_warning(warning, listeners.modActionListener))
            await self.eventsub.listen_channel_follow_v2(self.user_id, self.user_id, lambda follow: self.on_follow(follow, listeners.followListener))
            await self.eventsub.listen_channel_raid(lambda raid: self.on_raid(raid, listeners.raidListener), self.user_id)
            await self.eventsub.listen_channel_subscribe(self.user_id, lambda sub: self.on_channel_sub(sub, listeners.subListener))
            await self.eventsub.listen_channel_subscription_gift(self.user_id, lambda sub: self.on_channel_gift_sub(sub, listeners.subListener))
            await self.eventsub.listen_channel_ad_break_begin(self.user_id, lambda ad: self.on_ad_break(ad, listeners.adBreakListener))
            await self.eventsub.listen_channel_moderate(self.user_id, self.user_id, lambda action: self.on_moderation_action(action, listeners.modActionListener))
        finally:
            await self.close_bot()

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

        granted = set(result["scopes"])
        missing = [s.value for s in self.scopes if s.value not in granted]
        return bool(missing)


@dataclass()
class DisplayMessage:
    content: str
