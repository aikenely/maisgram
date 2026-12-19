# MAW_REBRAND_PLAN — ребренд `extera` / `exd` / `ayu` → `maw` (Desktop)

**Дата:** 2026-12-19 · **Репозиторий:** `MawGram-main` @ `b66ac66` (ветка `main`), `Telegram/lib_ui` @ `d280151` · **Файлов в репо:** 9697
**Область:** Desktop-клиент (`Telegram/`), **без plugin subsystem**.
**Статус:** read-only аудит; единственный записанный файл — этот документ. Все числа сняты с `HEAD` (рабочее дерево содержит чужую правку `maw_video_bg.cpp`, в аудит не входит).

---

## 0. Итог

Целевые имена: бренд **MawGram**, пространство имён **`Maw`**, префикс **`maw_`**, языковые ключи **`lng_maw_*`**, каталог `Telegram/SourceFiles/maw/`, ресурсы `Telegram/Resources/icons/maw/`. Legacy-префиксы `extera_*` / `exd_*` / `Extera::` / `Exd*` / `ayu_*` в новом коде не используются. Плагины (включая их API, Python-runtime, бренд и данные) заморожены и остаются в старом пространстве имён.

### Ключевые числа

| Объект | Legacy | Уже `maw` | Коллизии при прямом маппинге |
|---|---|---|---|
| Файлы с legacy-токенами (весь репо) | 383 | — | 93 файла — вне области (плагины/доки) |
| Файлы в non-plugin code scope | **290** | — | — |
| Конфиг-ключи в `Defaults()` | **30** (13 `ayu_*` + 17 `exd_*`) | 86 `maw_*` | **0** |
| Языковые ключи `lang.strings` | **1294** (919 `lng_exd_*` + 375 `lng_extera_*`) | 30 `lng_maw_*` | 4 (все разрешены, §3) |
| C++-файлы в `SourceFiles/extera` (верхний уровень) | 64 к переименованию (42 `extera_*` + 22 `exd_*`) | 27 `maw_*` | 0 (проверено по basename) |
| `namespace Extera` / `Extera::` | 114 блоков / 1323 использования в 178 файлах | 58 `namespace Maw`, 14 подпространств | 0 (подпространства не пересекаются) |
| `#include "extera/..."` | 537 строк в 200 файлах | — | 0 |
| `Exd*`/`exd*` идентификаторы (core scope) | 84 Pascal + 618 camel вхождений | — | 0 известных |
| `Telegram/lib_ui` (отдельный репо) | 17 файлов, ~14 `Exd*`/`exd*` имён | `maw_` в 2 файлах | 0 известных |

### Порядок работ (expand → migrate → contract)

1. **Этап 0 — baseline:** тег/коммит, allowlist исключений, grep-guard, фикстуры конфигов.
2. **Этап 1 — только плоскость данных (релиз R1):** `Defaults()` → `maw_*`; `LegacyKeyMap` + резолвинг старых имён; `tdata/extera.json` → `tdata/maw.json`; dual-read `exd_install.conf`; старые call sites ещё пишут `ayu_*`/`exd_*`, но через alias попадают в новые ключи. Исходный `extera.json` не изменяется.
3. **Этап 2 — имена в коде (R2):** `namespace Extera` → `Maw` (shared-символы), 64 файла + `settings_extera.*`, `Exd*`/`exd*` → `Maw*`/`maw*`, CMake. Для плагинов — compat-alias `namespace Extera { using namespace Maw; }` и механическое обновление include-путей.
4. **Этап 3 — язык (R3):** 917 простых переименований `lng_*` → `lng_maw_*`, 4 коллизии по §3, RU-таблица, 373 plugin-ключа остаются алиасами.
5. **Этап 4 — файлы/каталоги/упаковка/доки (R4):** `SourceFiles/extera` → `maw`, `icons/extera` → `icons/maw`, installer/update/keep-lists, deep-link алиасы, README/AGENTS, пользовательские строки.
6. **Этап 5 — cleanup:** удаление legacy-alias'ов и migration-кода после 2 стабильных релизов, CI-guard.

Ориентир: **8–12 dev-days** + прогоны сборки/тестов; 4 релиза (R1–R4) и cleanup R5.

---

## 1. Границы и правила

### 1.1 Входит в ребренд

- Идентификаторы C++: пространство `Extera` → `Maw` (shared), `Exd*`/`exd*` → `Maw*`/`maw*`, camel-члены `extera*` (напр. `Data::Session::exteraRefreshAllViews`, `exteraReapplyPremiumEmoji`), enum'ы `Settings::ExteraId`/`Extera*Id`, имена файлов `extera_*`/`exd_*`, `settings_extera.*`, каталог `SourceFiles/extera/`.
- Конфиг: 30 legacy-ключей → `maw_*`; файл `tdata/extera.json` → `tdata/maw.json`; `exd_install.conf`/`ayu=`; маркеры миграции; presets и cloud-sync ключи.
- Язык: `lng_exd_*`/`lng_extera_*` → `lng_maw_*` (кроме plugin-зависимых, см. 1.2); RU-таблица `extera_lang.cpp`.
- Ресурсы/пути/данные: `Resources/icons/extera`, `tdata/exd_*`, `exd_crashes`, `exd_install.conf`.
- Сборка/установка/доки: `Telegram/CMakeLists.txt`, `Telegram/cmake/td_lang.cmake`, `Telegram/build/setup.iss`, `install.sh`, `packaging/**`, `extera_update.cpp` keep-list, README/AGENTS/changelog.
- Пользовательские строки с legacy-брендом: «AyuGram features», «exteraGram developer/SDK», текст про `exd_crashes`, заголовок настроек и т.п.

### 1.2 Исключено (заморожено)

**Plugin subsystem — не переименовывать:**

