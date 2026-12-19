# 01 / startup-launcher — запуск, Launcher/CommandLine, single instance, главные окна

- **Репозиторий:** `MawGram-main`, HEAD `dc8eeca` (`Fix supporter gift visibility and add gift detail with shimmer`).
- **Зона:** `main.cpp`, `core/launcher.*`, `core/sandbox.*`, `core/application.*`, `core/external_control.cpp`, `mainwindow.cpp`, `window/main_window.*`, `platform/win/main_window_win.cpp`, `platform/win/launcher_win.cpp`, `tray.*`, платформенные tray/autostart-части.
- **Метод:** статическое чтение кода (read-only), без сборки и запуска приложения; файлы `MawGram-main` не изменялись. Номера строк — по HEAD `dc8eeca`.
- **Шкала:** P0 — падение или критическая утрата функциональности; P1 — заметный дефект в основном сценарии / недоступность приложения; P2 — локальный, редкий, визуальный или производительный дефект.
- **Дата:** 2026-12-19.

## Краткое резюме

Найдено **7 находок: 1 × P1 и 6 × P2**. Критических (P0) и явных RCE/утечек в этой подсистеме не обнаружено.

- **P1 (Linux):** старт «в трей» (`-startintray` или автостарт + «запускать свёрнутым») скрывает единственное окно без проверки, что трей реально доступен. На Linux без StatusNotifier-хоста приложение становится недоступным: окна нет, значка нет, перезапуск повторяет сценарий.
- **P2 (Windows, по умолчанию frameless):** кастомная отрисовка кнопок заголовка определяет «свернуть/закрыть» по позиции в списке (на Linux с левым `button-layout` глифы меняются местами), а при максимизации рисует квадрат maximize вместо restore.
- **P2 (Windows 11, frameless):** `DWMWA_BORDER_COLOR = NONE` (и дублирующий corner preference) вызываются в конструкторе до создания `HWND` (`_hWnd == nullptr`), поэтому рамка не убирается; corner-preference уже ставит `lib_ui`.
- **P2 (CommandLine):** `-tosettings` проверяется один раз до разблокировки; при установленном локальном пароле рестарт «в настройки» после ввода пароля открывает чат, а не настройки. Флаг больше нигде не обрабатывается.
- **P2 (URL schemes):** перенос `autoRegisterUrlScheme()` из ветки «версия обновилась» в каждый запуск привёл к тому, что на каждом старте перерегистрируются все 4 схемы (`tg`, `mawgram`, `tonsite`, `ton`), а не только `mawgram://`.
- **P2 (single instance):** второй экземпляр не имеет таймаута ожидания `RES:` от первого. Если main thread первого завис, процесс-«второй» навсегда остаётся невидимым.
- **P2 (high-DPI):** `ScreenAvailableGeometry` на Windows повторно делит смещение available-области на `devicePixelRatio`; при верхней/левой панели задач и масштабе ≠ 100% резерв панели занижается (третья колонка/уведомления могут залезать на панель задач).

## Таблица находок

