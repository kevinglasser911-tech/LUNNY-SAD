"""Run with Playwright Chromium installed. No network or real switch calls."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[1]
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.getenv("CHROMIUM"))
    page = browser.new_page()
    errors = []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.set_content("""<style>body{font:14px Arial;margin:12px;background:#e8f0ea}
        ha-icon{display:inline-flex;vertical-align:middle;width:var(--mdc-icon-size);height:var(--mdc-icon-size)}</style>""")
    if os.getenv("CARD_ICONS"):
        page.add_script_tag(path=os.environ["CARD_ICONS"])
    page.add_script_tag(path=str(root / "custom_components/lunny_sad/lunny-sad-card.js"))
    page.evaluate("""() => {
        const states = {}, entities = {};
        window.calls = [];
        window.ha = {states,entities,callService:async (...args)=>calls.push(args)};
        window.loadCardHelpers = async () => ({createCardElement:cfg=>{
            window.graph=cfg; return document.createElement('div')
        }});
        window.setState = (key,state,device="ab12cd",extra={})=>{
            const domain=key.startsWith("relay")?"switch":key.startsWith("auto")?"button":"sensor";
            const id=domain+'.renamed_'+device+'_'+key;
            states[id]={entity_id:id,state,attributes:{lunny_device:device,lunny_key:key,...extra}};
            ha.entities[id]={platform:'lunny_sad',device_id:'registry_'+device};
        };
        for(const [key,value] of Object.entries({
            temperature:"24.5",humidity:"62",lux:"12450",used1:"265",used2:"130",
            manual1:"off",manual2:"on",relay1:"on",relay2:"off",paused:"off",
            auto1:"unknown",auto2:"unknown"
        })) setState(key,value);
        window.card=document.createElement('lunny-sad-card');
        card.setConfig(card.constructor.getStubConfig(ha));
        card.hass=ha; document.body.append(card);
    }""")
    assert page.locator(".goal:visible").count() == 0
    assert "4 ч 25 мин" in page.locator("#lamp1 .detail").inner_text()
    assert page.locator("#lamp1 .auto").is_disabled()
    pressure = page.locator("#pressure strong")
    assert pressure.inner_text() == "—"
    for reading, unit, expected in (
        ("760", "mmHg", "760"), ("29.92", "inHg", "760"), ("100", "kPa", "750"),
        ("unavailable", "hPa", None), ("unknown", "hPa", None), ("0", "hPa", None),
        ("1000", "unexpected", None), ("1013.25", "hPa", "760"),
    ):
        page.evaluate("""([value, unit]) => {
            setState("pressure",value,"ab12cd",{unit_of_measurement:unit});
            ha.entities={...ha.entities}; card.hass=ha;
        }""", [reading, unit])
        assert pressure.inner_text() == (expected + " мм рт. ст." if expected else "—")
    for width in (320,390,768):
        page.set_viewport_size({"width":width,"height":800})
        assert page.evaluate("document.body.scrollWidth <= innerWidth")
        assert page.locator("ha-card").evaluate("el=>el.scrollWidth<=el.clientWidth")
        assert page.locator(".metrics").evaluate("""el => {
            const boxes = [...el.children].map(c=>c.getBoundingClientRect());
            return boxes.length===4 && boxes[0].top===boxes[1].top &&
                boxes[2].top===boxes[3].top && boxes[2].top>boxes[0].top &&
                boxes[3].left===boxes[1].left && [...el.children].every(c=>c.scrollWidth<=c.clientWidth);
        }""")
        if width==390 and os.getenv("CARD_SHOT"):
            page.locator("ha-card").screenshot(path=os.environ["CARD_SHOT"])
    page.evaluate("""() => {
        document.body.style.cssText='--primary-text-color:#eee;--secondary-text-color:#ccc;--card-background-color:#222';
        setState('used1','265','ab12cd',{light_goal_percent:0});
        setState('used2','130','ab12cd',{light_goal_percent:79});
        setState('relay1','off','ef0123'); ha.entities={...ha.entities}; card.hass=ha;
    }""")
    assert page.locator(".goal b").all_text_contents() == ["0%", "79%"]
    page.locator("#lamp1 .toggle").click()
    page.locator("#lamp2 .toggle").click()
    page.locator("#lamp2 .auto").click()
    calls = page.evaluate("calls")
    assert [c[1] for c in calls]==["turn_off","turn_on","press"]
    assert calls[0][2]["entity_id"]=="switch.renamed_ab12cd_relay1"
    assert page.locator("#lamp1 .toggle").inner_text()=="Выключить"
    page.evaluate("setState('paused','on');setState('lux','unavailable');card.hass=ha")
    assert page.locator("#lamp2 .toggle").is_disabled()
    assert page.locator("#lamp1 .toggle").is_enabled()
    assert page.locator("#lux strong").inner_text()=="—"
    page.locator("summary").click()
    page.wait_for_function("window.graph?.hours_to_show===24")
    assert page.evaluate("graph.entities") == [
        "sensor.renamed_ab12cd_" + key for key in ("temperature", "humidity", "lux")
    ]
    page.evaluate("() => { ha.callService=async()=>{throw Error('Блокировка')} }")
    page.locator("#lamp1 .toggle").click()
    assert page.locator("#error").inner_text()=="Блокировка"
    page.evaluate("card.setConfig({}); card.hass=ha")
    assert page.locator("main").is_hidden()
    # An offline garden loses its state attributes but remains in the HA registry.
    page.evaluate("""() => {
        ha.states['switch.renamed_ef0123_relay1']={state:'unavailable',attributes:{}};
        card.hass=ha;
    }""")
    assert page.locator("main").is_hidden(), "Implicitly selected the remaining online garden"
    assert page.evaluate("card.constructor.getStubConfig(ha)") == {}
    page.evaluate("card.setConfig({device:'ef0123'})")
    assert page.locator("main").is_hidden()
    page.evaluate("card.setConfig({device:'ab12cd'})")
    assert page.locator("main").is_visible()
    page.evaluate("card.setConfig({device:'ab12cd'}); ha.states={};card.hass=ha")
    assert page.locator("main").is_hidden() and page.locator("#status").inner_text()=="Нет связи"
    assert not errors, errors
    browser.close()
    print("PASS: widths, goals, switch targets, lock, graph config, faults, multiple devices, offline")
