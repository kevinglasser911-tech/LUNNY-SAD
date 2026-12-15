// Bundled Lovelace card. All commands go through Home Assistant services.
const channels = [1, 2];
const graphMetrics = [
  ["temperature", "Температура", "thermometer", "°C"],
  ["humidity", "Влажность", "water-outline", "%"],
  ["lux", "Свет", "white-balance-sunny", "лк"],
];

// Only the card uses mmHg. Keep HA's sensor unit and historical data intact.
const pascals = new Map([
  ["mPa", 0.001], ["Pa", 1], ["hPa", 100], ["kPa", 1000], ["bar", 100000],
  ["cbar", 1000], ["mbar", 100], ["mmHg", 133.322387415], ["inHg", 3386.389],
  ["inH₂O", 249.089], ["psi", 6894.757],
]);

function pressureText(entity) {
  const value = Number(entity?.state);
  const factor = pascals.get(entity?.attributes.unit_of_measurement || "hPa");
  if (!factor || !Number.isFinite(value) || value <= 0) return "—";
  return Math.round(value * factor / pascals.get("mmHg")) + " мм рт. ст.";
}

const registryCache = new WeakMap();

function gardens(hass) {
  const found = new Map();
  if (!hass?.entities) return { found, multiple: false };
  if (!registryCache.has(hass.entities)) {
    registryCache.set(hass.entities, Object.keys(hass.entities).filter(
      id => hass.entities[id].platform === "lunny_sad"
    ));
  }
  // Offline entities lose their state attributes, but retain their registry device.
  const registered = new Set();
  for (const id of registryCache.get(hass.entities)) {
    const registryId = hass.entities[id].device_id;
    if (registryId) registered.add(registryId);
    const state = hass.states[id];
    const { lunny_device: device, lunny_key: key } = state?.attributes || {};
    if (!device || !key) continue;
    if (!found.has(device)) found.set(device, new Map());
    found.get(device).set(key, state);
  }
  return { found, multiple: registered.size > 1 || found.size > 1 };
}

function duration(minutes) {
  if (!Number.isFinite(minutes)) return "—";
  return minutes < 60 ? minutes + " мин" :
    Math.floor(minutes / 60) + " ч " + minutes % 60 + " мин";
}

