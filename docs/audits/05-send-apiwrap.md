# 05. Отправка, редактирование, удаление, ApiWrap, read receipts, синхронизация

- **Репозиторий:** `MawGram-main`, HEAD `dc8eeca`
- **Режим:** read-only аудит; исходники репозитория не изменялись
- **Зона:** `ApiWrap`, `sendMessage`/`sendMedia`/`sendFiles`, отправка и редактирование, удаление, `markContentsRead`, Ghost/KeepUnread, read receipts, обновление истории и `messages.getDifference`
- **Шкала:** P0 — падение или критическая утрата функциональности; P1 — заметный дефект или обход приватности в основном сценарии; P2 — локальный, редкий или производительный дефект

## Краткое резюме

Выявлено **7 находок: 5 P1 и 2 P2, P0 нет**. Главные проблемы:

1. **«Нечитайка» не сохраняет локальную непрочитанность.** Включение режима ставит `unreadMark`, но первое же открытие чата снимает его в `readInboxTillNeedsRequest()`, а `readInboxTill()` сдвигает локальный `inboxReadBefore` и обнуляет `unreadCount`. `KeepUnread` проверяется только позже — в `sendReadRequest()`, когда локальное состояние уже изменено. Дополнительно обсуждения/темы и сохранённые подписки вообще не проверяют `KeepUnread` при отправке `readDiscussion`/`readSavedHistory`.
2. **Стандартное «Отметить прочитанным» не доходит до сервера при дефолтном `ghost_read=true`.** Явные действия из `MarkAsReadThread` (контекстное меню, быстрые действия, папки) не выдают `AllowGhostRead`, поэтому `sendReadRequest()` принимает их за ghost-чтение и не отправляет `readHistory`/`channels.readHistory`. Кастомное «Прочитать все» в главном меню allowance выдаёт и работает — то есть поведение несогласовано.
3. **Отмена отправки плагином теряет набранный текст.** `sendMessage` возвращает `void`; после `Cancel` (или `Modify` с пустым текстом) вызывающий код всё равно очищает поле и сохраняет пустой черновик.
4. **Удалённые сообщения и история правок лежат в `tdata` в открытом виде.** `tdata/exd_deleted/...` и `tdata/exd_edits/...` пишутся обычными `QFile`/`QDataStream`, вне штатного шифрования локального хранилища; для истории правок нет ни очистки, ни срока хранения.

## Таблица находок

