# Derco

Derco — Minecraft-лаунчер для Windows, построенный на базе
[Prism Launcher](https://github.com/PrismLauncher/PrismLauncher).

![Derco](launcher/resources/derco/derco-icon-256.png)

## Возможности

- **Главная** — выбранный аккаунт с вращающейся 3D-моделью скина и недавние
  серверы выбранной сборки. ЛКМ по серверу копирует IP, ▶ запускает сборку и
  сразу подключается к серверу.
- **Сборки** — карточки сборок с фоном, названием, наигранным временем,
  количеством модов и датой последнего запуска. Запуск сопровождается
  затемняющим баннером.
- **Аккаунты** — офлайн- и Microsoft-аккаунты. Для каждой сборки можно задать
  свой ник, который применяется при запуске.
- **Мастерская** — моды, модпаки, шейдеры, ресурспаки и датапаки с Modrinth и
  CurseForge.
- **Настройки** — общий объём RAM для всех сборок, раздельные папки `launcher/`
  и `game/`, обновление через GitHub Releases и удаление лаунчера.

## Структура данных

- Файлы лаунчера и настройки: `%APPDATA%\Derco`
- Игровые данные: `%APPDATA%\Derco\game` (`instances/`, `skins/`)

## Сборка

Требования: Visual Studio 2022 Build Tools, Qt 6.8+, CMake 3.21+ и vcpkg
(подключён как сабмодуль).

```powershell
git clone --recursive https://github.com/andreyromanov681-boop/Derco.git
cd Derco
cmake --preset default -DCMAKE_PREFIX_PATH="C:/Qt/6.11.2/msvc2022_64"
cmake --build --preset default --config Release
```

Готовый файл: `build/Release/derco.exe`.

## Лицензия

GPL-3.0-only. Проект использует код Prism Launcher, PolyMC и MultiMC.