| ID | P | Где (файл:строка) | Причина | Минимальный фикс |
|---|---|---|---|---|
| SL-1 | **P1** | `Telegram/SourceFiles/mainwindow.cpp:116-139`; `tray.cpp:242-244`; `platform/linux/specific_linux.cpp:684-686`; `window/main_window.cpp:1237-1247` | `applyInitialWorkMode()` делает `hide()` при `cStartInTray()`/автостарте+`start_minimized`, не проверяя `Core::App().tray().has()`. На Linux без трея окно скрыто, значка нет — приложение недоступно. Обычный `minimizeToTray()` проверку делает. | Не скрывать окно, если `!Core::App().tray().has()`: минимизировать в панель задач или принудительно `WorkMode::WindowOnly`; проверку `has()` добавить в `applyInitialWorkMode()`. |
| SL-2 | P2 | `core/application.cpp:720-722`; `core/application.cpp:2549-2558`; `core/application.cpp:825-835`; `mainwindow.cpp:257-280`; `core/application.cpp:1752-1758` | `-tosettings` — одноразовая проверка `!locked() && cStartToSettings()`. При локальном пароле старт заблокирован → флаг пропущен и после разблокировки нигде не перепроверяется. `Restart()` всегда ставит `restartingToSettings`. | Запомнить `_pendingStartToSettings` при пропуске из-за lock; в `unlockPasscode()`/`unlockSetupEmail()` (или `MainWindow::clearPasscodeLock()`) после разблокировки вызвать `showSettings()` и сбросить флаг. |
| SL-3 | P2 | `window/main_window.cpp:742-786` (особенно 743-752, 774-781); `lib_ui/ui/platform/linux/ui_window_title_linux.cpp:50-77`; `lib_ui/ui/platform/ui_platform_window_title.cpp:319-401` | Кнопки заголовка классифицируются как «первая = minimize, последняя = close» после сортировки по x. На Linux `button-layout` может ставить close слева (глифы X/минус/квадрат перепутаны). При максимизации средняя кнопка всегда рисует квадрат — нет restore. | Не выводить роль из x: пометить контролы (`TitleControls::Control`) свойством/accessibleName и рисовать по роли; для средней кнопки учитывать `windowState() & Qt::WindowMaximized`. |
| SL-4 | P2 | `platform/win/main_window_win.cpp:384-392`, `423-429`, `672-673`; `window/window_controller.cpp:115-122`; `window/main_window.cpp:585-586` | `setupNativeWindowFrame()` вызывается в конструкторе до `initHook()`; `_hWnd` присваивается только в `initHook()` (строка 673). Условие `Maw::Glass::Frameless() && _hWnd` ложно → `DWMWA_BORDER_COLOR = 0xFFFFFFFE` никогда не применяется (default frameless). Corner pref (33) уже ставит `lib_ui` self. | Перенести блок в `initHook()` после `_hWnd = winId()` (или использовать `winId()`/`_handle`), применять при смене `maw_frameless`/темы. |
| SL-5 | P2 | `core/application.cpp:586-591`, `2463-2514` (коммит `1eb0d8b`) | `autoRegisterUrlScheme()` вынесен из `if (old < AppVersion)` в каждый запуск, а `RegisterUrlScheme()` регистрирует 4 схемы. Каждый старт перерегистрирует legacy-ключи `tg`, `tonsite`, `ton` вместе с `mawgram` (HKCU\Software\Classes, RegisteredApplications). При смене обработчика сторонним приложением MawGram вернёт свои ключи при следующем запуске. | Разделить: на каждом запуске — только `mawgram` (и только если `CheckUrlScheme` false); `tg/tonsite/ton` — по-прежнему после смены версии. |
| SL-6 | P2 | `core/sandbox.cpp:216`, `393-413`, `426-447`, `449-455`, `541-546`; `core/sandbox.h:113-143` | Второй экземпляр после `connectToServer`/отправки `CMD:show` ждёт `RES:<pid>_<win>;` без таймаута; выход только по ошибке/дисконнекту. Если main thread первого завис/долго заблокирован, второй процесс навсегда остаётся без окна. `-cleanup`‑путь таймауты имеет (`57-58`, `229-267`), обычный — нет. | Одноразовый `QTimer` (10–15 с) после connect/send: по таймауту залогировать и `Quit()` (или fallback-активация/диагностика). |
| SL-7 | P2 | `platform/win/main_window_win.cpp:856-869`; `window/main_window.cpp:1277-1312`, `1038-1040`; `window/notifications_manager.cpp:1868-1876` | `ScreenAvailableGeometry`: `geometry.topLeft() + (available.topLeft() - geometry.topLeft()) / dpr`. В Qt 6.11.2 (`build/qt_version.py:12`) обе геометрии уже в device-independent координатах (`fromNativeGlobalPosition`), деление смещения на DPR — повторное масштабирование. При верхней/левой панели задач и 125/150/175% отступ панели занижается. | Вернуть `screen->availableGeometry()` как в Linux (`main_window_linux.cpp:569-571`) и macOS (`main_window_mac.mm:344-346`); либо нормализовать обе геометрии одним `QHighDpi`, не делить offset. |

