<p align="center"><img src="../../assets/readme/hero-banner-dark.svg" alt="Інструменти мови Reaper" width="720"></p>

# Підтримка мов Reaper у Visual Studio Code

This folder contains syntax-only VS Code language support for `.rpr`, `.most` and `.gen` files: language registration, bracket matching, comments, strings, indentation and TextMate syntax grammars. Reaper uses the shared `source.reaper` scope and the MORA Dark / MORA Light themes.

**KA (Код українською)** має окремий ідентифікатор `ka`, розширення `.ka`, українські ключові слова й власну граматику TextMate. KA використовує спільний парсер і семантику Reaper.

[MORA visual system](../../design-system/mora/README.md) · [Reaper semantic syntax guide](../../docs/REAPER_MORA_SYNTAX.md) · [Reaper README](../../README.md) · [Studio and IDE contract](../../docs/REAPER_IDE.md) · [Feature and maturity matrix](../../docs/FEATURES.md) · [GENREFLOW domain](../../domains/genreflow/README.md)

[Головний README Reaper](../../README.md) · [Контракт Studio та IDE](../../docs/REAPER_IDE.md) · [Матриця можливостей](../../docs/FEATURES.md) · [Профіль KA](../../docs/KA_UKRAINIAN_CODING_PROFILE_V1.md) · [GENREFLOW](../../domains/genreflow/README.md)

## Підтримка KA

## MORA editor themes

Choose **MORA Dark** or **MORA Light** from **Preferences: Color Theme**. Both use the same Reaper semantic scopes and editor chrome palette. The existing MOST White Red Blue theme remains available. The `.rpr` and `.most` extensions remain registered to the existing `most` language ID for compatibility.

## Install and develop

## Підтримка GENREFLOW

Граматика GENREFLOW підсвічує оголошення жанрів, секції композиції, часові й акустичні одиниці, музичні ролі, назви ладів, зерна та оператори потоку. Це лише редакторське представлення. C17-компілятор початкового рівня й доменний контракт Reaper розміщено в `domains/genreflow/`; граматика не заявляє про повний семантичний аналіз, живу діагностику чи генерацію MIDI у VS Code.

## Встановлення та розробка

Відкрийте цю теку як каталог розробки розширень у VS Code. Перед пакуванням перевірте `package.json` і налаштування граматик. Публікація в Marketplace не заявляється.

## Межі можливостей

| Поверхня | Доступно | Не входить до цього розширення |
|---|---|---|
| Реєстрація мов | `.ka`, `.rpr`, `.most`, `.gen` | Виконання програм |
| Синтаксичне представлення | Коментарі, рядки, дужки, відступи, граматики TextMate | Семантичний AST і міжфайловий аналіз типів |
| Інструменти мови | Окремі служби Reaper через stdio | Автоматично активований VS Code LSP-клієнт |

## Служби Reaper

Основний пакет Reaper надає локальні служби через stdio:

- `reaper-lsp` — діагностика документа, доповнення, підказки, символи, лексична навігація та форматування в реалізованому піднаборі.
- `reaper-dap` — підтримувані точки зупинки на рядках і покрокове виконання операторів.

Ці служби не упаковані як клієнт VS Code у цій теці та не активуються автоматично. Не слід заявляти міжфайлове виведення типів, рефакторинг AST, умовні точки зупинки, обчислення довільних виразів, профілювання або повну паритетність нативного C17.

## Безпека та доступність

Підсвічування синтаксису не надає дозволів на виконання, обладнання чи драйвери. Правила граматики мають відповідати канонічному контракту мови. Зберігайте доступність клавіатурної навігації, тем і допоміжних технологій; не запускайте файли проєкту під час синтаксичного підсвічування.

**Правило супроводу:** фактичну поверхню розширення визначають вихідний код, маніфест і тести. Пункти дорожньої карти не розширюють наявні можливості.
