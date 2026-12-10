"""Validity and manual-control diagnostics."""
from homeassistant.components.binary_sensor import BinarySensorEntity, BinarySensorDeviceClass
from homeassistant.const import EntityCategory
from .const import DOMAIN
from .entity import LunnyEntity

async def async_setup_entry(hass, entry, async_add_entities):
    coordinator = hass.data[DOMAIN][entry.entry_id]
    async_add_entities(LunnyBinary(coordinator, key, name, cls) for key, name, cls in (
        ("luxValid", "BH1750", BinarySensorDeviceClass.CONNECTIVITY),
        ("ahtValid", "AHT20", BinarySensorDeviceClass.CONNECTIVITY),
        ("bmpValid", "BMP280", BinarySensorDeviceClass.CONNECTIVITY),
        ("manual1", "Ручной режим 1", None),
        ("manual2", "Ручной режим 2", None),
        ("paused", "Общая блокировка ламп", None),
    ))

class LunnyBinary(LunnyEntity, BinarySensorEntity):
    _attr_entity_category = EntityCategory.DIAGNOSTIC
    def __init__(self, coordinator, key, name, cls):
        super().__init__(coordinator, key, name)
        self.key = key
        self._attr_device_class = cls

    @property
    def is_on(self):
        return self.coordinator.data.get(self.key) is True
