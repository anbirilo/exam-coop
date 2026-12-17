# Сессия вдвоём (exam-coop)

Кооперативный онлайн-платформер для двух игроков по мотивам «Огонь и Вода».
Тема: **«Преподаватель и Студент вместе проходят сессию»**. Один игрок играет
за Преподавателя, второй — за Студента; сервер авторитативно считает физику,
клиенты только рисуют и отправляют ввод.

- Язык: C++17
- GUI: Qt 6 (Widgets), отрисовка уровня — QPainter по данным сервера
- Сеть: TCP (QTcpServer/QTcpSocket), JSON-сообщения по одному на строку
- Сборка: CMake ≥ 3.16, тесты: QtTest + ctest
- Никакого платформенно-зависимого кода: собирается на Windows, Linux и macOS

## Правила игры

Тайлы уровня:

| Символ | Значение | Опасность |
|---|---|---|
| `#` | стена | — |
| `.` | пусто | — |
| `C` | кофе | смертелен **Студенту**, Преподавателю безопасен |
| `E` | энергетик | смертелен **Преподавателю**, Студенту безопасен |
| `D` | дедлайн | смертелен **обоим** |
| `T` | выход преподавателя | — |
| `S` | выход студента | — |
| `B` | кнопка | пока кто-то стоит на ней, ворота `G` открыты |
| `G` | ворота | закрытая дверь, пока кнопка нажата |
| `*` | зачётка | +1 к счёту |
| `t` / `s` | спавн преподавателя / студента | — |

Победа на уровне: **оба игрока одновременно** стоят на своих выходах.
Смерть любого игрока — перезапуск уровня. Всего 3 уровня: «Матан», «Линал»,
«Программирование». Собранные зачётки дают счёт.

## Управление

| Клавиша | Действие |
|---|---|
| `←`/`→` или `A`/`D` | движение влево/вправо |
| `W`, `Space` или `↑` | прыжок |
| `R` | рестарт уровня |

Подключение: в меню ввести имя, нажать «Подключиться». Адрес сервера берётся
из переменных окружения (см. ниже), в интерфейсе не вводится.

## Сборка

### Зависимости

- Qt 6.2+ с компонентами **Core, Widgets, Network, Test**
- CMake ≥ 3.16, компилятор C++17 (GCC/Clang/MSVC/MinGW-w64)
- Python + Pillow **не нужны для сборки**: пиксельные спрайты уже лежат в
  `client/assets/` и подключены через Qt-ресурсы. Генератор нужен только если
  вы хотите изменить арт: `python tools/gen_sprites.py`

### Windows + MinGW (MSYS2)

```powershell
pacman -S mingw-w64-x86_64-qt6-base mingw-w64-x86_64-gcc mingw-w64-x86_64-ninja
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/msys64/mingw64
cmake --build build
ctest --test-dir build --output-on-failure
```

### Windows + MSVC

```powershell
# Qt установлен через онлайн-установщик (компонент MSVC)
cmake -S . -B build -G "Visual Studio 17 2022" -DCMAKE_PREFIX_PATH=C:/Qt/6.7.1/msvc2019_64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Linux (Debian/Ubuntu)

```bash
sudo apt install build-essential cmake ninja-build qt6-base-dev
cmake -S . -B build -G Ninja
cmake --build build -j
ctest --test-dir build --output-on-failure
```

### macOS (Homebrew)

```bash
brew install qt cmake ninja
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Результат сборки: `build/bin/` — там лежат `exam_server`, `exam_client`,
`gamecore` (dll/so) и папка `levels/` с уровнями. Все бинарники попадают в одну
папку, чтобы exe находил dll рядом.

## Запуск

1. Запустите сервер (по умолчанию слушает порт 45454 на всех интерфейсах):

   ```bash
   build/bin/exam_server        # Windows: build\bin\exam_server.exe
   ```

2. Запустите два экземпляра клиента. В каждом введите имя и «Подключиться».
   Первый подключившийся играет Преподавателя, второй — Студента, третий
   получит отказ «room full».

При старте сервер печатает не только `0.0.0.0:порт`, но и адреса локальных
интерфейсов, которые можно указать клиентам в `GAME_SERVER_HOST`:

