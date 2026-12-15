"""Climate and diagnostic sensors."""
from homeassistant.components.sensor import SensorEntity, SensorDeviceClass, SensorStateClass
from homeassistant.const import EntityCategory
from .const import DOMAIN
from .entity import LunnyEntity

SPECS = [
    ("lux", "Освещённость", "lx", SensorDeviceClass.ILLUMINANCE, "luxValid", False),
    ("windowLux", "Естественный свет", "lx", SensorDeviceClass.ILLUMINANCE, "windowValid", False),
    ("temperature", "Температура", "°C", SensorDeviceClass.TEMPERATURE, "ahtValid", False),
    ("humidity", "Влажность", "%", SensorDeviceClass.HUMIDITY, "ahtValid", False),
    ("pressure", "Давление", "hPa", SensorDeviceClass.ATMOSPHERIC_PRESSURE, "bmpValid", False),
    ("used1", "Работа лампы 1 сегодня", "min", SensorDeviceClass.DURATION, None, False),
    ("used2", "Работа лампы 2 сегодня", "min", SensorDeviceClass.DURATION, None, False),
    ("rssi", "Wi-Fi", "dBm", SensorDeviceClass.SIGNAL_STRENGTH, None, True),
    ("heap", "Свободная память", "B", SensorDeviceClass.DATA_SIZE, None, True),
    ("uptime", "Время работы", "s", SensorDeviceClass.DURATION, None, True),
]

async def async_setup_entry(hass, entry, async_add_entities):
    async_add_entities(LunnySensor(hass.data[DOMAIN][entry.entry_id], *spec) for spec in SPECS)

class LunnySensor(LunnyEntity, SensorEntity):
    def __init__(self, coordinator, key, name, unit, device_class, valid, diagnostic):
        super().__init__(coordinator, key, name)
        self.key = key
        self.valid = valid
        if key in ("used1", "used2"):
            self._attr_icon = "mdi:timer-outline"
        elif key == "windowLux":
            self._attr_icon = "mdi:weather-sunny"
        self._attr_native_unit_of_measurement = unit
        self._attr_device_class = device_class
        if key in ("lux", "windowLux", "temperature", "humidity", "pressure", "rssi"):
            self._attr_state_class = SensorStateClass.MEASUREMENT
        if diagnostic:
            self._attr_entity_category = EntityCategory.DIAGNOSTIC

    @property
    def extra_state_attributes(self):
        attrs = super().extra_state_attributes
        if self.key in ("used1", "used2"):
            progress = self.coordinator.data.get("progress" + self.key[-1])
            if type(progress) is int and 0 <= progress <= 100:
                return {**attrs, "light_goal_percent": progress}
        return attrs

    @property
    def available(self):
        return super().available and (self.valid is None or self.coordinator.data.get(self.valid) is True)

    @property
    def native_value(self):
        return self.coordinator.data.get(self.key) if self.available else None
