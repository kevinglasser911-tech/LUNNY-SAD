"""Local API client, no automatic retries of commands."""
import asyncio
import re
from aiohttp import ClientError, ClientTimeout
from homeassistant.exceptions import HomeAssistantError

class LunnyAPI:
    def __init__(self, session, host, key):
        self.session = session
        self.base = f"http://{host}/api/ha/"
        self.headers = {"X-Lunny-HA": key}

    async def request(self, path, data=None):
        try:
            async with self.session.request(
                "POST" if data is not None else "GET",
                self.base + path, data=data, headers=self.headers,
                timeout=ClientTimeout(total=5), allow_redirects=False,
            ) as response:
                if response.status != 200:
                    raise HomeAssistantError(f"Lunny Sad HTTP {response.status}")
                return await response.json() if data is None else None
        except (ClientError, asyncio.TimeoutError, ValueError) as err:
            raise HomeAssistantError("Lunny Sad unavailable") from err

    async def status(self):
        data = await self.request("status")
        if not isinstance(data, dict) or data.get("api") != 1 or not re.fullmatch(r"[0-9a-f]{6}", str(data.get("id", ""))):
            raise HomeAssistantError("Incompatible Lunny Sad API")
        required = ("lux", "luxValid", "windowLux", "windowValid", "temperature", "humidity", "ahtValid", "pressure", "bmpValid", "r1", "r2", "enabled1", "enabled2", "manual1", "manual2", "paused", "used1", "used2", "rssi", "heap", "uptime")
        if any(k not in data for k in required):
            raise HomeAssistantError("Incomplete Lunny Sad response")
        return data

    async def relay(self, channel, state):
        await self.request("relay", {"ch": str(channel), "state": state})