| ID | P | Файл:строка | Причина и эффект | Минимальный фикс |
|---|---|---|---|---|
| S-01 | **P1** | `Telegram/SourceFiles/history/history.cpp:2386-2397`<br>`Telegram/SourceFiles/data/data_histories.cpp:291-353`, `756-765`<br>`Telegram/SourceFiles/window/window_peer_menu.cpp:736-771` | Заявленный в коммите `73932dc` режим «Keep selected chats unread locally» не сохраняет локальную непрочитанность. `readInboxTillNeedsRequest()` безусловно снимает `unreadMark` через `changeDialogUnreadMark(this, false)`; затем `readInboxTill()` делает `setInboxReadTill(tillId)` и `setUnreadCount(*stillUnread)` (обычно 0). `KeepUnread` проверяется только в `sendReadRequest()` и подавляет лишь сетевой запрос. Достаточно открыть чат — бейдж и метка непрочитанного исчезают. | Проверять `KeepUnread(peer)` до снятия `unreadMark` и до локального `setInboxReadTill`/`setUnreadCount`: в `readInboxTill()` ранний выход без изменения локального read state, в `readInboxTillNeedsRequest()` не трогать `unreadMark`; сетевой запрос не отправлять. |
| S-02 | **P1** | `Telegram/SourceFiles/menu/menu_mark_as_read.cpp:91-114`<br>`Telegram/SourceFiles/data/data_histories.cpp:756-765`<br>`Telegram/SourceFiles/extera/extera_config.cpp:53`<br>для сравнения: `Telegram/SourceFiles/window/window_main_menu.cpp:897-905`, `Telegram/SourceFiles/extera/extera_ai_chat.cpp:613-623` | При `ghost_read=true` (значение по умолчанию) `MarkAsReadThread()` вызывает `readInbox()`/`readTillEnd()` без `AllowGhostRead`. `Histories::sendReadRequest()` видит `GhostRead()` и `ConsumeGhostRead(peer)==false`, помечает запрос как ghost-чтение и не отправляет `messages.readHistory`/`channels.readHistory`. В результате явное «Отметить прочитанным» из контекстного меню, quick action, меню папки или chat preview меняет только локальное состояние; сервер и другие устройства остаются непрочитанными. Кастомное «Прочитать все» (`window_main_menu.cpp:899`) allowance ставит и реально читает на сервере. | Сделать явное чтение отдельным флагом (`readInbox(..., explicitRead)` / `AllowGhostRead`) и передавать его из `MarkAsReadThread`; заодно снимать `KeepUnread` для этого peer. Не полагаться на одноразовый `std::set<uint64>`: для форума/нескольких тем один токен PeerId расходуется первым же `ReadDiscussion`. |
| S-03 | **P1** | `Telegram/SourceFiles/data/data_replies_list.cpp:990-1008`<br>`Telegram/SourceFiles/data/data_saved_sublist.cpp:649-672`<br>сравнить: `Telegram/SourceFiles/apiwrap.cpp:1488-1492`, `1518-1524`; `Telegram/SourceFiles/data/data_histories.cpp:758-765` | `RepliesList::sendReadTillRequest()` и `SavedSublist::sendReadTillRequest()` проверяют только `Extera::GhostRead()`; `Extera::KeepUnread()` в них отсутствует. При выключенном глобальном ghost-read открытие темы/обсуждения в канале или сохранённой подписки в монофоруме отправляет `messages.readDiscussion`/`messages.readSavedHistory`, несмотря на включённую «Нечитайку» для этого чата. Это прямой обход per-chat приватности, хотя основной `Histories::sendReadRequest()` и `markContentsRead` KeepUnread уважают. | В обоих методах повторить схему `Histories::sendReadRequest()`: сначала вычислить explicit-allowance, затем `if (!explicitAllowed && (KeepUnread(peerId) || GhostRead())) return;` — и только потом отправлять запрос. |
| S-04 | **P1** | `Telegram/SourceFiles/apiwrap.cpp:4828-4850`, `4877-4879`, `4912-4915`<br>`Telegram/SourceFiles/history/history_widget.cpp:6334-6341`<br>`Telegram/SourceFiles/history/view/history_view_chat_section.cpp:2813-2827`<br>`Telegram/SourceFiles/extera/extera_plugins.cpp:2765-2791`; `Telegram/SourceFiles/extera/python/extera_host.py:599-662` | Send-hook плагина поддерживает `Cancel` и `Modify`. При `Cancel` `ApiWrap::sendMessage()` молча возвращается; при `Modify` с пустым текстом (без web page) `CutPart()` не выполняет ни одной итерации — сообщение также не создаётся. Но `HistoryWidget::sendTextWithTags()` после вызова безусловно делает `clearFieldText()` и `saveDraftWithTextNow()`, а `ChatWidget::sendTextWithTags()` — `_composeControls->clear(...)`. В итоге отменённое плагином сообщение исчезает из поля ввода и черновика, хотя не отправлено и не показано в истории; для `CanSendTexts == false` (`apiwrap.cpp:4877-4879`) путь такой же, причём звук отправки `Maw::Bass::Play(Send)` на строке 4855 уже проигран. | Заставить `ApiWrap::sendMessage()` возвращать результат (`sent/cancelled/rejected`) или проверять появление локального сообщения по `nextLocalMessageId`. Очищать поле/черновик только при реально созданном сообщении; при `Cancel`/пустом `Modify`/отказе прав сохранять введённый текст и черновик. Пустой результат `Modify` трактовать как отмену, а не как успешную отправку. |
| S-05 | **P2** | `Telegram/SourceFiles/apiwrap.cpp:1518-1541` против `1481-1516`<br>`Telegram/SourceFiles/history/history_item.cpp:1950-1977`, `2006-2023`<br>вызовы: `media/view/media_view_overlay_widget.cpp:1427-1433`, `window/notifications_manager.cpp:1612-1614`, `history/history_widget.cpp:4917-4919`, `4962`, `history/view/history_view_chat_section.cpp:5495-5496`, `5580`, `5601` | Одиночный `ApiWrap::markContentsRead(item)` при `Extera::GhostRead()` выходит **до** `item->markContentsRead(true)` (`apiwrap.cpp:1522-1524`), тогда как батчевый `markContentsRead(items)` сначала помечает локальные флаги, а ghost-проверку делает только перед сетевым запросом (`1488-1502`). При дефолтном `ghost_read=true` одиночные пути (уведомление, медиа-оверлей, новое сообщение внизу, реакция) не сбрасывают локальные unread mention/media/reaction/poll и не запускают `requestUnreadReactionsAnimation`; при выключенном `exd_save_ttl` также не взводится таймер удаления TTL-медиа (`markMediaAndMentionRead`, `history_item.cpp:1967-1976`). До батч-разметки/перерисовки состояние остаётся «непрочитанным». | В одиночной версии сначала проверить `KeepUnread`, затем вызвать `item->markContentsRead(true)`, и только после этого делать `if (Extera::GhostRead()) return;`. То есть повторить порядок батчевой версии: локальное чтение — всегда, сетевой read-request — только без ghost. |
| S-06 | **P1** | `Telegram/SourceFiles/data/data_session.cpp:2335-2344`, `2404-2424`, `2447-2456`, `2511-2570`<br>`Telegram/SourceFiles/extera/extera_menu.cpp:481-512`<br>`Telegram/SourceFiles/settings/sections/settings_extera.cpp:5341-5359` | Удалённые сообщения (`ayu_keep_deleted`, по умолчанию `true`) и история правок (`ayu_edit_history`, по умолчанию `true`) сохраняются в `tdata/exd_deleted/<user>/<peer>.bin` и `tdata/exd_edits/<user>/<peer>.bin` обычными `QFile` + `QDataStream`: в первом — сырой `MTPMessage` (текст и метаданные), во втором — все предыдущие тексты сообщений. Штатное локальное хранилище `tdata` шифруется локальным/парольным ключом (`storage/details/storage_file_utilities.cpp:535-615`, `storage/localstorage.cpp:381-395`), а эти файлы — нет. Кнопка «Очистить удалённые» (`settings_extera.cpp:5341-5359` → `exteraClearDeleted`) чистит только `exd_deleted`; для `exd_edits` нет ни кнопки, ни лимита, ни срока. Файлы переживают блокировку приложения passcode и читаются с диска как plaintext. | Хранить записи в штатном encrypted local storage (или шифровать тем же локальным ключом), добавить очистку/срок хранения для `exd_edits`, очищать оба хранилища при logout/смене аккаунта и хотя бы документировать локальное хранение удалённого. |
| S-07 | **P2** | `Telegram/SourceFiles/history/history.cpp:701-720`<br>`Telegram/SourceFiles/data/data_session.cpp:2347`, `2363-2378`, `2486-2501`<br>`Telegram/SourceFiles/extera/extera_config.cpp:58` | При `ayu_keep_deleted=true` (по умолчанию) `exteraRemember()` вызывается для каждого созданного `HistoryItem`, включая сообщения, загружаемые слайсами при скролле, а не только новые. Каждое сообщение сериализуется `message.write(buffer)` в новый `QByteArray` и кладётся в `_exteraRaw`; лимит `kExteraRawLimit = 15000` (и проверка `>` до вставки даёт до 15001 записи). Даже если пользователь ничего не удаляет, в памяти висит до 15 тысяч сырых TL-сообщений (плюс `_exteraStored`/`_exdEdits`), что даёт лишние аллокации и десятки МБ на больших чатах; при загрузке истории/скролле это выполняется на каждое сообщение. | Снизить лимит/сделать его адаптивным к профилю оптимизации и считать по байтам; хранить только компактные текст+сущности/метаданные, а не полный `MTPMessage`; обрезать кэш после вставки; в перспективе — ленивое сохранение только для сообщений, которые реально были удалены. |

