# 13 / plugins-host — extera_plugins, UI плагинов, загрузка/хуки, plugin trust

- **Репозиторий:** `MawGram-main`, HEAD `dc8eeca` (`Fix supporter gift visibility and add gift detail with shimmer`).
- **Зона:** `Telegram/SourceFiles/extera/extera_plugins.*`, `extera_plugins_ui.*`, `exd_plugin_guard.*`, `exd_plugin_webview.*`, `exd_plugin_porter.*`, `extera_plugin_trust.*`; Python-host `Telegram/SourceFiles/extera/python/{extera_host,exd_sandbox,exd_elyx,exd_runtime,exd_webview,metadata_parser,plugin_guard}.py`; trust-фиды в `extera_badges.cpp`.
- **Метод:** статическое чтение кода (read-only), без сборки и запуска приложения. Дополнительно 2026-12-19 проверены HTTP-ответы trust-фидов. Номера строк — по HEAD `dc8eeca`. Файлы `MawGram-main` не изменялись.
- **Дата:** 2026-12-19.

## Краткое резюме

Найдено **7 находок: 3 × P1 и 4 × P2**, P0 нет. Наиболее существенны две проблемы безопасности и одна проблема загрузки:

- **P1, sandbox boundary:** проверки пути и утечки секретов в `wrap_native`/`payload_of` сравнивают тип через `is` (`type(x) is str`), поэтому `class S(str)` проходит в C++ (`PyArg_ParseTuple`), но полностью выпадает из sandbox-проверок. Это позволяет читать защищённые файлы через `send_media` и обходить leak-сканер `send_message`.
- **P1, plugin trust:** встроенный магазин `@exDesktopPlugins` помечает **любой** скачанный оттуда файл как `trusted` и сразу добавляет его хэш в локальный whitelist, хотя канал не входит в `TrustedSources`; после этого guard понижает `HIGH` до `MEDIUM`. Дополнительно доверяется уже лежащему в `%TEMP%` файлу без сверки с документом.
- **P1, загрузка:** `HasInstalledPluginFiles()` учитывает только `*.py` и `*.plugin`; если установлены только Elyx-плагины (`.elyx`/`.eaf`), после перезапуска Python-хост не стартует, `list` пуст, хуки и события не работают.
- **P2:** guard при ошибке сканирования **не блокирует** кнопку установки; trust-фиды ходят в `metawka/MawGram` (404) вместо `mawwki/MawGram`; между проверкой файла и добавлением его в trusted-список есть TOCTOU; DNS rebinding обходит запрос доступа к локальной сети.

## Таблица находок

