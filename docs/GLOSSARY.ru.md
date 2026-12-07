# Глоссарий русского перевода Spidy VR

Термины ниже взяты из официальной русской локализации Marvel's Spider-Man Remastered
(теги `CTRL_*`, `MOVES_*`, `KEY_BINDING_*`, `TUT_*`, `HELP_*`, `HUD_*`, `MAP_ICON_*`).
Где официального термина нет, он отмечен как **свой**.

Правила:

- Бренды, названия устройств, API и файлов не переводятся: `NVIDIA`, `DLSS`, `AMD`, `SteamVR`,
  `OpenXR`, `Virtual Desktop`, `Quest 3`, `bHaptics`, `Discord`, `Ko-fi`, `GitHub`, `Steam`,
  `Epic Games Store`, `Spidy`, `Barlow`, имена файлов и параметров.
- Официальный термин важнее буквального перевода. Если термин игры звучит непривычно
  («эжектор паутины», «усесться»), в интерфейсе мода он всё равно используется.
- Числа и формат-строки (`%d`, `%.2f`, `%s`) не меняются; десятичный разделитель — точка.
- Названия кнопок геймпада: `A`, `B`, `X`, `Y`, `LB`, `RB`, `LT`, `RT`, `L3`, `R3`, `D-pad`.

## Управление и движение

| Английский | Русский | Источник / примечание |
|---|---|---|
| Swing | Раскачка | `CTRL_MAP_SWING` |
| Sprint / Run | Бег | `CTRL_MAP_SWING` |
| Web Zip | Подтягивание на паутине | `CTRL_ACTION_WEBZIP` |
| Zip to Point | Подтягивание к точке | `KEY_BINDING_ZIP_TO_POINT` |
| Point Launch | Прыжок из точки | `CTRL_ACTION_POINTLAUNCH` |
| Perch | Усесться | `CTRL_MAP_PERCH_DIVE` |
| Dive | Пикирование | `CTRL_ACTION_DIVE` |
| Wall Run | Бег по стене | `MOVES_WALLRUN_TITLE` |
| Wall Crawl | Лазание по стенам / ползти по стене | `HELP_PENTHOUSE_WALLCRAWL` |
| Web Tunnel | Паутинный тоннель | `CTRL_ACTION_WEBTUNNEL` |
| Jump | Прыжок | `CTRL_MAP_JUMP` |
| Dodge | Уклонение | `CTRL_ACTION_DODGE` |
| Perfect Dodge | Идеальное уклонение | `MOVES_PERFECTDODGE_TITLE` |
| Air Trick | Воздушная акробатика | `MOVES_AIRTRICKS_TITLE` |
| Aim | Прицеливание / прицелиться | `ACCESS_AIMTOGGLE_TITLE` |
| Scan / Ping | Сканирование / сканировать | `TUT_SCANFORENEMIES` |
| Spider-Sense | Паучье чутьё | `ACCESS_HCSPIDERSENSE_TITLE` |

## Бой

| Английский | Русский | Источник / примечание |
|---|---|---|
| Combat | Бой / ближний бой | `CONTROLS_HEADER_GAMEPLAY_TITLE` |
| Combo | Серия | `CHALLENGE_COMBAT_RESULT_HIGHESTCOMBO_SCORE` |
| Counter | Контратака | `HUD_MSG_COUNTER` |
| Finisher | Добивание | `KEY_BINDING_FINISHER` |
| Takedown | Нокаут | `MSG_CTNS_GADGET_TRIPLE` |
| Stealth Takedown | Бесшумный нокаут | `CTRL_STEALTHTAKEDOWN` |
| Perch Takedown | Нокаут сверху | `CTRL_ACTION_PERCHTAKEDOWN` |
| Air Launch | Подбрасывание в воздух | `MOVES_AIRLAUNCH_TITLE` |
| Ground Strike | Удар по земле | `MOVES_GROUNDSTRIKE_TITLE` |
| Web Strike | Паутинный удар | `MOVES_WEBSTRIKE_TITLE` |
| Web Throw | Бросок на паутине | `MOVES_WEBGRAB_TITLE` |
| Air Throw | Бросок в воздухе | `MOVES_AIRTHROW_TITLE` |
| Air Yank | Подъём в воздух | `MOVES_AIRYANK_TITLE` |
| Break Block | Пробитие блока | `CTRL_ACTION_BREAKBLOCK` |
| Brute | Громила | `UI_HELP_FINISH_BRUTE` |
| Focus | Концентрация | `HUD_FOCUS_BAR_FULL` |
| Focus Bar | Сегмент концентрации | `HUD_LEVEL_UP_FOCUS` |
| Suit Power | Функция костюма | `HUD_SUITPOWER_HEADER` |
| Web Blossom | Паутинный цветок | `SUITPOWER_UPGRADE_DEATHBLOSSOM_TITLE` |

