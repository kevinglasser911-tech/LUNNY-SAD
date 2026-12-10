"""Configure or reconnect the controller without deleting its entities."""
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
        return await self._configure("user", user_input)

    async def async_step_reconfigure(self, user_input=None):
        return await self._configure("reconfigure", user_input)

    async def _configure(self, step, user_input):
        errors = {}
        entry = self._get_reconfigure_entry() if step == "reconfigure" else None
        host = entry.data[CONF_HOST] if entry else ""
        if user_input is not None:
            host = user_input[CONF_HOST].strip()
            key = user_input["key"].strip().lower()
            try:
                address = ipaddress.IPv4Address(host)
                if address.is_global or address.is_multicast or address.is_unspecified or address.is_loopback or address.is_link_local:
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
                    if entry:
                        self._abort_if_unique_id_mismatch()
                        return self.async_update_reload_and_abort(entry, data_updates={CONF_HOST: host, "key": key})
                    self._abort_if_unique_id_configured()
                    return self.async_create_entry(title="Лунный сад", data={CONF_HOST: host, "key": key})
        schema = vol.Schema({
            vol.Required(CONF_HOST, default=host): str,
            vol.Required("key"): TextSelector(TextSelectorConfig(type=TextSelectorType.PASSWORD)),
        })
        return self.async_show_form(step_id=step, data_schema=schema, errors=errors)
