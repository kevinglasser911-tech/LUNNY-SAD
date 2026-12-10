"""Relay state, not optimistic."""
from homeassistant.components.switch import SwitchEntity
from .const import DOMAIN
from .entity import LunnyEntity

async def async_setup_entry(hass, entry, async_add_entities):
    async_add_entities(LunnySwitch(hass.data[DOMAIN][entry.entry_id], n) for n in (1, 2))

class LunnySwitch(LunnyEntity, SwitchEntity):
    _attr_icon = "mdi:lightbulb"
    def __init__(self, coordinator, n):
        super().__init__(coordinator, f"relay{n}", f"Фитолампа {n}")
        self.n = n

    @property
    def available(self):
        return super().available and self.coordinator.data.get(f"enabled{self.n}") is True

    @property
    def is_on(self):
        return self.coordinator.data.get(f"r{self.n}") is True

    async def async_turn_on(self, **kwargs):
        await self.coordinator.api.relay(self.n, "ON")
        await self.coordinator.async_request_refresh()

    async def async_turn_off(self, **kwargs):
        await self.coordinator.api.relay(self.n, "OFF")
        await self.coordinator.async_request_refresh()