const styles = `
:host{display:block;--green:#22684e;--pale:#e1f3e8;--ink:var(--primary-text-color,#202f29);--muted:var(--secondary-text-color,#53665d)}
ha-card{display:block;overflow:hidden;color:var(--ink);background:var(--ha-card-background,var(--card-background-color,#fff));border-radius:22px;container-type:inline-size}
header{position:relative;isolation:isolate;overflow:hidden;padding:22px 18px 24px;color:#fff;background:linear-gradient(115deg,#113e38,#245e53 62%,#458273)}
header svg{position:absolute;height:100%;right:0;top:0;z-index:-1}
h2{font-size:23px;font-weight:600;letter-spacing:-.4px;margin:0 0 7px;line-height:1.28}
#status{display:flex;align-items:center;gap:7px;font-size:13px;color:#edfff8}
#status:before{content:"";width:8px;height:8px;border-radius:50%;background:#ffbf78}
#status.live:before{background:#a2efb9}
main{padding:0 16px 5px}
.metrics{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));row-gap:16px;padding:18px 0}
.metrics>*{display:grid;align-content:center;justify-items:center;gap:4px;padding:0;min-width:0;border-radius:0;color:var(--ink)}
.metrics>:nth-child(even){border-left:1px solid var(--divider-color,#dce5df)}
ha-icon{display:inline-flex;vertical-align:middle;width:var(--mdc-icon-size,24px);height:var(--mdc-icon-size,24px)}
.metrics ha-icon{color:#519177;--mdc-icon-size:21px}
.metrics strong{font-size:clamp(16px,5.3cqw,22px);font-weight:600;line-height:1.25;font-variant-numeric:tabular-nums}
small,.detail{font-size:12px;color:var(--muted);line-height:1.45}
button{color:inherit;cursor:pointer;background:none;border:0;border-radius:12px;font:inherit;min-height:44px;padding:0 12px;touch-action:manipulation}
button:focus-visible,summary:focus-visible{outline:2px solid #679fbd;outline-offset:2px}
button:disabled{opacity:.55;cursor:default}
section,details{border-top:1px solid var(--divider-color,#dce5df)}
section{padding:15px 0}
.row,.title,.controls,summary{display:flex;align-items:center;gap:10px}
.row,summary{justify-content:space-between}
.title{font-size:15px;font-weight:600}
.bulb{display:flex;background:var(--secondary-background-color,#eef2f0);color:var(--muted);padding:8px;border-radius:14px;--mdc-icon-size:22px}
.on .bulb{display:flex;background:#fff0c7;color:#9f6513}
.detail{font-weight:400}
.mode{color:var(--muted);font-size:13px}
.controls{margin-top:12px;display:grid;grid-template-columns:1.35fr 1fr}
.controls button{font-weight:600;font-size:14px;border:1px solid var(--divider-color,#cfdcd6)}
.controls .toggle{background:var(--green);border-color:transparent;color:#fff}
.controls .auto[aria-pressed=true]{background:var(--pale);color:#205d46;border-color:transparent}
.controls ha-icon{--mdc-icon-size:17px;margin-right:5px}
[hidden]{display:none!important}
.goal{margin-top:12px;font-size:12px;display:flex;align-items:center;gap:10px}
progress{flex:1;min-width:40px;height:8px;accent-color:#478d64}
.notice{color:#774215;background:#fff0d6;padding:11px 13px;border-radius:12px;margin:0 0 12px;font-size:14px}
summary{list-style:none;padding:14px 0;font-weight:500;cursor:pointer;font-size:14px}
summary::-webkit-details-marker{display:none}
summary ha-icon{--mdc-icon-size:20px}
details[open] .arrow{transform:rotate(180deg)}
#plot{padding-bottom:12px}
#choose{padding:18px;line-height:1.6;overflow-wrap:anywhere}
@container(max-width:340px){main{padding-inline:11px}.row,.title{gap:6px}.mode{font-size:12px}.title{font-size:14px}.controls button{padding-inline:4px}.bulb{padding:6px}.metrics small{font-size:11px}header svg{right:-15px}}
`;

function lamp(n) {
  return `<section id="lamp${n}">
    <div class="row"><div class="title">
      <span class="bulb"><ha-icon icon="mdi:lightbulb-outline"></ha-icon></span>
      <div>Фитолампа ${n}<div class="detail"></div></div></div><span class="mode"></span>
    </div>
    <div class="goal" hidden>Норма света <progress max="100" aria-label="Норма света канала ${n}"></progress><b></b></div>
    <div class="controls"><button class="toggle" type="button"></button>
      <button class="auto" type="button" aria-label="Авто для лампы ${n}"><ha-icon icon="mdi:autorenew"></ha-icon>Авто</button>
    </div>
  </section>`;
}

class LunnySadCard extends HTMLElement {
  static getStubConfig(hass) {
    const { found, multiple } = gardens(hass);
    return !multiple && found.size === 1 ? { device: found.keys().next().value } : {};
  }

  getCardSize() { return 10; }

