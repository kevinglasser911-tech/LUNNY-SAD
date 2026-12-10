"""Local API client, validates data and never retries commands."""
import asyncio
import math
import re
from aiohttp import ClientError, ClientTimeout
from homeassistant.exceptions import HomeAssistantError

BOOL_FIELDS = ("luxValid", "windowValid", "ahtValid", "bmpValid", "r1", "r2", "enabled1", "enabled2", "manual1", "manual2", "paused")
NUMBER_FIELDS = ("lux", "windowLux", "temperature", "humidity", "pressure", "used1", "used2", "rssi", "heap", "uptime")

def validate_status(data):
    if not isinstance(data, dict) or type(data.get("api")) is not int or data["api"] != 1 or not isinstance(data.get("id"), str) or not re.fullmatch(r"[0-9a-f]{6}", data["id"]):
        raise HomeAssistantError("Несовместимый API Лунного сада")
    if any(type(data.get(k)) is not bool for k in BOOL_FIELDS):
        raise HomeAssistantError("Некорректное состояние контроллера")
    if any(type(data.get(k)) not in (int, float) or not math.isfinite(data[k]) for k in NUMBER_FIELDS):
        raise HomeAssistantError("Некорректные показания контроллера")
    return data

class LunnyAPI:
    def __init__(self, session, host, key):
        self.session = session
        self.base = f"http://{host}/api/ha/"
        self.headers = {"X-Lunny-HA": key}
        self.lock = asyncio.Lock()

    async def request(self, path, data=None):
        try:
            async with self.session.request(
                "POST" if data is not None else "GET",
                self.base + path, data=data, headers=self.headers,
                timeout=ClientTimeout(total=5), allow_redirects=False,
            ) as response:
                if response.status != 200:
                    messages = {403: "Неверный ключ интеграции", 409: "Команда отклонена: лимит или контроллер занят", 423: "Канал или освещение заблокированы", 503: "Интеграция выключена или контроллер недоступен"}
                    raise HomeAssistantError(messages.get(response.status, f"Лунный сад: HTTP {response.status}"))
                return await response.json() if data is None else None
        except (ClientError, asyncio.TimeoutError, ValueError) as err:
            raise HomeAssistantError("Нет связи с Лунным садом") from err

    async def status(self):
        async with self.lock:
            return validate_status(await self.request("status"))

    async def relay(self, channel, state, expected_id):
        if type(channel) is not int or channel not in (1, 2) or state not in ("ON", "OFF", "AUTO"):
            raise HomeAssistantError("Некорректная команда")
        async with self.lock:
            current = validate_status(await self.request("status"))
            if current["id"] != expected_id:
                raise HomeAssistantError("По этому IP найден другой контроллер")
            if not current[f"enabled{channel}"]:
                raise HomeAssistantError("Канал отключён администратором")
            if state == "ON" and current["paused"]:
                raise HomeAssistantError("Освещение заблокировано")
            await self.request("relay", {"ch": str(channel), "state": state, "id": expected_id})