## Подробности по находкам

### S-01. «Нечитайка» сбрасывается при открытии чата

Цепочка при открытии чата с включённым `KeepUnread`:

1. Пользователь включает пункт «Нечитайка» (`window_peer_menu.cpp:754-771`): `SetKeepUnread(peer, true)` и `changeDialogUnreadMark(history, true)`.
2. При чтении `Histories::readInboxTill()` вызывает `history->readInboxTillNeedsRequest(tillId)` (`data_histories.cpp:291`). Внутри `history.cpp:2390-2392` срабатывает `if (unreadMark()) owner().histories().changeDialogUnreadMark(this, false);` — метка непрочитанного снимается и локально, и на сервере.
3. `readInboxTill()` (строки 326-353) всё равно сохраняет `state.willReadTill`, запускает отправку и в конце выполняет `history->setInboxReadTill(tillId); history->setUnreadCount(*stillUnread);`. Для обычного открытого чата `stillUnread == 0`, поэтому бейдж и локальное read-состояние становятся «прочитано».
4. `KeepUnread` встречается только в `sendReadRequest()` (`data_histories.cpp:758-765`) и в `markContentsRead`; он предотвращает сетевой `readHistory`, но не отменяет шаги 2-3.

### S-02. Явное прочтение и GhostRead

