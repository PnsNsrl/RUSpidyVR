# Linux (Steam Proton): экспериментально

Spidy собрана для Windows. На Linux она работает внутри Proton-сессии игры, запускаемой
скриптом `tools/spidy-linux.sh` вместо Spidy Launcher.exe. Проверено один раз: Spidy 0.3.2, игра
4.630.0.0, Proton Experimental, SteamVR на Linux с Quest 3 через Steam Link, CachyOS, RX 6800.
Прислал Sebi (sjrl2000). В релизном zip с 0.3.6; та сборка под Proton ещё не запускалась
(в проверенной сессии была 0.3.2 с описанной ниже правкой замка, внесённой вручную).
WiVRn: проверено один раз с 0.3.6, WiVRn 26.9 (Flatpak) с Quest 3, Proton Experimental. Steam Link
осталась надёжнее из двух.

## Установка

1. Распакуйте zip Spidy куда угодно, например `~/Spidy`.
2. В Steam: правой кнопкой по игре > Свойства > Общие > Параметры запуска:

       STEAM_COMPAT_LAUNCHER_SERVICE=proton %command%

   Это позволяет программам работать внутри Proton-сессии игры; сама игра не меняется.
3. Только WiVRn: разрешите контейнеру игры загружать и WiVRn. Для Flatpak-сборки WiVRn (как
   рекомендует сам WiVRn, проверено) параметры запуска становятся такими:

       PRESSURE_VESSEL_IMPORT_OPENXR_1_RUNTIMES=1 PRESSURE_VESSEL_FILESYSTEMS_RW=/var/lib/flatpak/app/io.github.wivrn.wivrn STEAM_COMPAT_LAUNCHER_SERVICE=proton %command%

   Этот путь — для системной установки Flatpak. Для установки `--user` используйте
   `PRESSURE_VESSEL_FILESYSTEMS_RW=/home/<вы>/.local/share/flatpak/app/io.github.wivrn.wivrn`
   с полным путём домашней папки. `flatpak info io.github.wivrn.wivrn`
   покажет, какая у вас, в разделе Installation. WiVRn, установленный из пакетов дистрибутива,
   не нуждается в `PRESSURE_VESSEL_FILESYSTEMS_RW`.
   Без этого контейнер не видит WiVRn. Со SteamVR достаточно коротких параметров выше — они и
   проверены.
