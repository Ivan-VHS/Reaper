# План реорганизации дерева — Reaper

**Базовый профиль:** [REPOSITORY_STRUCTURE_PROFILE.md](REPOSITORY_STRUCTURE_PROFILE.md).  
**Основной контур:** Reaper language, semantic core, reference runtime, native backends и developer tooling.

## Сохраняемые канонические области

- `reaper/`, `language/` — язык и его front-end/semantic artifacts.
- `src/`, `include/`, `stdlib/`, `frameworks/` — implementation, native interfaces и language libraries.
- `studio/`, `editors/` — IDE/editor surfaces.
- `tests/`, `schemas/`, `conformance/` — проверяемая семантика, versioned contracts и compatibility evidence.
- `docs/`, `domains/`, `integrations/`, `scripts/`, `.github/workflows/` — спецификации, bounded integrations, tools и CI.

## Приоритетные действия

1. Составить карту от canonical language spec к lexer/parser, semantic layer, IR, runtime и backend.
2. Разнести статус Python reference runtime и native C17/VOLT subset: не смешивать их maturity claims.
3. Для каждого публичного языка/ABI/API surface указать владельца, compatibility policy и conformance suite.
4. Сверить build targets и test discovery после любых переносов между `reaper/`, `language/`, `src/` и `stdlib/`.
5. Сгруппировать IDE/LSP/DAP tooling по реальному lifecycle, не перемещая его в compiler runtime только ради имени каталога.
6. Обновлять localized READMEs, language docs, examples, editor configs и release workflows в одном reviewable change.

## Что не делать

Не объявлять полную native parity на основании parse support или ограниченного backend; не дублировать canonical grammar; не превращать `helpers/` или `shared/` в контейнер для не связанных подсистем.

## Критерий завершения

Все language surfaces имеют один источник семантики, тесты показывают заявленный уровень поддержки, а clean clone выполняет документированные build/conformance команды.