- `Telegram/SourceFiles/extera/extera_plugins*.{cpp,h}`, `extera_plugins_ui.*`, `extera_plugin_trust.*`, `exd_plugin_guard.*`, `exd_plugin_porter.*`, `exd_plugin_webview.*`, `exd_port_bar.*` (14 C++-файлов);
- `Telegram/SourceFiles/extera/python/**` (103 файла python/tgws runtime, включая `extera_utils`, `tgws_lib`);
- `tests/test_extera_plugins.cpp`, `docs/sdk/**`, `docs/sdk/mawgram-plugins-skill.md`, `trusted_hashes.json`, `badges.json`;
- plugin API/бренд: `Extera::Plugins`, `Extera::PluginTrust`, `Extera::PluginWeb`, имена `exd_plugin*`, `extera_plugins*`, канал `@exDesktopPlugins`, `exteraGram SDK`, python-пакет `python/extera` и runtime-пути `python/extera`, `python/tgws` (их нельзя переименовывать даже при переносе `SourceFiles/extera` — CMake копирует в `python/extera`, плагины импортируют `extera`);
- plugin-данные: `tdata/plugins/`, `tdata/plugin_guard/`, `tdata/exd_plugin_icons/`, `tdata/exd_port_logs/`, `plugins/`, `tdata/exd_port_*`;
- plugin-зависимые языковые ключи: **373** ключа, на которые ссылаются plugin-файлы (см. §2.4), и plugin-брендовые ключи (`lng_exd_plugins_engine`, `lng_exd_plugin_*`, `lng_exd_plugins_*`, `lng_extera_plugins*`).

**Атрибуция — сохранить:** `AyuGram`/`AyuGram Desktop`, `exDesktop`, `exteraGram` в README/credits/лицензиях, внешние ссылки (`github.com/AyuGram/AyuGramDesktop`, `github.com/exteraSquad/exteraGram`), `changelog.txt` (история), `docs/readme/*.svg` credits, `tools/generate_readme_svgs.py` (генератор credits). Это не бренд продукта, а обязательная атрибуция GPL-проектов. Не трогать `exteraGram` URL и `@exDesktopPlugins`.

**Разрешённое механическое исключение:** если каталог `SourceFiles/extera` переносится в `maw`, в plugin-файлах меняются только строки `#include "extera/..."` (31 шт.) и, при необходимости, подключается compat-header. Имена файлов, API и содержимое plugin-кода не ребрендятся.

### 1.3 Матрица переименований

| Было | Стало |
|---|---|
| `namespace Extera`, `Extera::X` (shared) | `namespace Maw`, `Maw::X` |
| `Extera::Plugins`, `PluginTrust`, `PluginWeb` | **без изменений** (plugin-owned) |
| файлы `extera_*.{cpp,h}`, `exd_*.{cpp,h}` (non-plugin) | `maw_*.{cpp,h}` |
| `settings/sections/settings_extera.{cpp,h}` | `settings/sections/settings_maw.{cpp,h}` |
| `Telegram/SourceFiles/extera/` | `Telegram/SourceFiles/maw/` (этап 4) |
| `ExdFoo`, `exdFoo` (non-plugin) | `MawFoo`, `mawFoo` |
| `extera_bar`, `exd_bar`, `ayu_bar` (config) | `maw_bar` |
| `lng_exd_bar`, `lng_extera_bar` | `lng_maw_bar` (кроме plugin-алиасов и 4 коллизий) |
| `Telegram/Resources/icons/extera/` | `Telegram/Resources/icons/maw/` |
| бренд в UI | `MawGram` (уже используется в большинстве мест) |

---

## 2. Инвентаризация (baseline)

### 2.1 Токены

Сырые вхождения (важно: включают таблицы языков и строки; это не список переименований):

| Токен | Весь репо (383 файла) | Non-plugin code scope (290 файлов) |
|---|---:|---:|
| `extera` | 3765 | 2871 |
| `Extera` | 1617 | 1486 |
| `exd_` | 3782 | 2800 |
| `Exd[A-Z]` | 102 | 84 |
| `exd[A-Z]` | 661 | 618 |
| `ayu_` | 139 | 132 |
| `AyuGram` / `Ayu` | 68 | 11 |
| отдельное слово `ayu` | 15 | 11 |

Вне области — **93** файла: 118 plugin-файлов (14 C++ + 103 python/tgws + 1 test) и доки/скрипты/credits. В scope 290 файлов: 208 — интеграция в `SourceFiles` (в основном `Extera::`/include), 69 — ядро `SourceFiles/extera` (из них 64 переименовать, 5 `maw_*` правятся только по содержимому), 6 — ресурсы/языки, 3 — build, 4 — install/packaging/gitignore.

### 2.2 Код и файлы

- `Telegram/SourceFiles/extera`: **208** tracked-файлов. Верхний уровень — **105** C++: 27 уже `maw_*`, 14 plugin, **64 legacy** к переименованию (42 `extera_*` + 22 `exd_*`). 103 файла — `python/` + `tgws/` (plugin runtime, не трогаем).
- Дополнительно: `settings/sections/settings_extera.{cpp,h}` → `settings_maw.*` (файл содержит 538 `extera` и 348 `exd_`).
- 114 блоков `namespace Extera`; **1323** `Extera::` в **178** файлах (166 — non-plugin). Подпространства `Extera`: AppIcon, Changelog, FullPlayer, Md3, Navigation, PdfViewer, Plugins, PluginTrust, PluginWeb, RoundVideo, Streamer, SupporterGifts, Update, Views, WsProxy. `Maw`: Bass, Glass, LiteGram, LiveWallpapers, Media, Motion, MusicIsland, Onboarding, Optimization, Presets, QuickChatsBar, SideRail, TypingAnim, VideoBg. **Пересечение = ∅.**
- `Exd*`/`exd*` (core): 84 Pascal + 618 camel. Примеры: `ExdSetupFieldCard`, `ExdFloodBar`, `ExdFloodHead`, `ExdFavoritesSetId`, `ExdCollapsed`, `ExdSyncDateText`, `ExdSpring` (в lib_ui `anim::exdSpring`). Переименование — только по границам идентификаторов, не regex по строкам.
- **537** `#include "extera/..."` в **200** файлах (из них 31 — в plugin-файлах). При переносе каталога на этапе 4 обновляются все; plugin-строки — механически.
- Верхнеуровневых `Maw::`-символов, конфликтующих с `Extera`-символами (`Bool`, `Int`, `String`, `Config`, `Update`, `AppIcon`, `Views`, …), нет: `namespace Maw {` верхнего уровня содержит только `EffectiveApiId`/`EffectiveApiHash` (`maw_api_credentials.h`). `Maw::Config`/`Maw::Bool`/… сейчас не существуют — коллизии нет.
- **lib_ui** (отдельный git-репозиторий, submodule `Telegram/lib_ui` @ `d280151`): 17 файлов с `Exd*`/`exd*`, ~14 имён (`ExdEmphasized` 23, `ExdSpring` 9, `exdPill` 5, `exdPillRect` 5, `exdOverAnimation` 4, `exdRadius` 4, `ExdRoundShadow` 4, `exdUpdateCorners` 4, `ExdPaintBoxShadow` 4, `exdSettingsHoverDuration` 3, `exdScaled` 3, `exdMargins` 2, `ExdGrabBox` 2, `exdSlideAxisShift` 1). `extera`/`exd_`/`ayu` там нет. Порядок по AGENTS: сначала коммит/пуш `lib_ui` (`mawwki`), затем bump submodule-указателя. `Maw*` в lib_ui уже есть `MawAnimIntensity` и `MawGram` — с целевыми именами не совпадают (проверить скриптом перед PR).
- Каталог `SourceFiles/maw` и `Resources/icons/maw` не существуют — коллизий путей нет.