## Детали по находкам

### SL-1 (P1). Linux: «запуск в трей» скрывает окно, даже когда трея нет

**Где:** `Telegram/SourceFiles/mainwindow.cpp:116-139`; `Telegram/SourceFiles/tray.cpp:34-39`, `242-244`; `Telegram/SourceFiles/platform/linux/specific_linux.cpp:684-686`; `Telegram/SourceFiles/platform/linux/tray_linux.cpp:279-324`; для сравнения `window/main_window.cpp:1237-1247`.

`MainWindow::applyInitialWorkMode()` вызывается из `finishFirstShow()` (`mainwindow.cpp:141-142`) после `firstShow()`:

```cpp
if (cStartInTray()
    || (cLaunchMode() == LaunchModeAutoStart
        && cStartMinimized()
        && !Core::App().passcodeLocked())) {
    if (workMode == Core::App().settings().WorkMode::TrayOnly
        || workMode == Core::App().settings().WorkMode::WindowAndTray) {
        hide();
    } else {
        setWindowState(windowState() | Qt::WindowMinimized);
    }
}
```

Проверки `Core::App().tray().has()` здесь нет. При этом:

- `Tray::has()` = `_tray.hasIcon() && Platform::TrayIconSupported()` (`tray.cpp:242-244`);
- на Linux `TrayIconSupported()` = `QSystemTrayIcon::isSystemTrayAvailable()` (`specific_linux.cpp:684-686`);
- `Tray::createIcon()` на Linux создаёт `QSystemTrayIcon` и вызывает `show()` безусловно (`tray_linux.cpp:279-324`), поэтому `_tray.hasIcon()` истинно, но `Tray::has()` — ложно, если StatusNotifier-хоста нет;
- штатный путь сворачивания `MainWindow::minimizeToTray()` проверку `Core::App().tray().has()` делает и при её провале возвращает `false` (`window/main_window.cpp:1237-1247`), а `handleStateChanged()` для `TrayOnly` вызывает именно `minimizeToTray()` (`window/main_window.cpp:626-630`). То есть обычная минимизация защищена, а начальная — нет.

**Сценарий:** Linux, GNOME без расширения AppIndicator (или минимальный WM), `WorkMode = TrayOnly` или `WindowAndTray`, включён автостарт и «запускать свёрнутым» (или ярлык с `-startintray`). Приложение стартует, `firstShow()` показывает окно, `finishFirstShow()` → `applyInitialWorkMode()` → `hide()`. Значок трея не отображается (`Tray::has() == false`), окна нет, записи в панели задач нет — открыть приложение невозможно; при каждом следующем логине ситуация повторяется. Помогает только ручной запуск без `-startintray`/с выключенным `start_minimized`.

**Минимальный фикс:** в начале ветки скрытия добавить проверку `Core::App().tray().has()`; если её нет — не скрывать (свернуть в таскбар) и/или выставить `WorkMode::WindowOnly`. Также полезно валидировать `workMode` при загрузке настроек, если `TrayIconSupported()` false.

**Уверенность:** высокая (поведение следует из кода; Qt `isSystemTrayAvailable()` на Linux зависит от DE).

### SL-2 (P2). `-tosettings` не открывает настройки, если старт был под локальным паролем

**Где:** `core/launcher.cpp:658` (парсинг `-tosettings`), `core/application.cpp:720-722` (единственное потребление), `core/application.cpp:825-835` (`startDomain` → `lockByPasscode`), `core/application.cpp:2549-2558` (`Restart`), `mainwindow.cpp:257-280` (`clearPasscodeLock`), `core/application.cpp:1752-1758` (`unlockSetupEmail`).

Единственное использование флага:

```cpp
if (!_lastActivePrimaryWindow->locked() && cStartToSettings()) {
    _lastActivePrimaryWindow->showSettings();
}
```