4. Установите среду выполнения Microsoft Visual C++ в Proton-префикс игры, один раз (сначала
   запустите игру один раз, чтобы префикс существовал):

       protontricks 1817070 -q vcrun2017 vcrun2022

   С Flatpak protontricks: `flatpak run com.github.Matoking.protontricks 1817070 -q vcrun2017
   vcrun2022`. Модулям Spidy нужна версия 14.40 или новее. На Windows её ставит лаунчер; здесь
   никто не ставит, а подстановка Wine недостаточна. Без неё скрипты не находили шлем — и с
   WiVRn, и со SteamVR (GitHub #50; три игрока в Discord в ноябре). Сборки после 0.8.7
   сообщают об этом до поиска шлема.
5. SteamVR через Steam Link: бета-ветка SteamVR (Steam > SteamVR > Свойства > Беты) работала
   лучше. Если работает файрвол, откройте стриминговые порты Steam, например через ufw:

       sudo ufw allow 27031/udp
       sudo ufw allow 27036/udp
       sudo ufw allow 27036:27037/tcp
       sudo ufw reload

## Игра

1. Запустите SteamVR и подключите шлем (показан дом SteamVR) либо запустите WiVRn и подключите
   шлем в приложении WiVRn. Сделайте это до игры: Proton настраивает свой OpenXR-мост только
   когда игра запускается.
   USB-кабель вместо Wi-Fi тоже работал с обеими средами (проводной режим Steam Link и
   проводная настройка в Linux-приложении WiVRn): включите режим разработчика для Quest (в
   телефонном приложении Meta Horizon) и разрешите отладку по USB в шлеме при подключении.
2. Запустите игру из Steam и подождите в главном меню.
3. Из папки Spidy выполните `bash tools/spidy-steamvr.sh` или `bash tools/spidy-wivrn.sh` (zip,
   собранный на Windows, не сохраняет права на запуск скриптов). Каждый сначала проверяет свою
   среду; `tools/spidy-linux.sh` использует ту, что активна.
4. Щёлкните окно игры один раз, загрузите сохранение мышью или клавиатурой — и VR возьмёт
   управление в игре.

## Когда не работает

- `Среда выполнения Microsoft Visual C++ здесь ...` или `здесь версия Wine, своя`, либо шлем не
  найден, хотя `PROTON_LOG=1` показывает, что среда его видит: шаг 4 установки
  (`protontricks 1817070 -q vcrun2017 vcrun2022`), затем запустите игру из Steam снова.
- `No headset found (wineopenxr64: OpenXR instance unavailable: -51)`: Proton не нашёл VR-среду
  при запуске игры. Выйдите из игры, убедитесь, что SteamVR или WiVRn держит шлем, запустите игру
  снова, затем скрипт. С WiVRn проверьте, что `~/.config/openxr/1/active_runtime.json` называет
  WiVRn и что `~/.config/openvr/openvrpaths.vrpath` содержит xrizer WiVRn (WiVRn пишет оба, пока
  работает; после обновления WiVRn устаревший путь xrizer лечится перезапуском WiVRn).
- Чтобы увидеть, что нашёл Proton, добавьте `PROTON_LOG=1` в параметры запуска и запустите игру:
  в `~/steam-1817070.log` рабочая настройка показывает xrizer и шлем (для WiVRn — `WiVRn HMD`)
  рядом с `wineopenxr test instance`. Уберите `PROTON_LOG=1` после проверки: он замедляет игру.
- Скрипты предупреждают, если игра была запущена до SteamVR или WiVRn (обычная причина -51), и
  когда используется WiVRn, а игра запущена без `PRESSURE_VESSEL_IMPORT_OPENXR_1_RUNTIMES=1`
  или, для Flatpak, без `PRESSURE_VESSEL_FILESYSTEMS_RW` с папкой WiVRn (контейнер тогда не может
  прочитать манифест WiVRn: -51 даже при верном порядке запуска).
- Обратно на SteamVR после WiVRn: WiVRn удаляет `~/.config/openxr/1/active_runtime.json` при
  выходе, а SteamVR его не пересоздаёт, и игра не находит среду. Когда файла нет или он всё ещё
  называет WiVRn, `spidy-steamvr.sh` указывает его на `steamxr_linux64.json` SteamVR (в той
  библиотеке Steam, где стоит SteamVR) и просит перезапустить игру; другая среда, например
  Monado, остаётся как есть с предупреждением. SteamVR Настройки > OpenXR > «Set SteamVR as
  OpenXR Runtime» делает то же.
- WiVRn: выход за границу Quest останавливает игру, пока вы не вернётесь. Шлем показывает
  сквозной вид, сессия теряет фокус, а без фокуса Spidy не читает управление. Увеличьте границу,
  используйте неподвижную границу или (режим разработчика, по USB)
  `adb shell setprop debug.oculus.guardian_pause 0` до перезапуска шлема; это также убирает
  предупреждение границы, так что освободите комнату.

## Почему не Spidy Launcher.exe

- Запущенный сам по себе (например, через protontricks-launch), лаунчер оказывается вне сессии
  игры: OpenXR-мост Proton (wineopenxr) не находит шлем, а до игры не достучаться.
- ЗАПУСТИТЬ VR запускает игру через `steam.exe -applaunch`, что не работает изнутри Proton.
  Скрипт подключается к игре, запущенной Steam.

## Известные ограничения

- Подключаясь к уже запущенной игре, Spidy не может расширить её память кадров (лаунчер делает
  это в первые секунды): в тяжёлых сценах кадры глаз могут пропадать.
- Меню не читают VR-контроллеры (виртуальные геймпады SteamVR); используйте мышь или клавиатуру
  либо попробуйте Свойства > Контроллер > Отключить Steam Input.
- Выход в главное меню может закрыть игру (тикет-гард Steam 9803 под Proton).
- Настройки игры для VR Spidy применяет только в игре, которую запустила сама. Здесь задайте их в
  игре заранее: генерация кадров и вертикальная синхронизация выключены, трассировка отражений
  выключена, соотношение сторон — «Авто».

## Что было изменено для Proton

- `render_probe.cpp`: DXGI у Proton (DXVK/vkd3d-proton) не имеет композитных swapchain, и поиск
  очереди игры завершался ошибкой 2104. Теперь есть запасной путь — swapchain на скрытом окне.
- `native_eye_gpu.cpp`: vkd3d-proton использует одну функцию для всех списков команд, поэтому
  хуки ResourceBarrier, Reset и EndQuery видели и вызовы самого Spidy и входили повторно, пока
  держался `recording`. Игра завершалась с resource_deadlock_would_occur. Теперь `recording` —
  рекурсивный мьютекс.