### 2.3 Конфиг

- `Defaults()` — **328** ключей: 13 `ayu_*`, 17 `exd_*`, 86 `maw_*`, 212 прочих. Прямой маппинг `ayu_*`/`exd_*` → `maw_*` конфликтов с существующими 86 `maw_*` **не даёт**.
- 30 legacy-ключей и их значения по умолчанию — полный список в §4.1.
- Литеральных ссылок на 30 legacy-ключей — **308** в **32** файлах (крупнейшие: `settings_extera.cpp`, `extera_config.cpp`, `maw_presets_store.cpp`, `exd_update_box.cpp`, `exd_settings_sync.cpp`, `exd_safety.cpp`, `extera_update.cpp`; интеграция — `info_profile_pills.cpp`, `history_item.cpp`, `ui_integration.cpp`, `tray.cpp`, `data_peer_values.cpp`, `integration_win.cpp`, `window_main_menu.cpp`, `extera_navigation.cpp`, `exd_radar.cpp`, `exd_message_shot.cpp`, `maw_onboarding.cpp`).
- Файл конфига фактически: `cWorkingDir() + "tdata/extera.json"` (`extera_config.cpp:385`; `setWorkingDir(cWorkingDir())` в `core/application.cpp:218`). **В доках устаревшее имя `extera_config.json`** — в коде такого пути нет.
- `install_conf`: default `ayu=0`; installer пишет `exd_install.conf` (`setup.iss:245,247`, `install.sh:274`); приложение читает `exd_install.conf` из `cExeDir()` и `psAppDataPath()` (`application.cpp:221-222`).
- Маркеры миграции в `load()`: `migrated_local_premium`, `maw_migrated_ws_proxy_06`, `maw_migrated_ai_opencode_068`, `maw_migrated_rail_ai_068`, `migrated_ayu_keep_deleted`; вывод `ghost_*` из `ayu_features && ayu_ghost && ayu_ghost_*` (строки 458–479). Все они должны быть переписаны на новые имена и выполняться **после** переноса legacy-ключей.
- `maw_presets_store.cpp` хардкодит `ayu_*`/`exd_*` в списке допустимых ключей, дефолтном пресете, `addIfChanged`, проверке конфликтов и комментариях; `exd_settings_sync.cpp` фильтрует ключи по префиксу `exd_sync_` и пишет `tdata/exd_presets.json`, тогда как новый presets-store пишет `tdata/maw_presets_catalog.json` — это **два разных** файла, оба надо учесть.

### 2.4 Язык

- `Telegram/Resources/langs/lang.strings`: 9934 ключа, из них **1294 legacy**: 919 `lng_exd_*` + 375 `lng_extera_*`; уже есть 30 `lng_maw_*`.
- RU-таблица `extera_lang.cpp` — 1306 записей (927 `lng_exd_*` + 379 `lng_extera_*`); применяется в `lang_instance.cpp:798` (`Extera::ApplyRussian`). Остальные `.lproj` (de/en/es/it/ko/nl/pt-BR) и `cloud_lang.strings` legacy-ключей **не содержат** (0) — переводить нечего.
- В коде (вне `lang.strings` и `extera_lang.cpp`) используется **1188** различных legacy-ключей, из них 5 не имеют определения и собираются динамически: `lng_exd_badge_holders`, `lng_exd_plugins_exported`, `lng_exd_search_chat_count`, `lng_extera_lastseen_days`, `lng_extera_seconds`; 111 определённых ключей кодом не используются (кандидаты на удаление после проверки).
- Legacy-ключи упоминаются в **65** файлах (61 non-plugin + 4 plugin).
- **373** ключа из 1294 используются plugin-файлами → остаются в `lang.strings`/RU как compat-алиасы. Остальные **921** — кандидаты на переименование (с учётом plugin-брендовых исключений и 4 коллизий, §3.2).
- Ключи `tr::lng_*` генерируются из `lang.strings`; переименование всегда идёт в паре «определение + все ссылки». `Telegram/cmake/td_lang.cmake:19-20` перечисляет `extera/extera_lang.cpp/.h`.

### 2.5 Ресурсы, сборка, установка, данные, доки