| ID | P | Где (файл:строка) | Причина | Минимальный фикс |
|---|---|---|---|---|
| PH-1 | **P1** | `extera/python/exd_sandbox.py:1782-1808`, `:2007-2027`; `extera/extera_plugins.cpp:1879-1940`, `:2025-2065` | `wrap_native` и `payload_of` проверяют только точный `str`/`bytes`; подкласс `str` проходит `PyArg_ParseTuple("s")` в C++, но не проверяется ни `deny_path`, ни `leak_check`. | В `wrap_native` получать путь через `path_of()`/`text_of()`, в `payload_of` использовать `isinstance`; проверять путь и содержимое повторно в C++ после разбора аргументов. |
| PH-2 | **P1** | `extera/extera_plugins_ui.cpp:6418-6437`, `:6471-6477`, `:3754-3756`; `extera_plugin_trust.cpp:248-267`; `badges.json:234-245` | Магазин `@exDesktopPlugins` не входит в trusted-источники, но `ShowInstallBox(..., true)` вызывает `trust` и запускает guard уже с `is_trusted=true`; guard понижает `HIGH` до `MEDIUM`. | Не считать магазин trusted по факту скачивания; либо добавить канал в аудируемые источники и проверять SHA-256/подпись, либо не вызывать `trust` и не понижать вердикт guard. |
| PH-3 | **P1** | `extera/extera_plugins.cpp:1047-1059`, `:2492-2496`; `extera/python/exd_elyx.py:16`, `:29-36`; `extera/python/extera_host.py:544-546`, `:1510-1514` | `HasInstalledPluginFiles()` ищет только `*.py`/`*.plugin`, а Elyx устанавливается как `.elyx`/`.eaf`; при Elyx-only наборе `Start()` не поднимает хост после перезапуска. | Расширить проверку до всех форматов (`IsPluginFile`/`exd_elyx.EXTENSIONS`, включая `.zip`) либо не гейтить запуск хоста по имени файла, когда `plugins_enabled=true`. |
| PH-4 | P2 | `extera/extera_plugins_ui.cpp:3222-3234`, `:3021-3029`; `exd_plugin_guard.cpp:925-932` | При `report.ok == false` выражение `high = report.ok && ...` даёт `false`, затем `setDisabled(high)` снова включает установку. Ошибка проверки трактуется как разрешение. | При `!report.ok` блокировать install, показывать «проверка не удалась» и кнопку повтора; gate установки хранить отдельным `guardPassed`, а не только `high`. |
| PH-5 | P2 | `extera/extera_badges.cpp:249-255`, `:267-283`, `:415-416`, `:433-454`, `:625-635`; `AGENTS.md:9` | `FileRequest`/`RefreshOwnFromRepo` читают `trusted_hashes.json` и `badges.json` из чужого `metawka/MawGram`; официальный remote и файл в корне — `mawwki/MawGram`. На 2026-12-19 URL `metawka/MawGram` отдают 404. | Заменить `metawka/MawGram` на `mawwki/MawGram`; читать `trusted_hashes.json` из комплекта как offline-baseline; логировать/проверять успешность обновления фида. |
| PH-6 | P2 | `extera_plugin_trust.cpp:306-318`; `extera/extera_plugins.cpp:2456-2460`; `extera/extera_plugins_ui.cpp:3765-3772`; `extera/python/extera_host.py:1639-1643` | `Verify()` хэширует `path` в начале, а после асинхронного поиска (до 30 с) колбэк вызывает `trust` по тому же пути; `_trust` заново хэширует уже текущий файл. Подмена файла в окне проверки делает доверенными новые байты. | Возвращать из `Verify()` проверенный SHA-256 и передавать его в `trust`; проверять/фиксировать хэш скопированного target, а не повторно доверять пути. |
| PH-7 | P2 | `extera/python/exd_sandbox.py:971-981`, `:1042-1089`, `:1464-1479`, `:1431-1435` | `check_net` проверяет локальность только по исходному hostname; `remember_ips`/`allowed_ips` объявлены, но не используются. Публичный домен, резолвящийся в `127.0.0.1`, проходит без запроса. | Резолвить имя до разрешения и проверять все полученные IP; блокировать/спрашивать private/loopback после резолва, проверять фактический peer при connect. |

## Детали по находкам

### PH-1 (P1). Подкласс `str` обходит path-check и leak-check sandbox

**Где:** `Telegram/SourceFiles/extera/python/exd_sandbox.py:1782-1808`, `:2007-2027`, `:2101-2103`; `Telegram/SourceFiles/extera/extera_plugins.cpp:1406-1420`, `:1879-1940`, `:2025-2065`.

В `wrap_native` проверка пути выполняется так:

```python
if path_index is not None and _len(args) > path_index and _type(args[path_index]) is _str:
    verdict = deny_path(owner, args[path_index], False, False)
```

`_type(...) is _str` истинно только для точного `str`, а не для подкласса. Далее вызывается `leak_check(owner, _list(args), target_of(args))`, но `payload_of` устроен так же: `kind is _str` / `kind is _bytes` (строки 1785-1792). Для подкласса `payload_of` возвращает `None`, поэтому аргумент исчезает из сканируемого payload.

При этом C++ разбирает аргументы через `PyArg_ParseTuple(..., "LssssLp", ...)` (`NativeSendMedia`, строка 1887), `"LssL"` (`NativeSendMessage`, строка 1411), `"ss"` (`NativeSendRawRequest`, строка 2028). Формат `s` принимает Unicode-подкласс; в C++ нет повторной проверки пути для `send_media` и нет проверки содержимого файла.