```
19:34:09.699 listening on 0.0.0.0:45454 (levels: ...)
19:34:09.700   клиентам можно указать: 192.168.1.10:45454
19:34:09.700 exam_server ready, gamecore version 1
```

## Переменные окружения

| Переменная | Кто читает | По умолчанию | Назначение |
|---|---|---|---|
| `GAME_SERVER_HOST` | клиент | `127.0.0.1` | адрес сервера |
| `GAME_SERVER_PORT` | сервер и клиент | `45454` | TCP-порт |

PowerShell:

```powershell
$env:GAME_SERVER_HOST = "1.2.3.4"
$env:GAME_SERVER_PORT = "45454"
build\bin\exam_client.exe
```

bash:

```bash
export GAME_SERVER_HOST=1.2.3.4
export GAME_SERVER_PORT=45454
build/bin/exam_client
```

## Игра по интернету из разных сетей

Два игрока за домашними роутерами напрямую друг с другом не соединятся (NAT),
поэтому схема такая: **сервер работает на машине с публичным адресом, оба
клиента подключаются к нему**.

```
[Клиент A (Windows)] ──┐
                       ├──► TCP 45454 ──► [exam_server, публичный IP]
[Клиент B (Linux)] ────┘
```

### Способ 1. VPS с белым IP

1. Соберите или скопируйте `exam_server` на VPS (например, Ubuntu):
   `build/bin/exam_server` + `levels/` рядом.
2. Откройте порт в файрволе: `sudo ufw allow 45454/tcp`.
3. Запустите сервер на VPS.
4. Оба клиента задают `GAME_SERVER_HOST=<IP сервера>` (порт можно оставить
   45454) и подключаются.

### Способ 2. Временный туннель ngrok