`Core::Restart()` **всегда** выставляет `cSetRestartingToSettings(true)` (не только при рестарте из настроек), а `launchUpdater(JustRelaunch)` передаёт `-tosettings` (`platform/win/launcher_win.cpp:181-185`). При установленном локальном пароле `Domain::start(QByteArray())` возвращает не-`Success` (`storage/storage_domain.cpp:855-857`, `startModern` → `IncorrectPasscode`), `Application::startDomain()` вызывает `lockByPasscode()`; `locked()` на строке 720 истинно → `showSettings()` пропускается.

После разблокировки:

- `Application::unlockPasscode()` (`core/application.cpp:1703-1708`) только снимает lock и обходит окна;
- `MainWindow::clearPasscodeLock()` (`mainwindow.cpp:257-280`) показывает `_main`, вызывает `Core::App().checkStartUrls()` — но не `showSettings()`;
- `Application::unlockSetupEmail()` вызывает только `checkStartUrls()`.

**Сценарий:** пользователь задал локальный пароль, в настройках меняет язык/иконку/стиль, требующий перезапуска → `Restart()` → приложение стартует с `-tosettings` и лок-экраном → после ввода пароля открывается чат, настройки не открываются. `grep` по `cStartToSettings` подтверждает: других проверок флага нет.

**Минимальный фикс:** завести в `Application` одноразовый `_pendingStartToSettings`; при `locked()` в `run()` запомнить его; в `unlockPasscode()`/`unlockSetupEmail()` (и/или в `MainWindow::clearPasscodeLock()`) после снятия lock вызвать `showSettings()` и сбросить флаг. Для `_setupEmailLock` аналогично.

**Уверенность:** высокая (проверено по всем вхождениям флага).

### SL-3 (P2). Глифы кастомного заголовка: роль кнопки выводится из x-координаты, restore не учитывается

**Где:** `window/main_window.cpp:721-788`; конкретно:

- `742-752`: собрать все `Ui::AbstractButton*` в заголовке, отсортировать по `x`, `isClose = (idx == size - 1)`, `isMin = (idx == 0)`;
- `753-786`: на `QEvent::Paint` (если `Maw::Glass::Frameless()`) перерисовать кнопку: close → крестик, `isMin` → минус, остальное → квадрат;
- `774-781`: проверки `windowState()`/`isMaximized()` нет — restore-глиф отсутствует.

Путь включён по умолчанию: `extera_config.cpp:275,277` задают `maw_glass=true`, `maw_frameless=true`, а `refreshTitleWidget()` при `Frameless()` уходит в `else`-ветку и вешает фильтры (`window/main_window.cpp:721,732-754`); `Maw::Glass::Frameless()` читает `maw_frameless` (`extera/maw_glass.cpp:667-669`).

**Linux:** `TitleControlsLayout` строится из `org.gnome.desktop.wm.preferences button-layout` / XSettings (`lib_ui/ui/platform/linux/ui_window_title_linux.cpp:50-77`), а `TitleControls::updateControlsPosition()` умеет размещать контролы слева и в произвольном порядке (`lib_ui/ui/platform/ui_platform_window_title.cpp:319-401`). Пример `button-layout = "close,minimize,maximize:"` даёт после сортировки по x `[close, minimize, maximize]`: MawGram нарисует на close минус, на maximize — крестик. Клик работает по настоящей роли кнопки, поэтому пользователь видит «X» на кнопке maximize и «−» на close.

**Windows:** порядок `[minimize, maximize, close]` (`lib_ui/ui/platform/win/ui_window_title_win.cpp:47-55`) совпадает с эвристикой, но при максимизации/снапе средняя кнопка продолжает рисовать одиночный квадрат: restore-состояние по `windowState()` не проверяется. Также не учитываются disabled/нажатое состояние.

