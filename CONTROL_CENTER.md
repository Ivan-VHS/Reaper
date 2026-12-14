# Reaper — System Control Center

**Главное приложение-навигатор:** control-center/index.html

Единая точка входа в Reaper Studio, Flow Frontend, FlowIR, Verifier, backend-пакеты, фреймворки и приложения на .rpr. Семантика языка остаётся единой нормативной системой.

## Запуск
Из корня репозитория: python -m http.server 8080 --directory control-center
Откройте http://localhost:8080.

## Проверка
python control-center/validate.py

## Главное приложение
**Reaper Studio** — reaper_desktop.py
Основная desktop-точка входа к editor и compiler services.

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
