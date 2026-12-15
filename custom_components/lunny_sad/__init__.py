"""Lunny Sad integration."""
from datetime import timedelta
import logging
from pathlib import Path

from homeassistant.components import persistent_notification
from homeassistant.const import CONF_HOST
from homeassistant.exceptions import HomeAssistantError
from homeassistant.helpers import config_validation as cv
from homeassistant.helpers.aiohttp_client import async_get_clientsession
from homeassistant.helpers.update_coordinator import DataUpdateCoordinator, UpdateFailed
from .api import LunnyAPI
from .const import DOMAIN, PLATFORMS

CONFIG_SCHEMA = cv.config_entry_only_config_schema(DOMAIN)

SENSORS = {
    "luxValid": "Освещённость (BH1750)",
    "ahtValid": "Температура и влажность (AHT20)",
    "bmpValid": "Давление (BMP280)",
}


async def async_setup(hass, config):
    """Serve the bundled dashboard module once, even with multiple controllers."""
    if "frontend" in hass.config.components:
        from homeassistant.components import frontend
        from homeassistant.components.http import StaticPathConfig

        url = "/lunny_sad/lunny-sad-card.js"
        path = Path(__file__).with_name("lunny-sad-card.js")
        await hass.http.async_register_static_paths([StaticPathConfig(url, str(path), False)])
        frontend.add_extra_js_url(hass, url + "?v=0.2.0")
    return True


class LunnyCoordinator(DataUpdateCoordinator):
    def __init__(self, hass, entry):
        super().__init__(hass, logging.getLogger(__name__), name=DOMAIN, update_interval=timedelta(seconds=15))
        self.api = LunnyAPI(async_get_clientsession(hass), entry.data[CONF_HOST], entry.data["key"])
        self.device_id = entry.unique_id
        self.failures = {}

    def _check_sensors(self, data):
        # Optional sensors may be absent. Only alert after a known-good reading.
        for key, label in SENSORS.items():
            notification_id = f"{DOMAIN}_{self.device_id}_{key}"
            if data[key]:
                if self.failures.get(key, 0) >= 2:
                    persistent_notification.async_dismiss(self.hass, notification_id)
                self.failures[key] = 0
            elif key in self.failures and self.failures[key] < 2:
                self.failures[key] += 1
                if self.failures[key] == 2:
                    persistent_notification.async_create(
                        self.hass,
                        f"{label} — два опроса подряд без показаний. Проверьте датчик и его подключение.",
                        title=f"Лунный сад · {self.device_id}",
                        notification_id=notification_id,
                    )

    def dismiss_alerts(self):
        for key, count in self.failures.items():
            if count >= 2:
                persistent_notification.async_dismiss(self.hass, f"{DOMAIN}_{self.device_id}_{key}")


    async def _async_update_data(self):
        try:
            data = await self.api.status()
            if data["id"] != self.device_id:
                raise HomeAssistantError("Controller identity changed")
            self._check_sensors(data)
            return data
        except HomeAssistantError as err:
            raise UpdateFailed(str(err)) from err

    async def async_relay(self, channel, state):
        if not self.last_update_success:
            raise HomeAssistantError("Контроллер недоступен")
        try:
            await self.api.relay(channel, state, self.device_id)
        finally:
            await self.async_request_refresh()

async def async_setup_entry(hass, entry):
    coordinator = LunnyCoordinator(hass, entry)
    await coordinator.async_config_entry_first_refresh()
    hass.data.setdefault(DOMAIN, {})[entry.entry_id] = coordinator
    await hass.config_entries.async_forward_entry_setups(entry, PLATFORMS)
    return True

async def async_unload_entry(hass, entry):
    if await hass.config_entries.async_unload_platforms(entry, PLATFORMS):
        hass.data[DOMAIN].pop(entry.entry_id).dismiss_alerts()
        return True
    return False