**Минимальный фикс:** не выводить роль из x; при создании `TitleControls` (или через `title->findChildren` по `accessibleName`/`dynamic property`) пометить контролы `Control::Minimize/Maximize/Close`; в paint-фильтре рисовать restore при `windowState() & (Qt::WindowMaximized | Qt::WindowFullScreen)` и учитывать `isEnabled()`. В идеале — не переопределять paint кнопок, а использовать штатные `IconButton` с темой.

**Уверенность:** высокая для Windows (restore) и Linux (левые layout); macOS не затронут — там нет QWidget-кнопок в заголовке.

### SL-4 (P2). DWM `DWMWA_BORDER_COLOR = NONE` никогда не применяется: `_hWnd` ещё nullptr

**Где:** `platform/win/main_window_win.cpp:384-392` (конструктор), `423-429` (`setupNativeWindowFrame()`), `672-673` (`initHook()`); `window/window_controller.cpp:115-122`; `window/main_window.cpp:585-586`.

Порядок инициализации:

1. `Window::Controller` конструирует `_widget` (Platform::MainWindow) — `window_controller.cpp:115-121`;
2. `Platform::MainWindow` в теле конструктора вызывает `setupNativeWindowFrame()` (`main_window_win.cpp:390`);
3. `initHook()` (который и присваивает `_hWnd = reinterpret_cast<HWND>(winId())`) вызывается позже — из `Window::MainWindow::init()` (`window/main_window.cpp:585-586`), а `init()` — из тела `Controller::Controller` (`window_controller.cpp:121`);
4. `SetWindowPriority(this, ...)` в конструкторе вызывает `winId()` (`specific_win.cpp:549-553`), но `_hWnd` не обновляет.

В `setupNativeWindowFrame()`:

```cpp
if (Maw::Glass::Frameless() && _hWnd) {
    const DWORD cornerPref = 2; // DWMWCP_ROUND
    DwmSetWindowAttribute(_hWnd, 33, &cornerPref, sizeof(cornerPref));
    const DWORD noBorder = 0xFFFFFFFE; // DWMWA_COLOR_NONE
    DwmSetWindowAttribute(_hWnd, 34, &noBorder, sizeof(noBorder));
}
```

На момент вызова `_hWnd == nullptr` → оба вызова пропущены. При этом `DWMWA_WINDOW_CORNER_PREFERENCE (33)` уже выставляет сам `lib_ui` (`WindowHelper::updateCornersRounding()`, `lib_ui/ui/platform/win/ui_window_win.cpp:307-319`, вызов из `init()` на `winIdValue()`), а вот `DWMWA_BORDER_COLOR (34) = DWMWA_COLOR_NONE` больше нигде не ставится. Итог: в **дефолтном frameless-режиме** (`maw_frameless=true`) на Windows 11 остаётся стандартная тонкая рамка окна, которую код явно пытался убрать; на тёмных/стеклянных обоях это видимый артефакт по контуру окна.

**Минимальный фикс:** вызывать эти два `DwmSetWindowAttribute` в `initHook()` после `_hWnd = winId()` (либо в `setupNativeWindowFrame()` брать `winId()`); при смене `maw_frameless`/темы/активности применять повторно. Если нужен только `34`, не дублировать `33`.

**Уверенность:** высокая (порядок вызовов и единственное присваивание `_hWnd` проверены). Визуальный эффект зависит от Windows 11/темы; на Windows 10 названных атрибутов нет.

### SL-5 (P2). На каждом запуске перерегистрируются все 4 URL-схемы, включая `tg://`

**Где:** `core/application.cpp:586-591` и `2463-2514`; изменение внесено коммитом `1eb0d8b` («always register mawgram scheme»).

Было (до `1eb0d8b`): `autoRegisterUrlScheme()` вызывался только внутри `if (old < AppVersion)`. Стало — безусловно каждый запуск:

```cpp
if (const auto old = Local::oldSettingsVersion(); old < AppVersion) {
    Platform::NewVersionLaunched(old);
}
// Register on every launch, not only after an app-version bump: existing
// tdata profiles at the current version must also learn mawgram://.
autoRegisterUrlScheme();
```