1. Установите [ngrok](https://ngrok.com/) и авторизуйтесь.
2. На машине с сервером: `ngrok tcp 45454` — ngrok выдаст адрес вида
   `tcp://0.tcp.eu.ngrok.io:12345`.
3. Клиенты указывают выданные хост и порт:
   `$env:GAME_SERVER_HOST="0.tcp.eu.ngrok.io"`; `$env:GAME_SERVER_PORT="12345"`
   (bash: `export GAME_SERVER_HOST=0.tcp.eu.ngrok.io; export GAME_SERVER_PORT=12345`).
4. Сервер при этом продолжает слушать 45454 локально — переменную
   `GAME_SERVER_PORT` клиентам менять не нужно, если они используют адрес ngrok.

### Способ 3. Проброс порта на роутере (port forwarding)

1. Узнайте локальный IP машины с сервером (например, `ipconfig` / `ip addr`).
2. В настройках роутера пробросьте внешний TCP-порт 45454 на этот локальный
   IP и порт 45454.
3. Клиенты указывают внешний IP вашей сети: `GAME_SERVER_HOST=<внешний IP>`.
4. Ограничение способа: если провайдер выдаёт серый IP (CGNAT), проброс не
   сработает — используйте способ 1 или 2.

### Как проверить доступность порта

- Windows: `Test-NetConnection 1.2.3.4 -Port 45454`
- Linux/macOS: `nc -vz 1.2.3.4 45454`

`TcpTestSucceeded: True` / `succeeded!` — порт доступен, можно подключаться.

## Деплой (готовая папка без сборки)

### Windows

```powershell
cmake --install build --prefix dist        # dist/bin: exe + dll + levels
windeployqt dist\bin\exam_client.exe       # рядом кладутся Qt-библиотеки
windeployqt dist\bin\exam_server.exe
```

Папку `dist` можно переносить на машины без Qt — но на целевой машине всё
равно должны быть системные рантаймы компилятора (для MinGW — `libgcc`,
`libstdc++`, `libwinpthread`; windeployqt их не копирует, при необходимости
скопируйте из папки компилятора вручную).

### Linux

Проще всего запускать из папки сборки (`build/bin`) — CMake собирает всё в
одну папку. Для пакета/папки: `cmake --install build --prefix dist` —
`dist/bin` содержит бинарники и уровни, rpath `$ORIGIN` позволяет запускать
без `LD_LIBRARY_PATH`. Для AppImage удобно использовать
[linuxdeploy](https://github.com/linuxdeploy/linuxdeploy).

## Чек-лист демонстрации преподавателю

1. На одной машине — Windows, на другой — Linux/macOS (или виртуалка).
2. Устройства в **разных сетях**: например, одно в Wi-Fi кампуса, второе на
   мобильном интернете (телефон в режиме точки доступа).
3. Поднимите сервер по одному из способов выше заранее (VPS надёжнее всего).
4. Проверьте порт: `Test-NetConnection <host> -Port 45454` / `nc -vz <host> 45454`.
5. Задайте переменные окружения на обоих клиентах (примеры выше).
6. Запустите оба клиента, введите имена, подключитесь: первый — Преподаватель.
7. Пройдите уровень 1 вдвоём, проверьте счёт зачёток и рестарт по `R`.
8. Отключите одного клиента — второй должен увидеть «opponent disconnected»
   и вернуться в меню.
9. Подключите третьего клиента при двух активных — он получит «room full».

Диагностика: логи клиента пишутся в
`%LOCALAPPDATA%\ExamCoop\exam_client\exam_client.log`
(на Linux/macOS — в каталог данных приложения).

## Тесты

```bash
ctest --test-dir build --output-on-failure
```

7 тестов: каркас/линковка dll, уровни (валидация, границы, файлы levels/),
физика (падение, прыжок, стены, опасности, ворота/кнопка, зачётки, победа),
протокол (round-trip, битый JSON, неизвестные типы), переменные окружения,
логика комнаты сервера (роли, lobby/welcome/level, restart) и интеграционный
тест: уровень 1 проходится скриптованным вводом.

## Соответствие пунктам ТЗ

| Пункт ТЗ | Реализация | Файлы |
|---|---|---|
| Простой GUI на Qt | Qt 6 Widgets, QPainter, экраны меню/ожидание/игра/итог, пиксельные спрайты | `client/mainwindow.cpp`, `client/gameview.cpp`, `client/assets.qrc` |
| Спрайт преподавателя | пикселизованное фото: `tools/gen_teacher_sprite.py` из `tools/teacher_photo.jpg` → `client/assets/teacher_photo.png` | `tools/gen_teacher_sprite.py` |
| 2a. Сборка через CMake | корневой CMakeLists + подпроекты, одна папка для бинарников | `CMakeLists.txt`, `core/`, `server/`, `client/`, `tests/` |
| 2b. Динамическая библиотека | `gamecore` собирается как SHARED, экспорт через `GAMECORE_EXPORT`, скрытие символов на Linux/macOS | `core/CMakeLists.txt`, `core/gamecore_global.h`, `core/gamecore.h/.cpp` |
| 2c. Unit-тесты | QtTest, 7 тестов через `add_test`, запуск `ctest` | `tests/*.cpp`, `tests/CMakeLists.txt` |
| 2d. Переменные окружения | `envOr()` из библиотеки, используются в сервере и клиенте | `core/env.h/.cpp`, `server/main.cpp`, `client/networkclient.cpp` |
| 2e. Игра по сети | авторитативный сервер (30 Гц), JSON по TCP, клиент без игровой логики | `server/gameserver.cpp`, `server/gameroom.cpp`, `client/networkclient.cpp` |
| 3. Кроссплатформенность | нет WinAPI/POSIX, пути через QDir/applicationDirPath, без `#ifdef _WIN32` | весь исходный код |

## Структура репозитория

```
CMakeLists.txt          корневой файл сборки (install, общие настройки)
core/                   библиотека gamecore: типы, уровни, физика, envOr
server/                 exam_server: сеть, логика комнаты (без GUI)
client/                 exam_client: сетевой слой, GUI, пиксельные спрайты
client/assets/          спрайты 16x16 (генерируются tools/gen_sprites.py)
tests/                  QtTest-тесты, регистрируются в ctest
levels/                 текстовые уровни level1..level3.txt
tools/gen_sprites.py    генератор пиксельных спрайтов (Pillow, опционально)
CONTEXT.md              общий контекст проекта для ИИ-агента
PROMPTS.md              промпты, по которым проект строился
```