`GhostRead()` по умолчанию `true` (`extera_config.cpp:53`). `AllowGhostRead` выставляется только в пяти местах: `core/application.cpp:363`, `366` (после отправки сообщения), `window/window_main_menu.cpp:899` (кастомное «Прочитать все»), `extera/extera_ai_chat.cpp:598`, `617` (AI-действия). В `MarkAsReadThread()` его нет:

- `menu/menu_mark_as_read.cpp:91-114` — единая точка для контекстного меню (`window/window_peer_menu.cpp:741-747`), быстрых действий (`dialogs/dialogs_quick_action.cpp:136-143`), списка диалогов (`dialogs/dialogs_inner_widget.cpp:7114-7118`), `local_url_handlers` (`2044-2049`) и `window_chat_preview` (`84-87`);
- `Histories::sendReadRequest()` (`data_histories.cpp:756-765`) при `GhostRead() && !ConsumeGhostRead(peer)` выставляет `sentReadDone = true`, `sentReadTill = 0`, запоминает ghost-till и **не создаёт MTP-запрос**.

Поэтому при дефолтных настройках стандартное «Отметить прочитанным» чисто локальное; именно кастомное «Прочитать все» в главном меню добавляет `AllowGhostRead` и реально меняет read-state на сервере. Это подтверждает, что явное прочтение должно обходить ghost, а стандартная точка входа просто пропущена.

### S-03. KeepUnread не проверяется в обсуждениях и подписках

`RepliesList::sendReadTillRequest()` (`data_replies_list.cpp:990-1008`) вызывает `messages.readDiscussion` после единственной проверки:

```cpp
if (Extera::GhostRead()
    && !Extera::ConsumeGhostRead(_history->peer->id.value)) {
    return;
}
```

`SavedSublist::sendReadTillRequest()` (`data_saved_sublist.cpp:649-672`) устроен так же, только с `parentChat->id.value` и `messages.readSavedHistory`. Оба не проверяют `Extera::KeepUnread(...)`. При `ghost_read=false` прочтение темы/обсуждения/сохранённой подписки отправляет read-запрос, хотя пользователь включил «Нечитайку» именно для этого peer. Для основного `Histories::sendReadRequest()` и `markContentsRead` такая проверка есть, поэтому поведение путей расходится.

### S-04. Cancel от send-hook теряет черновик

`SendManager`/`OnSendMessage` (`extera_plugins.cpp:2765-2791`) умеет вернуть `SendStrategy::Cancel` или `Modify`; Python-хост (`extera_host.py:599-662`) может вернуть `{"strategy":"cancel"}` и при `HookStrategy.CANCEL`, и при `VirtualParam.returnEarly`. В `ApiWrap::sendMessage()`:

```cpp
if (hook.strategy == Extera::Plugins::SendStrategy::Cancel) {
    return;
}
```

