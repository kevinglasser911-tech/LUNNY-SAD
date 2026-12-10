"""Run transport tests without installing Home Assistant; dependencies stubbed."""
import asyncio
import importlib.util
import pathlib
import sys
import types
import unittest

class HomeAssistantError(Exception):
    pass
class ClientError(Exception):
    pass

ha = types.ModuleType("homeassistant")
exc = types.ModuleType("homeassistant.exceptions")
exc.HomeAssistantError = HomeAssistantError
aio = types.ModuleType("aiohttp")
aio.ClientError = ClientError
aio.ClientTimeout = lambda **kwargs: kwargs
sys.modules.update({"homeassistant": ha, "homeassistant.exceptions": exc, "aiohttp": aio})
spec = importlib.util.spec_from_file_location("lunny_api", pathlib.Path(__file__).parents[1] / "custom_components/lunny_sad/api.py")
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)

def valid(**changes):
    return {"api": 1, "id": "abcdef", **dict.fromkeys(mod.BOOL_FIELDS, True), **dict.fromkeys(mod.NUMBER_FIELDS, 1), "paused": False, **changes}

class Response:
    def __init__(self, data, status=200):
        self.data, self.status = data, status
    async def __aenter__(self):
        return self
    async def __aexit__(self, *args):
        return False
    async def json(self):
        return self.data

class Session:
    def __init__(self, *responses):
        self.responses = iter(responses)
        self.calls = []
    def request(self, method, url, **kwargs):
        self.calls.append((method, url, kwargs))
        result = next(self.responses)
        if isinstance(result, Exception):
            raise result
        return result

class TestApi(unittest.IsolatedAsyncioTestCase):
    async def test_validation(self):
        self.assertEqual(mod.validate_status(valid())["id"], "abcdef")
        for value in (valid(lux=float("nan")), valid(r1="false"), valid(api=True), valid(id="bad"), valid(humidity=None)):
            with self.assertRaises(HomeAssistantError):
                mod.validate_status(value)
    async def test_command_identity_and_headers(self):
        session = Session(Response(valid()), Response(None))
        await mod.LunnyAPI(session, "192.168.1.2", "secret").relay(1, "ON", "abcdef")
        self.assertEqual([x[0] for x in session.calls], ["GET", "POST"])
        self.assertEqual(session.calls[1][2]["data"], {"ch": "1", "state": "ON", "id": "abcdef"})
        self.assertEqual(session.calls[0][2]["headers"], {"X-Lunny-HA": "secret"})
        self.assertFalse(session.calls[1][2]["allow_redirects"])
    async def test_blocked_commands_never_sent(self):
        for status in (valid(id="123456"), valid(paused=True), valid(enabled1=False)):
            session = Session(Response(status))
            with self.assertRaises(HomeAssistantError):
                await mod.LunnyAPI(session, "192.168.1.2", "key").relay(1, "ON", "abcdef")
            self.assertEqual(len(session.calls), 1)
    async def test_http_and_timeout_no_retry(self):
        for response in (Response(None, 403), Response(None, 503), asyncio.TimeoutError()):
            session = Session(response)
            with self.assertRaises(HomeAssistantError):
                await mod.LunnyAPI(session, "192.168.1.2", "key").status()
            self.assertEqual(len(session.calls), 1)
        session = Session(Response(valid()), asyncio.TimeoutError())
        with self.assertRaises(HomeAssistantError):
            await mod.LunnyAPI(session, "192.168.1.2", "key").relay(2, "AUTO", "abcdef")
        self.assertEqual(len(session.calls), 2)
if __name__ == "__main__":
    unittest.main()