## Паутина и гаджеты

| Английский | Русский | Источник / примечание |
|---|---|---|
| Web Shooter | Эжектор паутины | `CTRL_ACTION_WEBSHOOTER` |
| Web | Паутина / заплести паутиной | `TUT_WEBENEMIESTOWALLS` |
| Gadget | Гаджет | `GADGET_*` |
| Gadget Select / Gadget Wheel | Селектор гаджетов / колесо гаджетов | `KEY_BINDING_GADGET_SELECT`; «колесо» — свой термин мода |
| Impact Web | Ударная паутина | `GADGET_IMPACTWEB` |
| Electric Web | Электропаутина | `GADGET_ELECTRICWEB` |
| Trip Mine | Мина-ловушка | `GADGET_TRIPMINE` |
| Web Bomb | Паутинная бомба | `TECHWEB_UPGRADE_WEBBOMB_DESC` |
| Spider-Bot | Паукобот | `HELP_GEN_SPIDERBOTSYNC` |
| Spider-Drone | Дрон-паук | `GADGET_SPIDERDRONE` |
| Suspension Matrix | Левитационная матрица | `GADGET_AIRLAUNCHER` |
| Concussive Blast | Оглушающая волна | `GADGET_SHOCKERBLAST` |
| Web Line | Паутинная линия | **свой**; режим мода `WEB LINES` |
| Web Tie | Паутинная стяжка | **свой**; режим мода `WEB TIE` |
| Web Grab | Захват паутиной | **свой**; в игре близко `YANK AND THROW` — «Броски предметов» |

## Город и активности

| Английский | Русский | Источник / примечание |
|---|---|---|
| Crime | Преступление | `CTNS_SS_CRIMEINTRO_AVAILABLE` |
| Challenge | Испытание | `CHALLENGE_GEN_BTN_ABANDON` |
| Backpack | Рюкзак | `ITEM_BACKPACK` |
| Landmark | Достопримечательность | `HUD_COUNTER_LANDMARKS_FOUND` |
| Research Station | Научная станция | `MAP_ICON_RESEARCHSTATION` |
| Enemy Base | Вражеская база | `MAP_ICON_TYPE_FACTION_BASE` |
| Surveillance Tower | Охранная вышка | `MAP_ICON_TOWER` |
| Bonus Objective | Дополнительная цель | `HUD_TASK_COMPLETE_BONUSOBJECTIVES` |
| Base Token | Жетон базы | `ITEM_BASE_TOKEN_DESC` |
| Landmark Token | Жетон достопримечательности | `HUD_MSG_LANDMARK_TOKEN_ADDED` |

## Интерфейс и настройки