**Сценарий (плагин):**

```python
import _extera
class S(str):
    pass

# 1) обход «доступ к папке/файлу» и загрузка защищённого файла
_extera.send_media(dialog_id, "document", S(r"C:\...\tdata\...\key"), "", "[]", 0, False)
# 2) обход leak-сканера для текста/секретов
_extera.send_message(dialog_id, S(secret_text), "[]", 0)
```

`send_media` в `wrap_native` регистрируется с `path_index=2` (`exd_sandbox.py:2101-2103`), но из-за подкласса не доходит до `deny_path`. `leak_check` также не видит ни путь, ни текст-подкласс. В результате плагин может заставить хост прочитать файлы, которые sandbox относит к protected/hard, и отправить их через активную сессию; leak-сканер секретов (MTP-ключи, коды входа, телефоны) для таких аргументов не срабатывает.

**Минимальный фикс:** нормализовать аргументы через уже имеющиеся `path_of()`/`text_of()` (включая bytes-подклассы), а `payload_of` переписать на `isinstance(value, str)`, `isinstance(value, (bytes, bytearray, memoryview))`; дополнительно повторить проверку пути и `leak_check` в C++ уже после `PyArg_ParseTuple` (`QString pathValue`, `QString textValue`), чтобы граница не зависела от Python-типа.

**Уверенность:** высокая.

### PH-2 (P1). Встроенный магазин раздаёт `trusted` плагинам из канала вне trust-списка

**Где:** `Telegram/SourceFiles/extera/extera_plugins_ui.cpp:6418-6437`, `:6471-6477`, `:3754-3756`; `Telegram/SourceFiles/extera/extera_plugin_trust.cpp:248-267`; `badges.json:234-245`; `Telegram/SourceFiles/extera/exd_plugin_guard.cpp:1008-1015`.

Магазин жёстко привязан к `@exDesktopPlugins` (`extera_plugins_ui.cpp:6261-6264`, `:6902-6910`). После скачивания (или если файл уже лежит в `%TEMP%/mawgram_store`, строки 6435-6437) вызывается:

```cpp
ShowInstallBox(controller, path, true);
```

`trusted=true` означает в `ShowInstallBox` немедленный `Call("trust", {path})` и `ShowGuarded(..., true)` (строки 3754-3756). `trust` в Python-host (`extera_host.py:1639-1643`) добавляет SHA-256 файла в локальный `_trusted_hashes`.

Однако `@exDesktopPlugins` **не входит** в trusted-источники: `PluginTrust::Sources()` содержит только `exteraPluginsSup` (2189715950), `MawGramPlugins` (3914431400) и записи из удалённого `badges.json`; в текущем `badges.json:234-245` только эти два канала. Значит, `IsTrustedSource` для магазина ложен, `PluginTrust::Verify` для него не вызывается, а метка «проверенный источник» в UI ложна.

Дальше срабатывает guard: при `plugins_guard == 0` (`AutoOnInstall()`), `Scan` получает `is_trusted == true` и выполняет:

```cpp
if (result.level == u"high"_q && !verdict && !hasCriticalStatic && trusted) {
    result.level = u"medium"_q;
    result.score = std::max(result.score, 50);
}
```

То есть высокий статический вердикт для плагина из магазина понижается до среднего, а кнопка установки остаётся доступной. Плюс `IsTrustedHash`/`is_trusted` сохраняются на будущее, так что последующие ручные проверки тоже увидят «доверенный» файл.

Отдельно: ветка `installStoreItem` (6435-6437) принимает уже существующий непустой файл по предсказуемому пути `%TEMP%/mawgram_store/<postId>_<filename>` и также вызывает `ShowInstallBox(..., true)` без сверки с `DocumentData`/ожидаемым хэшем. Подмена локального временного файла тоже становится «доверенной».