При этом `Application::RegisterUrlScheme()` (`2463-2514`) регистрирует **четыре** схемы: `tg`, `mawgram`, `tonsite`, `ton` — каждая пишет/проверяет `HKCU\Software\Classes\<protocol>` (`URL Protocol`, `DefaultIcon`, `shell\open\command`), `Software\<MawGram>\Capabilities\UrlAssociations`, `Software\RegisteredApplications` (реализация `base::Platform::RegisterUrlScheme` в `lib_base`, `base/platform/win/base_url_scheme_win.cpp`).

Комментарий обещает «existing tdata profiles ... learn mawgram://», т.е. целью было только `mawgram`. Фактически на каждом запуске MawGram заново подтверждает своё владение `tg://`, `tonsite://`, `ton://`. `SetKeyValue` в `lib_base` не пишет значение, если оно совпадает, но если пользователь/другое приложение изменило legacy-команду (`HKCU\Software\Classes\tg\shell\open\command`) или `UserChoice` сброшен, следующий запуск MawGram вернёт обработчик себе (UserChoice при этом код не трогает). Дополнительно это лишние обращения к реестру на main thread во время старта.

**Минимальный фикс:** разделить регистрацию: на каждом запуске — только `mawgram` (и только при `CheckUrlScheme(...) == false`); `tg`, `tonsite`, `ton` — оставить в ветке `old < AppVersion` (или регистрировать, только если обработчик не назначен другим приложением).

**Уверенность:** высокая (дифф коммита + все четыре дескриптора в `RegisterUrlScheme`); видимый эффект зависит от наличия конкурирующего обработчика `tg://`.

### SL-6 (P2). Второй экземпляр навсегда зависает, если первый не ответил `RES:`

**Где:** `core/sandbox.cpp:216` (`connectToServer`), `393-413` (`socketConnected` пишет `CMD:show`/`OPEN:`), `426-447` (`socketReading` ждёт `RES:(\d+)_(\d+);`), `449-455` (`socketError`), `541-546` (`socketDisconnected`), `core/sandbox.h:135-143`.

Во втором экземпляре нет ни одного таймера:

```cpp
_localSocketReadData.append(_localSocket.readAll());
const auto m = QRegularExpression(u"RES:(\\d+)_(\\d+);"_q).match(_localSocketReadData);
if (!m.hasMatch()) {
    return;
}
```

Если соединение установлено, но первый экземпляр не обрабатывает сокет (main thread завис в плагине/Python-вызове, длинной синхронной инициализации, deadlock), то:

- `QLocalSocket::errorOccurred` не приходит, `disconnected` не приходит;
- второй процесс уже прошёл `QApplication`/`Sandbox::start`, но `Application` не создаёт (он на ветке `_secondInstance`), окна у него нет;
- `CommandLine`/`launch` завершился, пользователь не видит ничего; процесс висит в диспетчере задач. Повторные запуски добавляют такие же процессы (пока сокет-бэклог принимает).

Для сравнения, путь `-cleanup` аккуратно ограничен `kCleanupIpcTimeout = 10s` и `kCleanupQuitTimeout = 30s` (`sandbox.cpp:57-58`, `229-267`) — в обычном втором экземпляре таких ограничений нет.

**Минимальный фикс:** после `connectToServer`/отправки команд запускать одноразовый `QTimer` (например, 10–15 с); по срабатыванию залогировать `LOG(("Second instance: no response..."))` и корректно завершить процесс (`Quit()`/`exit(0)`), не оставляя невидимый висяк. Дополнительно можно делать fallback-попытку активации по PID/окну или показать сообщение.

**Уверенность:** высокая (по коду; воспроизводится при замороженном main thread первого экземпляра, например через отладчик).

### SL-7 (P2). Windows high-DPI: `ScreenAvailableGeometry` повторно делит отступ панели задач на DPR