  constructor() {
    super();
    const root = this.attachShadow({ mode: "open" });
    this.find = selector => root.querySelector(selector);
    root.innerHTML = `<style>${styles}</style><ha-card>
      <header><svg viewBox="0 0 160 110" aria-hidden="true">
        <circle cx="105" cy="43" r="41" fill="#ffffff0c"/><circle cx="105" cy="43" r="32" fill="#ffffff12"/>
        <path fill="#fff1ba" d="M116 22a23 23 0 1 0 11 31 22 22 0 0 1-11-31"/>
        <path fill="#ffefb0" d="M55 29l1.5 5L62 36l-5.5 1.5L55 43l-1.5-5.5L48 36l5.5-2zm82-20 1 4 4 1-4 1-1 4-1-4-4-1 4-1z"/>
        <path fill="#296657" d="M0 110Q48 62 100 83T160 66V110"/>
        <path fill="#134d44" d="M43 110 Q91 69 160 79V110"/>
        <g fill="#84b784"><path d="M102 110Q101 78 76 74Q77 96 102 110M104 108Q106 72 140 64Q133 94 104 108"/>
        <path fill="#bad59a" d="M65 110Q61 91 44 87Q46 105 65 110M65 110Q66 86 83 85Q80 102 65 110"/></g>
      </svg><h2>Лунный сад</h2><div id="status">Подключение…</div></header>
      <div id="choose" hidden></div>
      <main hidden><div class="metrics">${graphMetrics.map(([key,label,icon]) =>
        `<button id="${key}" type="button"><ha-icon icon="mdi:${icon}"></ha-icon><strong></strong><small>${label}</small></button>`).join("")}
          <div id="pressure"><ha-icon icon="mdi:gauge"></ha-icon><strong></strong><small>Давление</small></div>
        </div>
        <div id="lock" class="notice" hidden>Освещение заблокировано на контроллере</div>
        <div id="error" class="notice" role="alert" hidden></div>
        ${channels.map(lamp).join("")}
        <details><summary><span><ha-icon icon="mdi:chart-line"></ha-icon> Графики за 24 часа</span>
        <ha-icon class="arrow" icon="mdi:chevron-down"></ha-icon></summary><div id="plot"></div></details>
      </main></ha-card>`;
    this.find("details").ontoggle = () => this.updateGraph();
    for (const [key] of graphMetrics) {
      this.find("#" + key).onclick = () => {
        const entityId = this.items.get(key)?.entity_id;
        if (entityId) this.dispatchEvent(new CustomEvent("hass-more-info", {
          bubbles: true, composed: true, detail: { entityId },
        }));
      };
    }
    for (const n of channels) {
      const row = this.find("#lamp" + n);
      row.querySelector(".toggle").onclick = () => this.command(n, false);
      row.querySelector(".auto").onclick = () => this.command(n, true);
    }
  }

  setConfig(config) {
    if (config.device && !/^[0-9a-f]{6}$/.test(config.device)) throw Error("Проверьте ID контроллера");
    this.device = config.device ? String(config.device) : undefined;
    this.render();
  }

  set hass(value) {
    this.ha = value;
    this.render();
  }