Функция `void`, и вызывающий код об этом не узнаёт. В `HistoryWidget::sendTextWithTags()` (`history_widget.cpp:6334-6341`) после возврата из `sendMessage` безусловно идут `clearFieldText()` и `saveDraftWithTextNow()`; в `ChatWidget::sendTextWithTags()` (`history_view_chat_section.cpp:2813-2827`) — `_composeControls->clear(justMarkingAsRead)`. Аналогично `Modify` с пустым текстом: цикл `while (TextUtilities::CutPart(...))` (`apiwrap.cpp:4912-4915`) не выполняется, сообщение не создаётся, а поле всё равно очищается. Возврат `CanSendTexts == false` (`apiwrap.cpp:4877-4879`) также происходит до создания локального сообщения, и при этом `Maw::Bass::Play(Sound::Send)` (строка 4855) уже проигран.

### S-05. GhostRead и одиночный markContentsRead

Батчевый `markContentsRead(items)` (`apiwrap.cpp:1481-1516`) сперва проходит по `items`, проверяет `KeepUnread`, вызывает `markContentsRead(true)` и собирает ID, и только потом делает `if (Extera::GhostRead()) return;`. Одиночная версия (`1518-1541`) наоборот:

```cpp
if (!item->isRegular() || Extera::KeepUnread(...)) {
    return;
} else if (Extera::GhostRead()) {
    return;
}
if (!item->markContentsRead(true)) {
    return;
}
```

`HistoryItem::markContentsRead()` (`history_item.cpp:2006-2023`) не только запускает запрос: он снимает `HasUnreadReaction`, `MediaIsUnread`/`MentionsMe`, `HasUnreadPollVote`, обновляет unread-счётчики и при `fromThisClient` запускает анимацию реакций; `markMediaAndMentionRead()` (`1950-1977`) взводит таймер уничтожения для ещё не сохранённых TTL-медиа. Одиночные вызовы есть в `OverlayWidget::markTimedMediaRead()` (`media_view_overlay_widget.cpp:1427-1433`), `notifications_manager.cpp:1612-1614`, `history_widget.cpp:4917-4919` и `4962`, `history_view_chat_section.cpp:5495-5496`, `5580`, `5601`. При дефолтном `ghost_read=true` они оставляют локальные unread-флаги до следующей батч-разметки/перерисовки, а в просмотре медиа и ответе из уведомления — и дольше. Напомню, `exd_save_ttl` по умолчанию `true`, поэтому проблема с TTL актуальна для пользователей, выключивших сохранение TTL-медиа.

### S-06. Plaintext-хранение удалённых и истории правок

`ExteraDeletedPath` — `cWorkingDir() + "tdata/exd_deleted/" + userId + "/" + peerId + ".bin"` (`data_session.cpp:2335-2344`). `exteraMarkDeleted()` (`2404-2424`) пишет туда сырой `QByteArray`, полученный сериализацией `MTPMessage` в `exteraRemember()` (`2373-2377`), через `QFile::open(QIODevice::WriteOnly | QIODevice::Append)`. `ExdEditsPath` (`2447-2456`) и `exdRememberEdit()` (`2550-2570`) пишут туда `QString` предыдущего текста через `QDataStream`, также без шифрования. `exteraClearDeleted()` (`2426-2445`) удаляет только `exd_deleted` и память `_exteraStored`; `_exdEdits`/`exd_edits` не очищаются — в настройках есть только кнопка «Очистить удалённые» (`settings_extera.cpp:5341-5359`). Штатное `tdata` шифрует локальный кэш/настройки (см. `storage/localstorage.cpp:381-395`; ключ passcode — `storage/details/storage_file_utilities.cpp:535-615`), а эти файлы — нет. При включённом `ayu_keep_deleted`/`ayu_edit_history` (оба `true` в `extera_config.cpp:58`, `61`) копия `tdata` или чтение диска раскрывает удалённые сообщения и все прошлые редакции даже при включённом passcode.

### S-07. Накладные расходы `_exteraRaw`