**Где:** `platform/win/main_window_win.cpp:856-869`; потребители — `window/main_window.cpp:1038-1040` (`desktopRect`), `1277-1312` (`maximalExtendBy`, `canExtendNoMove`, `tryToExtendWidthBy`), `window/notifications_manager.cpp:1868-1876`.

```cpp
QRect ScreenAvailableGeometry(const QScreen *screen) {
    if (!screen) return QRect();
    auto result = screen->availableGeometry();
    const auto geometry = screen->geometry();
    const auto ratio = screen->devicePixelRatio();
    if (ratio > 0.) {
        result.moveTopLeft(geometry.topLeft() + QPoint(
            int(base::SafeRound((result.x() - geometry.x()) / ratio)),
            int(base::SafeRound((result.y() - geometry.y()) / ratio))));
    }
    return result;
}
```

В проекте закреплён Qt **6.11.2** (`Telegram/build/qt_version.py:12`). В Qt 6.11 `QScreenPrivate::updateGeometry()` получает и `geometry`, и `availableGeometry` через `QHighDpi::fromNativeGlobalPosition(...)`, т.е. обе — уже в Qt-овских device-independent координатах. Дополнительное деление разницы `available.topLeft() - geometry.topLeft()` на `devicePixelRatio` масштабирует отступ панели задач второй раз. Linux- и macOS-реализации возвращают `availableGeometry()` без изменений (`platform/linux/main_window_linux.cpp:569-571`, `platform/mac/main_window_mac.mm:344-346`).

**Пример:** primary 3840×2160 при 150%, панель задач сверху 90 native px. Qt отдаёт `geometry = (0,0,2560,1440)`, `available = (0,60,2560,1380)`. Хелпер возвращает `y = 0 + (60 - 0) / 1.5 = 40` вместо 60. `maximalExtendBy()`/`tryToExtendWidthBy()` разрешат правой колонке (профиль/настройки) вылезти на 20 DIP под панель задач; `desktopRect()` → `notifications_manager` разместит уведомления с тем же перекрытием. При нижней/правой панели задач (offset 0) ошибка не проявляется — поэтому её легко не заметить.

**Минимальный фикс:** вернуть `screen ? screen->availableGeometry() : QRect()` на Windows; либо, если обходится конкретный баг Qt, нормализовать обе геометрии одним преобразованием `QHighDpi` и не делить offset на DPR.

**Уверенность:** высокая по коду/Qt 6.11; визуально требует проверки на конфигурации «верхняя/левая панель задач + масштаб ≠ 100%».

## Что проверено (и что не стало находкой)

Проверены (чтение + сверка вызовов/сигнатур):

