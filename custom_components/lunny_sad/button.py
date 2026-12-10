"""Restore local automation."""
from homeassistant.components.button import ButtonEntity
from .const import DOMAIN
from .entity import LunnyEntity

async def async_setup_entry(hass, entry, async_add_entities):
    async_add_entities(LunnyAuto(hass.data[DOMAIN][entry.entry_id], n) for n in (1, 2))

class LunnyAuto(LunnyEntity, ButtonEntity):
    _attr_icon = "mdi:autorenew"
    def __init__(self, coordinator, n):
        super().__init__(coordinator, f"auto{n}", f"Авто · лампа {n}")
        self.n = n

    @property
    def available(self):
        return super().available and self.coordinator.data.get(f"enabled{self.n}") is True

    async def async_press(self):
        await self.coordinator.api.relay(self.n, "AUTO")
        await self.coordinator.async_request_refresh()