`History::createItem()` (`history.cpp:701-720`) для каждого нового `HistoryItem` вызывает `owner().exteraRemember(peer->id, id, message)`. `exteraRemember()` (`data_session.cpp:2363-2378`) при `SaveDeleted()` (по умолчанию `true`, `extera_config.cpp:58`) сериализует весь `MTPMessage` в `mtpBuffer`, копирует его в `QByteArray` и кладёт в `std::map<FullMsgId, QByteArray> _exteraRaw`. Ограничение — `kExteraRawLimit = 15000` (`2347`), причём проверка стоит до вставки (`2370-2372`), поэтому реальный максимум — 15001 запись. `exteraRemember()` вызывается и при загрузке исторических слайсов (`createItems` → `createItem`), то есть при скролле длинного чата в кэш последовательно попадают все увиденные сообщения, даже если ни одно не будет удалено. При выключенном сохранении удалённых кэш не пополняется, но включён он по умолчанию. Помимо `_exteraRaw` в памяти живут LRU-кэши `_exteraStored`/`_exdEdits` (`2486-2501`), а `exdEditsFor()` при каждом открытии меню читает и копирует весь файл правок peer (`extera_menu.cpp:481-512`).

## Что проверено

- **`ApiWrap` и отправка:** `Telegram/SourceFiles/apiwrap.cpp` — `sendMessage` (включая split, web page, draft, `sendMessageFail`, плагинный send-hook, `Maw::Bass::Play`, `ConvertPremiumEmojiForSending`), `sendFiles`, `sendFile`, `sendMedia*`, `sendInlineResult`, `editMedia`, read/delete helpers, `markContentsRead` (обе версии), `requestHistory`, `applyAffectedMessages`; `api/api_editing.cpp`, `api/api_views.cpp`, `api/api_send_progress.cpp`, `api/api_updates.cpp` (`exdGhostPoll`, `updateOnline`, обработка update/difference).
- **Read receipts и KeepUnread:** `data/data_histories.cpp` (`readInbox`, `readInboxTill`, `sendReadRequests`, `sendReadRequest`, `deleteMessages`); `data/data_session.cpp` (`exdGhostRead*`, `exdRememberEdit`, `exdEditsFor`, удалённые записи); `data/data_replies_list.cpp`, `data/data_saved_sublist.cpp`, `data/data_stories.cpp`; `history/history.cpp` (`applyDialog`, `applyInboxReadUpdate`, `exdApplyGhostRead`, `readInboxTillNeedsRequest`, срезы с deleted); `history/history_item.cpp` (`markContentsRead`, `markMediaAndMentionRead`, `applyEdition`, TTL); `history/history_widget.cpp`, `history/view/history_view_chat_section.cpp`, `history/history_inner_widget.cpp`, `media/view/media_view_overlay_widget.cpp`, `window/notifications_manager.cpp`.
- **Меню и явные действия:** `menu/menu_mark_as_read.cpp`, `window/window_peer_menu.cpp`, `window/window_main_menu.cpp`, `extera/extera_ai_chat.cpp`, `history/view/history_view_subsection_tabs.cpp`, `dialogs/dialogs_quick_action.cpp`, `dialogs/dialogs_inner_widget.cpp`.
- **Настройки и плагинный send-hook:** `extera/extera_config.{h,cpp}` (дефолты `ghost_read`, `ayu_keep_deleted`, `ayu_edit_history`, `exd_save_ttl`), `extera/extera_plugins.cpp` (`OnSendMessage`, `SendStrategy`), `extera/python/extera_host.py` (`_send_hook`), `extera/python/base_plugin.py` (`on_send_message_hook`).
- **Удаление и UI:** `boxes/delete_messages_box.cpp`, `settings/sections/settings_extera.cpp` (кнопка очистки удалённого), `extera/extera_menu.cpp` (история правок), `data/data_forum_topic.cpp`.
- **История изменений:** `git show 73932dc`, `0448b4d`, `905b61e` (ghost/unread-режим и правки после ревью); HEAD `dc8eeca`.
- **Ограничения:** сборка и запуск приложения не выполнялись; выводы статические, подкреплены трассировкой путей вызовов и состояний. Не проверялись в рантайме реальные ответы MTProto, порядок прихода update-ов, отрисовка UI и полный цикл плагинов. `git -C MawGram-main status --short` до записи отчёта был пуст; исходники `MawGram-main` не изменялись.
