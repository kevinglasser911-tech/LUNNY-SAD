"""Shared device and coordinator."""
from homeassistant.helpers.update_coordinator import CoordinatorEntity
from homeassistant.helpers.device_registry import DeviceInfo
from .const import DOMAIN

class LunnyEntity(CoordinatorEntity):
    _attr_has_entity_name = True
    def __init__(self, coordinator, key, name):
        super().__init__(coordinator)
        # Dashboard discovery must survive renamed entities and multiple gardens.
        self._attr_extra_state_attributes = {
            "lunny_device": coordinator.device_id,
            "lunny_key": key,
        }
        self._attr_unique_id = f"{coordinator.device_id}_{key}"
        self._attr_name = name
        self._attr_device_info = DeviceInfo(identifiers={(DOMAIN, coordinator.device_id)}, name="Лунный сад", manufacturer="LUNNY-SAD", model="ESP8266")