**Минимальный фикс:** не помечать магазин trusted по источнику скачивания. Либо (а) добавить ID `@exDesktopPlugins` в `TrustedSources` и всё равно проверять SHA-256/подпись скачанного файла, либо (б) передавать в `ShowInstallBox` `trusted=false` и запускать обычный `PluginTrust::Verify`/guard; убрать понижение `HIGH → MEDIUM` для магазина до появления криптографически проверенного хэша. Для кэшированного `%TEMP%`-файла сверять хэш с `document` до `trust`.

**Уверенность:** высокая.

### PH-3 (P1). Elyx-only набор плагинов не поднимает Python-хост после перезапуска

**Где:** `Telegram/SourceFiles/extera/extera_plugins.cpp:1047-1059`, `:2492-2496`, `:2633-2645`; `Telegram/SourceFiles/extera/python/exd_elyx.py:16`, `:29-36`; `Telegram/SourceFiles/extera/python/extera_host.py:544-546`, `:1510-1514`.

`HasInstalledPluginFiles()` смотрит только:

```cpp
cached = dir.exists() && !dir.entryList(
    QStringList{ u"*.py"_q, u"*.plugin"_q },
    QDir::Files).isEmpty();
```

При этом Elyx-плагины поддерживаются: `exd_elyx.py:16` содержит `(".elyx.zip", ".eaf.zip", ".elyx", ".eaf")`, `_install` (`extera_host.py:1510-1514`) сохраняет их как `<id>.elyx`/`<id>.eaf`, а `load_all()` (`extera_host.py:544-546`) грузит их через `exd_elyx.is_elyx`.

`Start()` при `!HasInstalledPluginFiles()` и `!forceStart` выходит из инициализации (строки 2492-2496). `Call()` автоматически поднимает хост только для `install`/`set_enabled`/`HasInstalledPluginFiles` (2638-2641); обычный `list` при открытии окна плагинов не запускает хост.

**Сценарий:** пользователь установил один `.elyx` (или `.eaf`) плагин, перезапустил MawGram. `HasInstalledPluginFiles()` = `false`; `Start()` возвращается до `InitInterpreter`/`Call("init")`. Окно плагинов показывает пустой список, хуки новых сообщений/экранов и события не вызываются, плагин фактически исчез. Если установлен хотя бы один `.plugin`/`.py`, баг не проявляется.

**Минимальный фикс:** единый предикат наличия плагинов использовать в `HasInstalledPluginFiles`, `IsPluginFile` и `load_all`, включив `.elyx`, `.eaf`, `.elyx.zip`, `.eaf.zip`; либо запускать runtime при `plugins_enabled` независимо от эвристики. Также перестать кэшировать отрицательный результат на 10 с, который может отбрасывать первые события сразу после установки.

**Уверенность:** высокая.

### PH-4 (P2). Ошибка guard-сканирования разблокирует установку

**Где:** `Telegram/SourceFiles/extera/extera_plugins_ui.cpp:3217-3235`, `:3021-3029`; `Telegram/SourceFiles/extera/exd_plugin_guard.cpp:920-932`.

В `startGuard` после асинхронного `Exd::PluginGuard::Scan`:

```cpp
const auto high = report.ok && (report.level == u"high"_q);
...
if (*installButton) {
    (*installButton)->setDisabled(high);
    *installText = high ? ... : exists ? ... : ...;
}
```

При `report.ok == false` (например, `Call("guard_scan")` вернул пусто, Python-модуль упал, файл исчез/нечитаем) `high` равно `false`, поэтому `setDisabled(false)` снова включает кнопку «Установить». При этом `FillGuardSummary` (строки 3021-3029) лишь показывает «Проверка не удалась»; запрета установки нет.

**Минимальный фикс:** считать отсутствие валидного отчёта блокирующим состоянием: `if (!report.ok) { disable install; set text "Проверка не удалась"; return; }`. В обработчике клика дополнительно проверять флаг `guardPassed == true`; предусмотреть кнопку «Проверить снова», а не разрешать установку.

**Уверенность:** высокая (код-путь; вероятность наступления зависит от ошибки/сбоя сканера).

### PH-5 (P2). Trust-фиды загрузки плагинов смотрят в `metawka/MawGram` и не обновляются