- `Telegram/Resources/icons/extera/` — **49** файлов (включая `cats/*`); в `telegram.qrc` — 3 ссылки на `icons/extera/cats/*` (алиасы `art/cats/*`). `Telegram/Resources/icons/mg/extera/logo.svg` — 1 файл; проверить использование перед переносом (в qrc/CMake не найден). Логотипы `art/mawgram.png`, `art/logo_256.png` уже MawGram.
- `Telegram/CMakeLists.txt`: ~100+ строк `extera/...` (1966–2061 и др.), копирование python: `SourceFiles/extera/python` → `python/extera` и `SourceFiles/extera/tgws` → `python/tgws` (строки 3027, 3034, 3052–3056, 3070) — **назначение `python/extera` обязано остаться** для плагинов. `Telegram/cmake/td_lang.cmake` — 2 строки.
- Установка/обновление: `setup.iss` — задача `ayu`, строки `AyuFeatures`, запись `exd_install.conf` (`ayu=1/0`, `tgws=`), `[Files] Name: {app}\exd_install.conf`; `install.sh` — `--ayu/--no-ayu`, `KEEP_ITEMS="tdata extera_config.json log.txt DebugLogs exd_crashes plugins"`, запись `exd_install.conf`; `extera_update.cpp:289,445` — keep-list портативного обновления (`extera_config.json`, `exd_crashes`). `.gitignore:80` — `/tests/test_extera_plugins`; `scripts/benchmark_memory.ps1` — `exd_crashes`, `extera.json`.
- Пользовательские данные с legacy-именами:
  `tdata/extera.json` (конфиг), `tdata/exd_presets.json` (sync-пресеты), `tdata/exd_ai_chat.json`, `tdata/exd_badges.json`, `tdata/extera_badges.json`, `tdata/exd_trusted_hashes.json`, `tdata/exd_releases.json`, `tdata/exd_deleted/`, `tdata/exd_edits/`, `tdata/exd_ghost_read/`, `tdata/exd_instance.lock`, `tdata/exd_test`, `tdata/exd_plugin_icons/` и `tdata/exd_port_logs/` (plugin — не трогать), `exd_crashes/`, `exd_install.conf`.
- Deep links/URL-роуты: `deep_links_settings.cpp:541` регистрирует префиксы `exd` и `extera` для `mawgram://settings/...`; `local_url_handlers.cpp` — `exd_toggle/`, `exd_badge/`, `exd_test_box/`, `exd_update/` (+ `tdata/exd_test`). Это внешние ссылки, которые пользователь мог скопировать → старые пути **оставить алиасами**, новые добавить.
- Пользовательские строки с legacy-брендом: `exd_crashes` в `lng_exd_crash_text`; «AyuGram», «AyuGram features», «exteraGram developer/SDK», «exteraGram plugins…» (часть — plugin-бренд, не трогать); `lng_extera_title` уже «Настройки MawGram».
- Доки: `README.md`/`README.en.md` (по 2 упоминания `extera_config.json`, credits exteraGram/AyuGram — сохранить), `AGENTS.md` (устаревшие пути и `exd_crashes`), `docs/index.html`, `docs/site.js`, `docs/building-linux.md`, `changelog.txt`, `memory_optimization_report.md`.
- Бренд-поверхности уже в основном `MawGram`: `MawGram.exe` (`output_name`), URL обновлений `mawwki/MawGram`, схема `mawgram://`. Legacy-схемы `extera://` нет — миграция схемы не нужна.

---

## 3. Коллизии и решения

### 3.1 Конфиг

- 30 legacy → `maw_*`: пересечений с 86 существующими `maw_*` **нет**; с остальными 212 ключами — тоже. Правило: после этапа 1 новые ключи добавляются только в `Defaults()`; unit-тест проверяет уникальность и что на диске после миграции нет `ayu_*`/`exd_*`.
- Нельзя делать «слепой» `s/ayu_/maw_/` по всему репозиторию: `ayu_ghost_*` и канонические `ghost_*` — **разные** наборы (см. §4.3), слияние изменило бы поведение. Маппинг только по явной таблице.
- `maw_ghost_*` (бывшие `ayu_ghost_*`) и `ghost_*` остаются раздельными; `GhostRead()/GhostStories()/…` читают `ghost_*`, `GhostReadAfterAction()` — `ghost_read && maw_ghost_read_after`; пресеты и миграция — как сейчас.
- Занятые «новые» имена, которые нельзя переиспользовать: `maw_glass*`, `maw_anim_*`, `maw_video_bg_*`, `maw_live_wallpaper*`, `maw_wallpapers_*`, `maw_quick_bar_*`, `maw_lite_*`, `maw_rail_*`, `maw_opt_*`, `maw_ram_*`, `maw_bass_*`, `maw_typing_*`, `maw_avatar_*`, `maw_music_island`, `maw_onboarding_done`, `maw_installed_tag`, `maw_keep_unread_peers`, `maw_frameless`, `maw_true_clear_*`, `maw_motion_blur` — 86 ключей уже в `Defaults()`.

### 3.2 Язык — 4 коллизии прямого отображения

Прямое `lng_(exd|extera)_X` → `lng_maw_X` для 921 non-plugin-only ключа даёт 4 конфликта; все разрешены явно:

| Legacy | Конфликт | Решение |
|---|---|---|
| `lng_exd_notify_sound` | `lng_maw_notify_sound` уже есть; EN-текст одинаковый («Notification sound») | **Слить** в существующий `lng_maw_notify_sound`; перенести/добавить RU-строку в `extera_lang.cpp`; `lng_exd_notify_sound_default`/`_reset` → `lng_maw_notify_sound_default`/`_reset` |
| `lng_exd_local_premium`, `lng_exd_local_premium_about` | пересекаются с `lng_extera_local_premium*` | `lng_exd_local_premium*` → `lng_maw_local_premium*` (Local Telegram Premium) |
| `lng_extera_local_premium`, `lng_extera_local_premium_about` | то же | `lng_extera_local_premium*` → `lng_maw_local_premium_emoji*` (Local Premium Emoji) — **не сливать**, разная семантика |
| `lng_exd_plugins_engine` / `lng_extera_plugins_engine` | дубль друг друга | оба — plugin-бренд → **не переименовывать** |

Итого: 921 ключ вне plugin-файлов; 4 коллизии закрыты (3 переименования/слияния + 1 plugin-исключение). Все прочие plugin-брендовые ключи (engine/plugin_*/plugins_*) также остаются по allowlist; точное число «простых» переименований (~917) фиксируется скриптом этапа 0. Порядок: сначала diff определений/ссылок (1188 referenced, 111 unused, 5 dynamic), затем переименование, затем `extera_lang.cpp`, затем сборка (генератор `tr::` упадёт на любой отсутствующей ссылке — это и есть gate).

### 3.3 Код, файлы, namespace

