"""Lunny Sad integration."""
from datetime import timedelta
from homeassistant.const import CONF_HOST
from homeassistant.exceptions import HomeAssistantError
from homeassistant.helpers.aiohttp_client import async_get_clientsession
from homeassistant.helpers.update_coordinator import DataUpdateCoordinator, UpdateFailed
from .api import LunnyAPI
from .const import DOMAIN, PLATFORMS
import logging

class LunnyCoordinator(DataUpdateCoordinator):
    def __init__(self, hass, entry):
        super().__init__(hass, logging.getLogger(__name__), name=DOMAIN, update_interval=timedelta(seconds=15))
        self.api = LunnyAPI(async_get_clientsession(hass), entry.data[CONF_HOST], entry.data["key"])
        self.device_id = entry.unique_id

    async def _async_update_data(self):
        try:
            data = await self.api.status()
            if data["id"] != self.device_id:
                raise HomeAssistantError("Controller identity changed")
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
        hass.data[DOMAIN].pop(entry.entry_id)
        return True
    return False