**Где:** `Telegram/SourceFiles/extera/extera_badges.cpp:249-255`, `:267-283`, `:415-416`, `:433-454`, `:619-643`; `AGENTS.md:9`.

`FileRequest` строит URL так:

```cpp
? u"https://api.github.com/repos/metawka/MawGram/contents/" + name + u"?ref=main"
: u"https://raw.githubusercontent.com/metawka/MawGram/main/" + name
```

`RefreshHashes` загружает оттуда `trusted_hashes.json`; `RefreshOwn` сначала пробует `https://github.com/mawwki/MawGram/api/badges/`, а при неудаче уходит в `RefreshOwnFromRepo` → снова `FileRequest` с `metawka/MawGram` для `badges.json`. `StartBadges()` читает только локальный кэш `tdata/exd_trusted_hashes.json`/`tdata/exd_badges.json`; `trusted_hashes.json` из корня репозитория напрямую не читается.

Официальный remote — `mawwki/MawGram` (`git remote -v`, README, `AGENTS.md:9`), и именно там `trusted_hashes.json` доступен (HTTP 200). При проверке 2026-12-19 URL `raw.githubusercontent.com/metawka/MawGram/main/trusted_hashes.json` и `.../badges.json` вернули 404, а `api.github.com/repos/metawka/MawGram/contents/trusted_hashes.json?ref=main` — 404. На чистой установке `Hashes()`/`TrustedSources()` остаются пустыми: работают только два зашитых канала, а весь hash-allowlist, включая проверку через `Extera::IsTrustedHash` в guard, отключён. Кэш от старой версии может маскировать проблему.

**Минимальный фикс:** заменить `metawka/MawGram` на `mawwki/MawGram` в `FileRequest` и `RefreshOwnFromRepo`; читать прилагаемый `trusted_hashes.json` как offline-baseline; проверять непустой результат/логировать ошибки обновления. Если `metawka/MawGram` должен быть зеркалом — синхронизировать его, но это всё равно отдельная trust-точка, которую нужно явно документировать/подписывать.

**Уверенность:** высокая (404 проверен; код-путь статически однозначен).

### PH-6 (P2). TOCTOU между хэшированием плагина и добавлением его в trusted

**Где:** `Telegram/SourceFiles/extera/extera_plugin_trust.cpp:306-318`; `Telegram/SourceFiles/extera/extera_plugins.cpp:2456-2460`; `Telegram/SourceFiles/extera/extera_plugins_ui.cpp:3765-3772`; `Telegram/SourceFiles/extera/python/extera_host.py:1639-1643`.

`PluginTrust::Verify` вычисляет `state->hash = Sha256(path)` и `state->size = info.size()` в самом начале, затем асинхронно ищет документ в доверенных каналах (таймаут 30 с). Колбэк возвращает только `bool`. И UI-установка (`ShowInstallBox`), и фоновая `VerifyInstalledPlugins` после `ok` делают:

```cpp
Call(u"trust"_q, QJsonObject{ { u"path"_q, path } });
```

`_trust` в host при отсутствии `hash` заново вычисляет `file_sha256(path)` — уже текущего файла. Если файл подменён между первым хэшированием и завершением сетевого поиска (а затем ещё раз до `_install`, который копирует path), доверенным становится новый, никогда не проверенный SHA-256.

**Минимальный фикс:** возвращать подтверждённый SHA-256 из `Verify` и передавать его в `trust`; в `_trust` принимать только явный digest, проверяя, что текущий файл ему соответствует (или сразу устанавливать байты, для которых он вычислен). После копирования в `tdata/plugins/plugins` считать SHA-256 target и сверять с подтверждённым digest; иначе установку отклонять.

**Уверенность:** высокая (окно TOCTOU до 30 с, но нужен локальный доступ на запись к source path).

### PH-7 (P2). DNS rebinding обходит запрос доступа к локальной сети

**Где:** `Telegram/SourceFiles/extera/python/exd_sandbox.py:971-981`, `:1042-1089`, `:1431-1435`, `:1464-1479`, `:486`.