- Имена файлов: 64 кандидата (`extera_*`/`exd_*` → `maw_*`) **не** пересекаются с 27 существующими `maw_*`; проверить также `settings_maw.*` и `SourceFiles/maw/`. Регистр на Windows не учитывать: коллизий «только по регистру» нет, переименовывать через `git mv` (иначе case-insensitive ФС может «склеить»).
- Namespace: подпространства `Extera` и `Maw` не пересекаются; верхнеуровневые shared-символы `Extera` (`Config`, `Bool`, `Int`, `String`, `Update`, `AppIcon`, `Views`, `Streamer`, `Md3`, `WsProxy`, …) в `Maw` отсутствуют. `Maw` уже используется 58 блоками — новый `namespace Maw` просто откроется в existing namespace; главное — не переименовывать `Maw::Glass/Motion/...`.
- Плагины: 12 plugin-файлов используют shared `Extera::` (`Extera::Bool` 22, `Config` 16, `Views` 8, `Int` 7, `SharedNetworkManager` 3, `String` 2, `AppIcon` 1) и 28 — `Extera::Plugins`; 31 include `extera/`. Решение — **compat-alias**: после переезда shared-символов в `Maw` добавить заголовок (например, `Telegram/SourceFiles/extera/extera_compat.h`):
  ```cpp
  #pragma once
  namespace Extera { using namespace Maw; }
  ```
  и включать его из `maw_config.h` (который и так тянут почти все) или из plugin-umbrella. Plugin-файлы не редактируются, кроме include-путей переименованных shared-заголовков. `Extera::Plugins/PluginTrust/PluginWeb` остаются объявленными в `namespace Extera` в plugin-файлах. Проверить отсутствие ambiguity (`Extera::Config` и т.п. резолвятся через using-directive). Альтернатива, если alias не проходит по ambiguity: оставить shared-символы в `Extera` до отдельного plugin-релиза (тогда `Extera`→`Maw` переносится в этап 5). Это единственная развилка плана; рекомендуется alias.
- `Exd*`/`exd*` → `Maw*`/`maw*`: заменять по токенам (word boundary) в non-plugin; строки и ключи не трогать на этом шаге. `anim::ExdSpring` в lib_ui — отдельный PR; `ExdEmphasized` → `MawEmphasized`, `ExdSpring` → `MawSpring`, `exdPill` → `mawPill`, `exdPillRect` → `mawPillRect`, … (14 имён). Проверить набор целевых имён на пересечение с существующими `Maw*`/`maw*` в lib_ui (`MawAnimIntensity`, `MawGram` — свободны).
- Deep links: `exd_*`/`extera_*` пути оставить как legacy-алиасы; новые канонические — `maw_*`; для `exd_toggle`/`exd_badge`/`exd_test_box`/`exd_update` — добавить `maw_toggle`/`maw_badge`/`maw_test_box`/`maw_update` и оставить старые; `mawgram://settings/...` — старые префиксы `exd`, `extera` + новый `maw`. Тест: старые скопированные ссылки работают.

### 3.4 Ресурсы и пути

- `Resources/icons/extera` → `Resources/icons/maw`: `icons/maw` не существует; 49 файлов, 3 ссылки qrc; обновить `telegram.qrc` и CMake, если пути перечисляются. Проверить `icons/mg/extera/logo.svg` (возможно, мёртвый файл — удалить/перенести отдельно).
- `SourceFiles/extera` → `SourceFiles/maw`: обновить 537 include (200 файлов, в т.ч. 31 plugin-строку), CMake-списки, CMake-копирование python/tgws (источник → **назначение `python/extera`, `python/tgws` не менять**), `packaging/linux/package.sh:59-61` (копирует `SourceFiles/extera/python` → `python/extera`), `.gitignore`. Legacy-пути в установщике/апдейтере — см. §4.5.
- `tdata/exd_*` → `tdata/maw_*`; коллизий с существующими `maw_*` файлами нет (`maw_presets_catalog.json`, `maw_ai_wallpapers`, `maw_keep_unread_peers` и т.п. уже есть — не перетирать).

---

## 4. Миграция конфигов и данных

### 4.1 Полная таблица 30 ключей (`old → new`, default)

| Legacy | Новый | Default | | Legacy | Новый | Default |
|---|---|---:|---|---|---|---:|
| `ayu_features` | `maw_features` | true | | `exd_profile_music_card` | `maw_profile_music_card` | true |
| `ayu_ghost` | `maw_ghost` | false | | `exd_text_preview` | `maw_text_preview` | true |
| `ayu_ghost_read` | `maw_ghost_read` | true | | `exd_sync_auto` | `maw_sync_auto` | false |
| `ayu_ghost_stories` | `maw_ghost_stories` | true | | `exd_sync_keys` | `maw_sync_keys` | false |
| `ayu_ghost_online` | `maw_ghost_online` | true | | `exd_sync_date` | `maw_sync_date` | 0 |
| `ayu_ghost_typing` | `maw_ghost_typing` | true | | `exd_presets_changed` | `maw_presets_changed` | 0 |
| `ayu_ghost_offline` | `maw_ghost_offline` | true | | `exd_update_beta` | `maw_update_beta` | false |
| `ayu_ghost_read_after` | `maw_ghost_read_after` | false | | `exd_update_skip` | `maw_update_skip` | "" |
| `ayu_save_deleted` | `maw_save_deleted` | true | | `exd_round_size` | `maw_round_size` | 0 |
| `ayu_keep_deleted` | `maw_keep_deleted` | true | | `exd_paste_guard` | `maw_paste_guard` | true |
| `ayu_edit_history` | `maw_edit_history` | true | | `exd_link_hint` | `maw_link_hint` | true |
| `ayu_save_bots` | `maw_save_bots` | true | | `exd_keyword_radar` | `maw_keyword_radar` | false |
| `ayu_bypass_protection` | `maw_bypass_protection` | true | | `exd_noise_collapse` | `maw_noise_collapse` | false |
| | | | | `exd_shot_background` | `maw_shot_background` | true |
| | | | | `exd_save_ttl` | `maw_save_ttl` | true |
| | | | | `exd_radar_name` | `maw_radar_name` | true |
| | | | | `exd_radar_words` | `maw_radar_words` | "" |