| Английский | Русский | Источник / примечание |
|---|---|---|
| Settings | Настройки | пункт меню игры; сама игра пишет «Параметры» (`TEXT_OPTIONS`), форк для единообразия пишет «Настройки» |
| Options | Параметры / Опции | `LAUNCHER_OPTIONS` |
| Graphics | Графика | `SETTINGSCATEGORY_GRAPHICS` |
| Display | Экран | `SETTINGSCATEGORY_DISPLAY` |
| Audio | Звук | `SETTINGS_AUDIO_TAB` |
| Controls | Управление | `CIRCUIT_HELP_BTN_HEADER` |
| Gameplay | Игровой процесс | `CONTROLS_HEADER_GAMEPLAY_TITLE` |
| Accessibility | Доступность | `SETTINGS_ACCESSIBILITY_TAB` |
| Difficulty | Сложность | `TEXT_DIFFICULTY` |
| Subtitles | Субтитры | `SETTINGS_SUBTITLES` |
| Vibration | Вибрация | `SETTINGS_VIBRATION` |
| Haptic Feedback | Тактильные эффекты | `AUDIO_CONTROLLER_AUDIOHAPTICS_ENABLED_TITLE` |
| Vignette | Виньетирование / виньетка | `PCGRAPHICSSETTINGS_VIGNETTE` |
| Field of View | Поле зрения | `PCGRAPHICSSETTINGS_FOVCORRECTION` |
| Motion Blur | Эффект скорости | `VISUAL_MOTIONBLUR` |
| Ray Tracing | Трассировка лучей | `PCGRAPHICSSETTINGS_RAYTRACING` |
| Upscaling | Масштабирование | `PCGRAPHICSSETTINGS_UPSCALING_UPPERCASE` |
| Refresh Rate | Частота обновления | `PCDISPLAYSETTINGS_REFRESHRATE` |
| Brightness | Яркость | `PCDISPLAYSETTINGS_BRIGHTNESS` |
| Calibration | Калибровка | `PCGRAPHICSSETTINGS_CALIBRATION_UPPERCASE` |
| Camera | Камера | `CTRL_MAP_CAMERA` |
| Continue | Продолжить | `TEXT_CONTINUE` |
| Resume | Продолжить | `PAUSE_OPTION_RESUME` |
| New Game | Новая игра | `TEXT_NEW_GAME` |
| Load Game | Загрузка игры | `TEXT_LOAD_GAME` |
| Save | Сохранить | `BTN_PHOTO_SAVE` |
| Quit / Exit | Выйти / Выход | `LAUNCHER_QUIT` |
| Reset | Сбросить / Сброс | `BTN_MENU_RESETOPTION` |
| Default | По умолчанию | `PHOTO_SELFIE_EMOTE_DEFAULT` |
| Cancel | Отмена | `BTN_CANCEL` |
| Back | Назад | `BTN_MENU_BACK` |
| On / Off | Вкл. / Откл. | `PCDISPLAYSETTINGS_ON` |
| Toggle | Перекл. | `ACCESS_TOGGLE_TOGGLE_TITLE` |
| Hold | Удерж. / удерживать | `ACCESS_TOGGLE_HOLD_TITLE` |
| Tap / Press | Нажать / нажимать | `BUTTON_TAP_R1` |
| Left / Right / Up / Down | Влево / вправо / вверх / вниз | `KEY_ARROW_*` |

## Термины VR-мода

Официальной локализации у этих понятий нет — это решения форка. Их нужно использовать
единообразно во всём интерфейсе, оверлеях и подсказках.

| Английский | Русский | Примечание |
|---|---|---|
| START VR | ЗАПУСТИТЬ VR | кнопка лаунчера; глагол в инфинитиве, как у кнопок игры |
| Play | Играть | вкладка лаунчера |
| Options | Настройки | вкладка лаунчера (в игре — «Параметры») |
| Controls | Управление | вкладка лаунчера |
| About | О программе | вкладка лаунчера |
| Diagnostics | Диагностика | раздел лаунчера |
| Profiles | Профили | блок настроек |
| Add shortcuts | Добавить ярлыки | кнопка лаунчера |
| Re-check | Проверить снова | кнопка лаунчера |
| Update now | Обновить сейчас | кнопка обновления |
| Open the Spidy folder | Открыть папку Spidy | кнопка |
| Grip | Грипс | кнопка захвата VR-контроллера; в подписях — «грипс» |
| Trigger | Курок | как в официальных подсказках игры |
| Stick | Стик | |
| Stick click | Нажатие стика | |
| Comfort Vignette | Виньетка комфорта | затемнение краёв обзора |
| Snap Turn | Поворот рывками | дискретный поворот |
| Smooth Turn | Плавный поворот | |
| Seated | Сидя | режим игры сидя |
| Standing | Стоя | режим игры стоя |
| Height | Рост | калибровка роста |
| Body | Тело | отображение тела персонажа |
| Hands | Руки | |
| Cutscene | Кат-сцена | |
| First-person cutscenes | Кат-сцены от первого лица | опция лаунчера |
| Cutscene head tracking | Отслеживание головы в кат-сценах | опция |
| Switch to game screen | Переключиться на экран игры | пункт меню паузы |
| VR Setup | Настройка VR | раздел «СЕТАП SPIDY VR» |
| Session report | Отчёт о сессии | файл в `reports/` |
| Web shooter | Эжектор паутины | официальный термин игры |
| Web swinging | Раскачка на паутине | |
| Wall crawling | Лазание по стенам | |
| Web line | Паутинная линия | режим `WEB LINES` |
| Web tie | Паутинная стяжка | режим `WEB TIE` |
| Haptics | Тактильная отдача | |
| Headset | Шлем | VR-шлем |
| Runtime | Среда выполнения / runtime | `OpenXR runtime` не переводится |
| Desktop | Рабочий стол | |