`check_net` определяет локальность по строке hostname (`is_local(name)`), а затем для публичного TCP-хоста сразу разрешает соединение (строки 1069-1070). Функция `remember_ips()` и словарь `allowed_ips` объявлены (строки 971-981, 486), но `remember_ips` нигде не вызывается, а `allowed_ips` только очищается при revoke (`:1585`).

При `socket.connect(("rebind.attacker.tld", 80))` audit-событие содержит **исходное имя** (в CPython 3.12 проверено: `('example.com', 443)`); `check_net` видит не-local имя и не спрашивает пользователя. Резолвинг происходит уже после проверки; если DNS вернёт `127.0.0.1` или `192.168.*`, плагин без запроса попадёт в локальный сервис. То же относится к `getaddrinfo`, `urllib.Request`/`http.client.connect` и UDP-ветке.

**Минимальный фикс:** в `check_net` резолвить адрес (с учётом уже полученного allow/deny) и проверять все возвращённые IP на private/loopback; для уже разрешённого домена сохранять разрешённые IP в `allowed_ips` и при `socket.connect` сверять фактический peer. Для DNS-rebinding-защиты проверять peer после подключения либо использовать `getaddrinfo` с фильтрацией и подключаться по проверенному IP.

**Уверенность:** высокая (механизм и audit-аргументы проверены; для эксплуатации нужен домен плагина).

## Что проверено

- **Загрузка/жизненный цикл:** `Start`/`Shutdown`/`Call`, deferred-start, `HasInstalledPluginFiles`, `VerifyInstalledPlugins`, `IsPluginFile`, установка/удаление/reload, `load_all`, `_activate`/`_deactivate`, metadata/ID validation, Elyx-загрузчик.
- **Trust:** `PluginTrust::Sources/Verify/VerifyForward`, `Sha256`, таймауты/отмена запросов, trusted hash-фид, `extera_badges.cpp` (URL, кэш, загрузка `badges.json`/`trusted_hashes.json`), `badges.json`/`trusted_hashes.json` в корне.
- **Guard:** режимы `Mode`/`AutoOnInstall`, `Scan`, `Arbitrate`, `Score`, `IsBlocked/MarkBlocked/Unblock`, понижение `HIGH` для trusted, UI-флоу проверки и ошибок (включая `ShowInstallBoxResolved`, `FillGuardSummary`).
- **UI плагинов:** список/карточки, вкладки/фильтры, сортировка, pin, permissions/journal, install/update, окно магазина, сеточные layout (`PwGrid`, `PwStoreGrid`), окно настроек движка, `ShowPluginsWindow`, удаление, guard/porter hooks.
- **Магазин:** загрузка истории `@exDesktopPlugins`, парсинг карточек, кэш `%TEMP%/mawgram_store`, передача `trusted=true`, состояние `installed`.
- **Sandbox (Python):** `exd_sandbox.install`, path normalization/classify, permission gates, `open`/`os`/`shutil`/`sqlite3`/network audit handlers, leak scanner (`payload_of`, `views_of`, `detect`), native wrappers, thread owner/ticket, удаление `sbx_*` из `_extera`, owner scope webview/hooks.
- **Хуки и данные:** send hook (`_send_hook`), menu/settings hooks, UI hooks (`_ui_hook`, `UiHookAvatar`, generation/caches), events/recent history, `RefreshSecrets`/login-code regex, compose fields, webview `Open/Eval/Close/Owns` и `_windows`, `import_settings`/owner scope, `_PluginModuleFinder`.
- **Дополнительно:** `exd_plugin_webview.cpp` (owner-scoped eval/close, CSP, navigation policy), `exd_plugin_porter.cpp` (просмотрены точки запуска/сохранения; отдельных P0/P1 не выделено), `plugin_guard.py`/`capability_scan` (fail-path/исключения), `exd_android.py` engine shims, `exd_webview.py`, `metadata_parser.py`, `requirements_installer.py`.

**Ограничения:** сборка, запуск приложения и динамическая эксплуатация плагинов не выполнялись; выводы статические. Внешняя проверка ограничена HTTP-статусами trust-фидов 2026-12-19. Приоритеты и эксплуатационные сценарии следует подтвердить тестами после исправлений.