Служебные/динамические: `install_conf` (`ayu=0` → `maw_features=0`; second line `tgws=` остаётся), маркер `migrated_ayu_keep_deleted` → `maw_migrated_keep_deleted` (читать оба), динамический префикс `ayu_ghost_` + `{read,stories,online,typing,offline}` → `maw_ghost_` + тот же суффикс. Ключи `ghost_*`, `keep_locally_peers`, `deleted_mark`, `translucent_deleted`, `maw_keep_unread_peers` и пр. **не меняются**.

### 4.2 Схема «expand → migrate → contract» (рекомендуется)

**R1 (только данные, код ещё на старых именах):**

1. В `Defaults()` заменить 30 legacy-ключей на новые из §4.1 (значения/типы без изменений).
2. Добавить `ResolveKey(key)` — статический `QHash<QString, QString>` старых имён на новые (30 + `migrated_ayu_keep_deleted`). Применять в `value()`, `set()`, `valueOf()`, `setValue()`, `boolChanges()`, `intChanges()`, `stringChanges()` **до** кэша и сравнения; события `_changes` эмитить уже по resolved-ключу; проверить потребителей `changes()` (сравнения ключей) и обновить.
3. `load()`: читать `tdata/maw.json`; если нет/повреждён — читать `tdata/extera.json`; переносить каждый legacy-ключ в новый только если новый отсутствует; обработать `install_conf` (`ayu=`→`maw_features=`); выставить `maw_rebrand_v1 = true`; **сразу** сохранить `maw.json` (QSaveFile атомарен), старый файл не удалять. При наличии обоих: new приоритетен; если old новее new (downgrade→upgrade), переносить old-значения только для отсутствующих в new ключей и для ключей, где new == default (не перетирать явный выбор пользователя).
4. Существующие миграции (`ghost_*` из `ayu_*`, `migrated_local_premium`, `maw_migrated_*`) переписать на resolved-ключи и выполнять после legacy-переноса; `migrated_ayu_keep_deleted` читать в обеих формах.
5. `importJson()`: принимать старые и новые имена (мапа old→new до проверки `Defaults().contains`); `exportJson()` пишет только новые. `reset()` работает по `_values` (уже новые).
6. `install_conf`/installer: R1–R3 читать оба файла (`maw_install.conf`, затем `exd_install.conf`) и оба ключа (`maw_features`, `ayu`); нормализовать сохранённый `install_conf` и сравнивать эквивалентность, чтобы не переприменять выбор. `setup.iss`/`install.sh` начинают писать `maw_install.conf`/`maw_features=…`; старые имена читаются.
7. **Тесты до релиза R1** (см. §5): свежий профиль, профиль со всеми 30 ключами, оба файла, битый new, повторный запуск, downgrade-сценарий, import/export, presets, sync.

**R2 (код):** переименование namespace/файлов/идентификаторов; старые ключи на диске уже не пишутся, alias-мапа остаётся для импорта/старых фикстур/плагинов. **R3 (язык).** **R4 (пути/данные/упаковка).** **R5:** удалить alias-мапу и legacy-чтение после 2 стабильных релизов (оставить только `maw.json`).

### 4.3 Поведенческие тонкости (не сломать)

- `ghost_*` — уже Maw-эпоха; `maw_ghost_*` — бывшие `ayu_ghost_*` (Ayu-совместимые переключатели). Не объединять: `GhostActive()/GhostRead()/GhostStories()/GhostOnline()/GhostTyping()/GhostOffline()` читают `ghost_*`; `GhostReadAfterAction()` = `ghost_read && maw_ghost_read_after`; `SaveDeleted()` = `maw_keep_deleted`; `AyuEnabled(...)` — просто `Bool(key)`.
- Миграция `ghost_*` из `maw_features && maw_ghost && maw_ghost_<opt>` должна срабатывать только если `ghost_read` отсутствует (как сейчас), иначе можно перетереть уже настроенный ghost.
- `ayu_features == false` в `application.cpp:224-234` выключает ghost (`SetGhostAll(false)`) — после переименования подписка должна идти на `maw_features`.
- При удалении legacy-ключей из `Defaults()` старые значения, которые пользователь не менял, совпадают с default → `set()` удаляет запись; это нормально. Но `load()` не должен считать «ключа нет» ошибкой.

### 4.4 Presets и cloud-sync

- `maw_presets_store.cpp`: обновить хардкод-списки ключей (`ayu_*`, `exd_*`) на новые; при загрузке существующих `maw_presets_catalog.json`/пресетов прогонять ключи через `ResolveKey`; в `addIfChanged`/сравнении конфликтов использовать новые имена; тег `Ayu` в UI-описании пресета — на нейтральный/`Maw` (не трогая исторические credits). Проверить, что старый пресет с `ayu_keep_deleted`, `exd_paste_guard`, `ghost_read`, `ghost_stories` применяется так же.
- `exd_settings_sync.cpp`: фильтр `exd_sync_` → `maw_sync_`; читать облачный payload со старыми ключами (мэппинг), выгружать только новые; `tdata/exd_presets.json` → `tdata/maw_presets.json` (читать старый как fallback); `exd_presets_changed` → `maw_presets_changed`. Старые облачные копии не ломать: при restore неизвестные/старые ключи маппить, не игнорировать.

### 4.5 Файлы и каталоги данных (этап 4; читать оба имени, писать новое)

