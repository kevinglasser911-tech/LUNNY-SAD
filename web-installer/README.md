# Веб-прошивальщик LUNNY-SAD

Страница устанавливает **v18.3 beta** на **NodeMCU ESP8266** по USB с ESP Web Tools. Это не OTA; OTA доступно после первоначальной установки через панель самого контроллера.

## Публикация (один раз)

1. Откройте [Settings → Pages](https://github.com/kevinglasser911-tech/LUNNY-SAD/settings/pages).
2. В Build and deployment → Source выберите GitHub Actions.
3. Откройте [Publish USB web installer](https://github.com/kevinglasser911-tech/LUNNY-SAD/actions/workflows/web-installer.yml) и нажмите Run workflow, ветка main.
4. После успешного deploy откройте https://kevinglasser911-tech.github.io/LUNNY-SAD/.

Пока Pages не включён, сайт не опубликован. Сборка формирует также ZIP артефакт с HTML, манифестом и BIN. Его можно распаковать и запустить из папки командой `python -m http.server 8000`, затем открыть http://localhost:8000/ в Chrome/Edge. Интернет нужен для загрузки ESP Web Tools.

## Обновление предлагаемой версии

В workflow зафиксирован SHA прошивки v18.3 beta, которая проходит обязательную компиляцию и проверку JavaScript до публикации. Для следующей версии сначала проверьте сборку и устройство; затем обновите FIRMWARE_REF, версию manifest.json, проверку версии в workflow и надписи на странице. Не публикуйте личный wifi_config.h. Сборка NodeMCU имеет один BIN по адресу 0x0; ESP32 не поддерживается.

Стирание предлагается на выбор, не выполняется без выбора пользователя. Стендовая версия работает с открытой AP и не предназначена для постоянной эксплуатации без защиты. Реальная запись USB пока не проверена.

## Интерактивное демо

[Открыть демоверсию](https://kevinglasser911-tech.github.io/LUNNY-SAD/demo/). Она генерируется из HTML опубликованной прошивки, но использует виртуальный контроллер вместо сетевых запросов. Источник: `web-installer/demo/`; тесты: `node web-installer/demo/test-simulator.js`. В ходе публикации `build_demo.py` извлекает интерфейс из той же зафиксированной ревизии, что используется для BIN. Реальная запись прошивки и доступ к сети платы отсутствуют. Демо-копии JSON несовместимы с устройством.
