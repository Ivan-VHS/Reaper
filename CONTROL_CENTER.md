# Reaper — System Control Center

**Основная desktop-точка входа:** [Reaper Studio](reaper_desktop.py).

[System Control Center](control-center/index.html) — необязательная браузерная карта репозитория. Она не является desktop runtime и не требуется для работы нативных приложений.

## Запуск нативных приложений
- **Reaper Studio:** `python reaper_desktop.py`
- **Kontexa Native Workbench:** `python -m kontexa` (изолированное приложение; прямой вызов движка без HTTP-сервера)
- **Kontexa Web Edition (optional):** `kontexa-web` — отдельный loopback-only режим.

## Необязательный HTML preview
Из корня репозитория: `python -m http.server 8080 --directory control-center`.
Открой `http://localhost:8080`.

## Проверка
python control-center/validate.py

## Главное приложение
**Reaper Studio** — `reaper_desktop.py`
Основная desktop-точка входа к editor и compiler services.

## Нативные приложения
- **Kontexa Native Workbench** — `kontexa/desktop.py`: отдельный Tk/ttk переводчик с прямым вызовом сегментации, Structural Shield, глоссария, провайдера и SQLite-кеша. HTTP server/WebView не используются.

## Слои проекта
### Системные приложения
- **Studio Experience** — `applications/studio_experience/main.rpr`: Сценарии IDE-среды. [partial]
- **VHS Foundry** — `applications/vhs_foundry/main.rpr`: Прикладная среда и продуктовые конвейеры. [partial]
- **OMNI** — `applications/omni/main.rpr`: Отдельное Reaper-приложение. [partial]

### Вспомогательные приложения
- **Repository Verify** — `scripts/verify-all.sh`: Общая точка инженерных проверок. [tool]
- **Applications Catalogue** — `applications/README.md`: Навигация по прикладному слою. [docs]
- **Framework Catalogue** — `frameworks/catalog.rpr`: Каталог фреймворков. [partial]

### Системы и подсистемы
- **Applications Layer** — `applications`: Каталог приложений и контрактов. [partial]
- **Framework Layer** — `frameworks`: Доменные и инфраструктурные фреймворки. [partial]
- **Backend Layer** — `backend`: Целевые backend-поверхности. [partial]
- **Architecture Contracts** — `.architecture`: Границы модулей и native boundaries. [docs]

### Фреймворки и контракты
- **Framework Catalog** — `frameworks/catalog.v1.json`: Машиночитаемый реестр фреймворков. [docs]
- **Banka Framework** — `frameworks/banka/manifest.v1.json`: Фреймворк с manifest-контрактом. [partial]
- **Aesthetic Framework** — `frameworks/aesthetic/manifest.v1.json`: Визуально-ориентированная библиотечная система. [partial]
- **Language Specification** — `LANGUAGE.md`: Нормативное описание языка. [docs]

### Графика и дизайн
- **IVHS Color System** — `design-system/ivhs-color-system-v1.css`: Общие визуальные токены. [primary]
- **Identity Tokens** — `assets/identity/tokens.css`: Токены бренда и UI. [docs]
- **Reaper Architecture** — `assets/reaper-architecture.svg`: Векторная карта компилятора. [docs]

### Остальные программные слои
- **Source Tree** — `src`: Основная реализация языка и инструментов. [partial]
- **Conformance** — `conformance`: Проверки семантики и совместимости. [partial]
- **Tests** — `tests`: Автоматические тесты. [partial]
- **CI Workflows** — `.github/workflows`: Сборки, контракты и релизные проверки. [tool]

## Definition of done
Наличие пути в каталоге не означает полной реализации. Готовность подтверждается только согласованными кодом, тестами, документацией, совместимостью и CI evidence. Host-приложения, прототипы и документационные контракты маркируются отдельно.

Визуальная оболочка использует общий Ivan-VHS язык: чёрная основа, белая типографика, жёлтые сигналы, системные шрифты, адаптивная сетка и reduced-motion support.