| Старое | Новое | Стратегия |
|---|---|---|
| `tdata/extera.json` | `tdata/maw.json` | ключи + `maw_rebrand_v1`; old не удалять; писать только new (R1) |
| `tdata/exd_presets.json` | `tdata/maw_presets.json` | read-old-fallback, copy при первой записи |
| `tdata/exd_deleted/`, `tdata/exd_edits/`, `tdata/exd_ghost_read/` | `tdata/maw_deleted/`, `maw_edits/`, `maw_ghost_read/` | одноразовый `QDir::rename` при старте до открытия stores (тот же том, атомарно); при ошибке — читать оба; сохранённые удалённые/история правок не должны пропасть |
| `tdata/exd_ai_chat.json` | `tdata/maw_ai_chat.json` | read-old-fallback |
| `tdata/exd_badges.json`, `tdata/extera_badges.json`, `tdata/exd_trusted_hashes.json` | `tdata/maw_badges.json`, `maw_badges_cache.json`, `maw_trusted_hashes.json` | read-old-fallback; кэш можно пересоздать |
| `tdata/exd_releases.json` | `tdata/maw_releases.json` | кэш; fallback не обязателен |
| `tdata/exd_instance.lock` | `tdata/maw_instance.lock` | новый lock; старый игнорировать (он от старого процесса) |
| `exd_crashes/` | `maw_crashes/` | читать/писать новый; old не удалять; обновить текст `lng_exd_crash_text` и README/скрипты |
| `exd_install.conf` | `maw_install.conf` | dual-read (§4.2); installer пишет новый; `install.sh`/update keep-list — оба |
| `tdata/exd_test` | `tdata/maw_test` | тестовая папка; не мигрировать (или удалить) |
| plugin-пути (`tdata/plugins`, `tdata/plugin_guard`, `tdata/exd_plugin_icons`, `tdata/exd_port_logs`, `python/extera`, `python/tgws`) | — | **не трогать** |

Обновить `install.sh` `KEEP_ITEMS` (добавить `maw_crashes`, `maw_install.conf`, старые оставить на переходный период), `extera_update.cpp` — оба списка skip (строки 289, 445; добавить `maw_crashes`, `maw_install.conf`; убрать/исправить несуществующий `extera_config.json`), `setup.iss` — `[Files]`, задача `ayu`, строки `AyuFeatures` → `MawFeatures`, запись `maw_install.conf`/`maw_features=`, `scripts/benchmark_memory.ps1`, `.gitignore`.

---

## 5. Этапы, объём и ворота

| Этап | Что делаем | Объём | Ворота (Definition of Done) |
|---|---|---|---|
| **0. Baseline** | Тег/ветка от `b66ac66`; зафиксировать allowlist (плагины, credits, docs/sdk, changelog); скрипт-инвентаризация (grep/JSON-отчёт); фикстуры `extera.json` со всеми 30 ключами; baseline build + тесты | 0.5 дн | Сборка зелёная; отчёт совпадает с §2; allowlist согласован |
| **1. Данные (R1)** | `Defaults()` → `maw_*`; `ResolveKey`; `tdata/extera.json`→`maw.json`; `maw_rebrand_v1`; dual `install_conf`; presets/sync mapping; миграция `ghost_*` на новых именах; unit-тесты | 1.5–2 дн | Все сценарии §4.2/§5 проходят; старый файл не изменён; на диске только `maw_*`; поведение ghost/удалённых/presets идентично; старые ключи в import/cloud работают |
| **2. Код (R2)** | `namespace Extera`→`Maw` (shared); compat `namespace Extera { using namespace Maw; }`; 64 файла + `settings_extera.*`; `Exd*`/`exd*`→`Maw*`/`maw*`; enum'ы `Settings::ExteraId*`; CMake; include-пути; `extera_` camel-члены | 2–4 дн | `cmake --build out --config Release --target Telegram` зелёный; плагины компилируются без правок кроме include (или alias); runtime-smoke; 0 `Extera`-символов вне allowlist; lib_ui PR отдельно |
| **3. Язык (R3)** | 917 переименований + 3 спец-решения (§3.2); plugin-алиасы (373) остаются; RU 1306 записей; `tr::` генерация; пользовательские строки | 2–3 дн | Сборка (генератор `lng_*` падает при пропуске); RU/EN smoke; plugin UI жив; нет missing-key в логах; 0 legacy-ключей вне алиасов |
| **4. Пути (R4)** | `SourceFiles/extera`→`maw` (537 include; 31 plugin-строка; python copy → `python/extera` сохранить); `icons/extera`→`icons/maw`; данные §4.5; installer/update keep-lists; deep-link алиасы; README/AGENTS/docs; `exd_crashes`→`maw_crashes` | 1–2 дн | Upgrade со старой версии сохраняет настройки, удалённые, историю правок, пресеты; auto-update/portable/installer/silent `--ayu`-совместимость; старые deep links работают; плагины работают |
| **5. Cleanup** | Удалить legacy-alias'ы и migration-код (после 2 стабильных релизов); добавить CI grep-guard; обновить AGENTS/README; удалить `migrated_*` legacy | 0.5–1 дн | CI guard: 0 `extera`/`exd`/`ayu` вне allowlist; документация актуальна; тесты миграции заменены тестами «fresh+`maw.json`» |

**Rollback:** `tdata/extera.json` не изменяется на R1–R4 → откат на старую сборку возможен, но потеряет изменения, сделанные после миграции (старая сборка читает old-файл). Для критичных данных (`exd_deleted/`, `exd_edits/`, `exd_ghost_read/`) перенос — только `rename` в пределах `tdata`; при неудаче — чтение обоих каталогов. Перед миграцией — бэкап-копия `tdata/extera.json` (или достаточно untouched old); new-файл пишется QSaveFile атомарно.

---

## 6. Проверка

### 6.1 Матрица тестов миграции

1. **Fresh:** нет файлов → defaults, на диске `maw.json` без legacy-ключей; `maw_rebrand_v1` не мешает.
2. **Old-only:** `extera.json` с 30 ключами (каждый — не default и default) → значения перенесены 1:1, `maw.json` создан, `extera.json` побайтно не изменён; повторный запуск идемпотентен.
3. **Both:** new + old → new приоритет; отсутствующие в new ключи добираются из old; old новее new → default-значения new не перетирают old-выбор.
4. **Corrupt new:** битый `maw.json` → fallback на old, `.corrupt`-бэкап как сейчас; старые настройки целы.
5. **Install conf:** `exd_install.conf` c `ayu=0/1`; новый `maw_install.conf`; оба; повторный запуск не переприменяет.
6. **Ghost:** `ayu_features=false` + `ayu_ghost=true` + `ghost_*` отсутствуют → после миграции `GhostActive()==false`; `ayu_features/ayu_ghost/ayu_ghost_*` true → `ghost_*` true; существующие `ghost_*` не перетираются.
7. **Import/export:** экспорт — только `maw_*`; импорт старого JSON (30 ключей) → применился; `reset()` не воскрешает legacy.
8. **Presets:** старый пресет (ключи `ayu_*`, `exd_*`, `ghost_*`) применяется; cloud-payload с `exd_sync_*` восстанавливается; `exd_presets.json` читается.
9. **Данные:** `exd_deleted/` + `exd_edits/` + `exd_ghost_read/` переносятся; удалённые сообщения открываются; `exd_crashes` fallback.
10. **Deep links:** старые `mawgram://settings/exd...`, `extera...`, `exd_toggle`, `exd_badge`, `exd_update` → работают; новые `maw...` — работают.

