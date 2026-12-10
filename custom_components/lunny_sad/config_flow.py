"""Configure the controller from the Home Assistant UI."""
import ipaddress
import re
import voluptuous as vol
from homeassistant import config_entries
from homeassistant.const import CONF_HOST
from homeassistant.exceptions import HomeAssistantError
from homeassistant.helpers.aiohttp_client import async_get_clientsession
from homeassistant.helpers.selector import TextSelector, TextSelectorConfig, TextSelectorType
from .api import LunnyAPI
from .const import DOMAIN

class LunnyFlow(config_entries.ConfigFlow, domain=DOMAIN):
    VERSION = 1

    async def async_step_user(self, user_input=None):
        errors = {}
        if user_input is not None:
            host = user_input[CONF_HOST].strip()
            key = user_input["key"].strip().lower()
            try:
                address = ipaddress.IPv4Address(host)
                if address.is_global or address.is_multicast or address.is_unspecified:
                    raise ValueError
                if not re.fullmatch(r"[0-9a-f]{32}", key):
                    raise ValueError
            except ValueError:
                errors["base"] = "invalid_input"
            else:
                try:
                    data = await LunnyAPI(async_get_clientsession(self.hass), host, key).status()
                except HomeAssistantError:
                    errors["base"] = "cannot_connect"
                else:
                    await self.async_set_unique_id(data["id"])
                    self._abort_if_unique_id_configured(updates={CONF_HOST: host, "key": key}, reload_on_update=True)
                    return self.async_create_entry(title="Лунный сад", data={CONF_HOST: host, "key": key})
        return self.async_show_form(step_id="user", data_schema=vol.Schema({vol.Required(CONF_HOST): str, vol.Required("key"): TextSelector(TextSelectorConfig(type=TextSelectorType.PASSWORD))}), errors=errors)