- `main.cpp` — порядок `OPENSSL_init_crypto(OPENSSL_INIT_NO_ATEXIT)` до создания `Launcher`; ранний выход `Launcher::Create` → 1.
- `core/launcher.cpp` — разбор CommandLine: `-debug`, `-testagent`, `-key` (lowercase + фильтр `[a-z0-9_-]`), `-workdir` (абсолютный путь + `/`), `-scale`, `-autostart`, `-fixprevious`, `-cleanup`, `-noupdate`, `-tosettings`, `-startintray`, `-quit`, `--` (лимит 8192 на аргумент); `FilteredCommandLineArguments` (указатели на `QByteArray::data()` не инвалидируются: Qt 6 `QByteArray` без SSO, данные живут в куче и переезжают move'ом); `initQtMessageLogging`/`initFFmpegMessageLogging`; `ComputeInstallationTag`; `CheckPortableVersionFolder`; `launchUpdater()` (Windows: `-finishprocess <pid> <creationTime>`, `-exename`, `-writeprotected`, кавычки, `ShellExecute`, `SW_SHOWNORMAL`, проверка результата ≥ 32).
- `core/sandbox.cpp` — `_lockFile` (hash exe + GUID), новый `_dataLock` (`tdata/exd_instance.lock`, `tryLock(3000)`), имя локального сервера, `LocalSocketPeerAllowed` (Linux SO_PEERCRED UID; Windows — true), лимит буфера клиента 1 МБ, разбор `CMD:/OPEN:/XDG_ACTIVATION_TOKEN:/CTRL:`, защита от смешивания local-file и внешнего URL, `-cleanup` c таймаутами, `-quit`, активация окна (`ActivateOtherProcess`, `ActivationWindowId`), `execExternal("show"/"quit")`.
- `core/application.cpp` — порядок `run()` (локальное хранилище → стили → трей → domain → firstShow → firstShow-finish → Start*), `-autostart` + `AutostartSkip` ранний выход, `lockByPasscode` при старте, `checkStartUrls`/`checkStartUrlsActivating`/`registerWindowActivation`, `openLocalUrl`/`openCustomUrl`, `tray.activate()`, `RegisterUrlScheme`, `Restart()`/`quitDelayed()`.
- `core/external_control.cpp` — `CTRL:`-команды: включаются только при `automation.enabled`, при выключенном показывают подтверждение с перемешанными кнопками, при passcode-locked — ошибка; `windows/activate/cycle/lock/proxy*/theme*`; отдельного обхода lock/passcode не найдено. `LocalSocketPeerAllowed` на Windows всегда true, но named pipe создаётся с default DACL (same-user), а сам `CTRL:` — opt-in; как отдельную находку не выносил.
- `mainwindow.cpp` — `setupMain`/`setupIntro`, `setupPasscodeLock`/`clearPasscodeLock`, `setupSetupEmailLock`/`clearSetupEmailLock`, `applyInitialWorkMode`, `finishFirstShow`, `handleStartFiles` (показ выбора получателя, не автоотправка).
- `window/main_window.cpp` — `firstShow`, `countInitialGeometry`, `initialPosition`, `showFromTray`, `activate`, `hideNoQuit`, `minimizeToTray`, `handleStateChanged`, `savePosition`, `refreshTitleWidget`, `applySavedPosition`; `window/window_saved_windows.cpp` — `startRestore`/`_deferUntilActivated`/`windowActivated`.
- `platform/win/main_window_win.cpp` — `initHook`, `setupNativeWindowFrame`, `setupPreviewPasscodeLock`, `updateTaskbarAndIconCounters`, `validateWindowTheme`, `workmodeUpdated`, `forceIconRefresh`, `ScreenAvailableGeometry`.
- `tray.cpp`, `platform/win/tray_win.cpp`, `platform/linux/tray_linux.cpp` — создание/обновление значка, меню, `has()`, `hasTrayMessageSupport`, клики.
- `-testagent`: в релизе без `TDESKTOP_RELEASE_TEST_HARNESS` харнесс не компилируется (`telegram_options.cmake:56-61`, OFF по умолчанию; сборка с ним запрещена вместе с LTO); сам флаг меняет только debug-логи/CRT-обработчики, не является обходом аутентификации. Отдельной находкой не вынес.
- Известный дефект **B7** (два конкурирующих crash-обработчика, `core/launcher.cpp:402` vs `core/application.cpp:219`) не дублирую — он уже зафиксирован в `docs/MAWGRAM_CODE_MAP.md`.

Не покрывалось этой зоной: установщик/автообновление, плагинный runtime/Python, deep-link хендлеры по существу (кроме стартовой точки), восстановление вкладок/чатов, настройки.

## Ограничения

- Только статический анализ; приложение не собиралось и не запускалось. Для утверждений о Qt использованы исходники pinned-версии 6.11.2; для `lib_base` (в workspace-чекауте сабмодуль пустой) — исходники `desktop-app/lib_base` и локальный build-checkout.
- Визуальные эффекты SL-3/SL-4/SL-7 и Linux-сценарий SL-1 требуют runtime-подтверждения на соответствующих ОС/масштабах; это не меняет выводов о причинах в коде.
- Severity: использована шкала из шапки; P1 у SL-1 — потому что в своём сценарии приложение становится полностью недоступным (окно скрыто, трея нет). Остальные находки — P2: визуальные/UX-дефекты или краевые сценарии без потери данных.