### 6.2 Команды-гейты

- Сборка: `cmake --build out --config Release --target Telegram -- /m` (по AGENTS; перед сборкой закрыть `MawGram.exe`).
- Grep-guard после R4/R5: `git grep -n -i -E 'extera|exd_|Exd[A-Z]|exd[A-Z]|ayu_|AyuGram'` → только allowlist: плагины (`extera_plugins*`, `exd_plugin*`, `exd_port_bar*`, `python/**`, `tgws/**`), plugin-языковые алиасы, `docs/sdk/**`, credits/README/лицензии, `changelog.txt`, migration-код до R5. Целевое: 0 в `Telegram/SourceFiles` (non-plugin), `Telegram/CMakeLists.txt`, `Telegram/Resources` (кроме plugin-алиасов), setup/install.
- Runtime-smoke: старт, вход, настройки MawGram, ghost, сохранённые удалённые, история правок, AI chat, badges, radar, update check, presets/sync, плагины (страница открывается, плагин запускается — `python/extera` intact), crash-dir, RU/EN.
- Проверить, что `.lproj`/`cloud_lang.strings` не затронуты (0 legacy-ключей) и что `extera_lang.cpp` (RU) не потерял ни одной записи после переименования (diff по количеству/сопоставлению).

### 6.3 Риски

- **Плагины:** главный риск — `Extera::`/`extera/`/`lng_exd_*`; закрывается compat-alias'ом и 373 алиасами. Плагинный PR не должен менять plugin-код, кроме include-путей; при сомнении — отложить `namespace`/каталог до отдельного plugin-релиза.
- **Языки:** массовая замена ключей ломает сборку генератора `tr::` — делать одним PR с полным diff; 5 динамических ключей проверить отдельно.
- **Данные:** `exd_deleted/`, `exd_edits/`, `exd_ghost_read/` — пользовательские данные; только rename с fallback и тестом на реальном профиле; не удалять old.
- **Cloud sync:** старые копии в облаке с `exd_sync_*`/`ayu_*` — маппить при restore; иначе пользователь увидит «пустой» cloud backup.
- **Docs/credits:** не удалить атрибуцию AyuGram/exDesktop/exteraGram (GPL) и не сломать внешние ссылки; `README` уже содержит неверный `extera_config.json` — исправить на `tdata/maw.json`.
- **lib_ui:** отдельный репозиторий/сабмодуль; сначала push `lib_ui`, потом bump; иначе сборка из чистого checkout упадёт.

---

## Приложение A. Allowlist (не переименовывать)

`Telegram/SourceFiles/extera/extera_plugins*`, `extera_plugin_trust*`, `exd_plugin_*`, `exd_port_bar*`, `Telegram/SourceFiles/extera/python/**`, `Telegram/SourceFiles/extera/tgws/**`, `tests/test_extera_plugins.cpp`, `docs/sdk/**`, `trusted_hashes.json`, `badges.json`, `tdata/plugins/`, `plugin_guard/`, `exd_plugin_icons/`, `exd_port_logs/`, `python/extera`, `python/tgws`, 373 plugin-зависимых `lng_*` ключа, plugin-бренд (`@exDesktopPlugins`, `exteraGram SDK`, `Extera::Plugins/PluginTrust/PluginWeb`), атрибуция в README/credits/лицензиях/changelog, внешние URL (`AyuGram/AyuGramDesktop`, `exteraSquad/exteraGram`).

## Приложение B. Команды инвентаризации (повторяемые)

```powershell
$repo = 'MawGram-main'
git -C $repo grep -I -l -E 'extera|Extera|exd_|Exd[A-Z]|exd[A-Z]|\bayu\b|\bAyu\b|ayu_|AyuGram'       # 383 файла
git -C $repo grep -I -o -h -E 'Extera::[A-Za-z_][A-Za-z0-9_]*' | Group-Object | Sort-Object Count -Descending
git -C $repo grep -I -l -F '#include "extera/' -- Telegram/SourceFiles                             # 200 файлов / 537 строк
git -C $repo grep -I -n -F '"ayu_features"' -- Telegram/SourceFiles                                 # и остальные 29 ключей
# языковые: ^"lng_(exd|extera)_..." в lang.strings (1294) + ссылки tr::lng_* в SourceFiles
```

## Приложение C. Что менять в lib_ui (отдельный PR)

`ExdEmphasized` → `MawEmphasized`, `ExdSpring` → `MawSpring`, `ExdRoundShadow` → `MawRoundShadow`, `ExdPaintBoxShadow` → `MawPaintBoxShadow`, `ExdGrabBox` → `MawGrabBox`, `exdPill` → `mawPill`, `exdPillRect` → `mawPillRect`, `exdOverAnimation` → `mawOverAnimation`, `exdRadius` → `mawRadius`, `exdUpdateCorners` → `mawUpdateCorners`, `exdSettingsHoverDuration` → `mawSettingsHoverDuration`, `exdScaled` → `mawScaled`, `exdMargins` → `mawMargins`, `exdSlideAxisShift` → `mawSlideAxisShift`; 17 файлов (effects/animation_value, animations, panel_animation, slide_animation, box_content, layer_widget, toast, buttons, checkbox, menu_action, popup_menu, tooltip, widgets.style, basic.style, wrap/slide_wrap и др.). Сначала `mawwki/lib_ui` push, затем submodule bump в основном репо.
