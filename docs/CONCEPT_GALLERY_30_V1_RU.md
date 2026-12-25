# Reaper Concept Gallery — 30 самостоятельных примеров

**Профиль:** reaper.concept-gallery/1  
**Объём:** 30 независимых программ .rpr — по шесть сценариев на каждое из пяти направлений.  
**Запуск:** Reference Runtime. Native C17 и selfhost-паритет этой коллекцией не заявляются.

Каждый пример — отдельный исполняемый файл с собственным сценарием, assertions и уникальным маркером прохождения. Коллекция демонстрирует разные ветви, граничные случаи, преобразования данных и отказные условия библиотек Failure Flow, Error Envelope, Hollow Concept, Scene Flow и Calculation Flow.

## Failure Flow

| Пример | Что проверяет |
|---|---|
| failure_timeout_retry.rpr | Временная перегрузка и разрешение повторной попытки |
| failure_permanent_surface.rpr | Неповторяемая ошибка и передача вызывающему коду |
| failure_retry_exhausted.rpr | Завершение политики на предельной попытке |
| failure_retry_progression.rpr | Последовательное увеличение номера попытки |
| failure_error_conversion.rpr | Преобразование Failure в Error Envelope с сохранением кода |
| failure_invalid_attempt.rpr | Отклонение нулевого и выходящего за лимит номера попытки |

## Error Envelope

| Пример | Что проверяет |
|---|---|
| error_warning_context.rpr | Warning severity и прикрепление контекста |
| error_context_chain.rpr | Несколько контекстных записей и неизменность исходной записи |
| error_render_report.rpr | Детерминированное представление ошибки |
| error_severity_guard.rpr | Разрешённые и запрещённые уровни важности |
| error_failure_bridge.rpr | Связь ошибки с политикой повторяемости |
| error_schema_rejection.rpr | Отказ от усечённых и несовместимых записей |

## Hollow Concept

| Пример | Что проверяет |
|---|---|
| hollow_zero_cycle.rpr | Заполнение и полный возврат в нулевое состояние |
| hollow_partial_erosion.rpr | Частичная эрозия с сохранением residue и policy |
| hollow_settle_threshold.rpr | Различие между порогом и превышением порога |
| hollow_revision_track.rpr | Ревизии неизменяемых снимков состояния |
| hollow_capacity_guard.rpr | Защита от превышения максимальной массы |
| hollow_invalid_policy.rpr | Проверка недопустимых residue и terminal policy |

## Scene Flow

| Пример | Что проверяет |
|---|---|
| scene_linear_route.rpr | Проход по линейному маршруту |
| scene_backtrack.rpr | Несколько последовательных возвратов |
| scene_skip_guard.rpr | Запрет перехода без ребра графа |
| scene_orphan_edge_guard.rpr | Отказ от ребра к отсутствующей сцене |
| scene_duplicate_guard.rpr | Уникальность идентификаторов сцен |
| scene_branch_choice.rpr | Выбор одного из двух допустимых ответвлений |

## Calculation Flow

| Пример | Что проверяет |
|---|---|
| calc_add_subtract.rpr | Сложение и вычитание |
| calc_multiply_divide.rpr | Композицию умножения и деления |
| calc_trace_pipeline.rpr | Порядок стадий и историю промежуточных результатов |
| calc_divide_guard.rpr | Стабильную ошибку деления на ноль |
| calc_operation_guard.rpr | Запрет неизвестной операции |
| calc_overflow_guard.rpr | Ограничение результата доменным числовым диапазоном |

## Проверка всей коллекции

Из корня репозитория:

~~~sh
python -m unittest tests.test_concept_gallery -v
python -m unittest tests.test_line_concepts -v
~~~

Тест динамически обнаруживает файлы в каталоге, проверяет ожидаемое количество и запускает каждый пример в свежем экземпляре Interpreter. Любой файл без ожидаемого маркера завершает тест ошибкой.