  render() {
    if (!this.ha) return;
    const { found, multiple } = gardens(this.ha);
    const device = this.device || (!multiple && found.keys().next().value);
    this.items = found.get(device);
    const choose = this.find("#choose");
    const status = this.find("#status");
    this.find("main").hidden = !this.items;
    choose.hidden = !!this.items;
    if (!this.items) {
      this.updateGraph();
      status.className = "";
      status.textContent = !this.device && multiple ? "Выбор контроллера" : "Нет связи";
      choose.textContent = !this.device && multiple ?
        "Укажите ID в поле device в YAML. " + (found.size ? "В сети " + [...found.keys()].join(", ") : "Нет связи с контроллерами.") :
        "Проверьте подключение интеграции Lunny Sad.";
      return;
    }
    const get = k => this.items.get(k)?.state;
    const active = k => ["on", "off"].includes(get(k));
    const online = [...this.items.values()].some(e => !["unknown","unavailable"].includes(e.state));
    const locked = get("paused") === "on";
    status.className = online ? "live" : "";
    status.textContent = online ? "В сети" : "Нет связи";
    this.find("#lock").hidden = !locked;
    this.find("#pressure strong").textContent = pressureText(this.items.get("pressure"));
    for (const [key,,,unit] of graphMetrics) {
      const button = this.find("#" + key);
      const value = Number(get(key));
      button.disabled = !this.items.has(key);
      button.querySelector("strong").textContent = Number.isFinite(value) ?
        value.toLocaleString("ru-RU", {maximumFractionDigits:key === "lux" ? 0 : 1}) + " " + (this.items.get(key).attributes.unit_of_measurement || unit).replace("lx","лк") : "—";
    }
    for (const n of channels) {
      const row = this.find("#lamp" + n);
      const on = get("relay" + n) === "on";
      const available = active("relay" + n);
      const automatic = get("manual" + n) === "off";
      row.classList.toggle("on", on);
      row.querySelector(".detail").textContent = "Сегодня · " + duration(Number(get("used" + n)));
      row.querySelector(".mode").textContent = !available ? "Недоступна" :
        (on ? "Вкл" : "Выкл") + (active("manual" + n) ? (automatic ? " · Авто" : " · Вручную") : "");
      const toggle = row.querySelector(".toggle");
      toggle.textContent = !available ? "Недоступна" : on ? "Выключить" : "Включить";
      toggle.setAttribute("aria-label", toggle.textContent + " · лампа " + n);
      toggle.disabled = !!this.busy || !available || (locked && !on);
      const auto = row.querySelector(".auto");
      auto.disabled = !!this.busy || !available || !this.items.has("auto" + n) ||
        get("auto" + n) === "unavailable" || automatic;
      auto.setAttribute("aria-pressed", String(automatic && available));
      const goal = row.querySelector(".goal");
      const pct = this.items.get("used" + n)?.attributes.light_goal_percent;
      goal.hidden = !Number.isInteger(pct) || !Number.isFinite(Number(get("used" + n)));
      if (!goal.hidden) {
        goal.querySelector("progress").value = pct;
        goal.querySelector("b").textContent = pct + "%";
      }
    }
    this.updateGraph();
  }

  async command(n, auto) {
    if (this.busy || !this.items) return;
    const entity = this.items.get((auto ? "auto" : "relay") + n);
    if (!entity) return;
    const error = this.find("#error");
    error.hidden = true;
    this.busy = true;
    this.render();
    try {
      await this.ha.callService(auto ? "button" : "switch",
        auto ? "press" : entity.state === "on" ? "turn_off" : "turn_on",
        {entity_id: entity.entity_id});
    } catch (e) {
      error.textContent = e.message || "Команда не подтверждена. Проверьте состояние лампы.";
      error.hidden = false;
    } finally {
      this.busy = false;
      this.render();
    }
  }

  async updateGraph() {
    const plot = this.find("#plot");
    if (!this.find("details").open || !this.items) {
      plot.replaceChildren();
      this.graphKey = undefined;
      return;
    }
    const entities = graphMetrics.map(([key]) => this.items.get(key)?.entity_id).filter(Boolean);
    if (!entities.length) {
      this.graphKey = undefined;
      plot.textContent = "Нет доступных показаний";
      return;
    }
    const key = entities.join(",");
    if (this.graphKey === key) {
      if (plot.firstElementChild) plot.firstElementChild.hass = this.ha;
      return;
    }
    this.graphKey = key;
    plot.textContent = "Загрузка…";
    try {
      const helpers = await window.loadCardHelpers();
      if (this.graphKey !== key) return;
      const card = helpers.createCardElement({type:"history-graph", hours_to_show:24, entities});
      card.hass = this.ha;
      plot.replaceChildren(card);
    } catch {
      plot.textContent = "Для просмотра истории нажмите на показание вверху.";
    }
  }
}

if (!customElements.get("lunny-sad-card")) {
  customElements.define("lunny-sad-card", LunnySadCard);
  window.customCards = window.customCards || [];
  window.customCards.push({type:"lunny-sad-card",name:"Лунный сад",preview:true,
    description:"Климат, освещение и управление двумя фитолампами"});
}
