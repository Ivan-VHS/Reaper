# Reaper — математическая формализация языка, VM, компилятора и системного ABI

**Связь с Теорией Вьюненко K3:** [многоступенчатый типизированный crosswalk](VYUNENKO_K3_MULTISTAGE_CROSSWALK.md).

**Редакция:** 1.0.0 · **Исходный снимок:** main @ 3a6aee013ba83a03c484f2f79bd88f879079f8f0  
**Канонический язык:** Reaper. Документ задаёт математическую семантику и критерии корректности; исполняемый исходник остаётся на Reaper и в его существующих native boundaries.

## 1. Типизированная семантика

Пусть \(\Gamma\) — окружение имён и типов, \(e\) — выражение, \(\tau\) — тип, \(\varepsilon\) — множество эффектов:
\[
\Gamma\vdash e:\tau\ !\ \varepsilon.
\]
Оценка задаётся конфигурацией программы и состояния:
\[
\langle e,\sigma\rangle\to\langle e',\sigma'\rangle,\qquad
\langle e,\sigma\rangle\Downarrow\langle v,\sigma'\rangle.
\]
Ошибочный переход должен возвращать типизированный diagnostic/result, а не маскироваться произвольным значением. Эффекты filesystem, process, network, device, allocation и audio различаются по capability boundary.

## 2. Числовая и конечная математика

Евклидово деление:
\[
a=bq+r,\quad b\ne0,\quad 0\le r<|b|.
\]
Сбалансированное разбиение \(n\) элементов на \(k>0\) групп:
\[
q=\lfloor n/k\rfloor,\quad r=n-kq,\quad
|G_i|=q+\mathbf1_{i<r}.
\]
Инварианты:
\[
\bigcup_iG_i=X,\quad G_i\cap G_j=\varnothing\ (i\ne j),\quad
\sum_i|G_i|=n,\quad \max_i|G_i|-\min_i|G_i|\le1.
\]

## 3. IR как типизированная конечная структура

Для текущего Reaper basic-block IR:
\[
Module=(tag,name,entry,Blocks),\quad
Block=(id,Instructions),\quad
Instruction=(opcode,destination,operands,resultType,span).
\]
Структурная корректность требует:
\[
entry\in BlockIDs,\quad |BlockIDs|=|set(BlockIDs)|.
\]
Для каждого basic block:
\[
|Terminators(b)|=1,\qquad last(b)\in Terminators.
\]
Для CFG:
\[
\forall (b,t)\in E_{CFG},\quad t\in BlockIDs(Module).
\]
Это формализует именно текущие проверки verifier; это не доказательство SSA, dominance, типовой безопасности или сохранения семантики.

## 4. Source spans и диагностика

Полуоткрытый диапазон исходника:
\[
Span=[start,end),\quad 0\le start\le end\le sourceLength.
\]
Текущая версия IR использует offsets code points. UTF-8 byte offsets и UTF-16 editor positions — отдельные отображения:
\[
Map_{UTF8}:Span_{cp}\to Span_{byte},\qquad
Map_{UTF16}:Span_{cp}\to Span_{u16}.
\]
Идентичность диагностики задаётся стабильными полями:
\[
Diagnostic=(code,severity,sourceId,primarySpan,messageId).
\]
Локализованный текст сообщения не является ABI идентификатором.

## 5. Доказательство корректности компилятора

Для каждого этапа \(T_i:R_i\to R_{i+1}\) задаётся отношение наблюдаемой эквивалентности:
\[
R_i\sim R_{i+1}
\iff Obs(Exec(R_i))=Obs(Exec(R_{i+1})).
\]
Основная proof obligation:
\[
\forall x\in D_{supported}:\ Obs(Exec_{source}(x))=
Obs(Exec_{target}(Compile(x))).
\]
Наблюдения включают возвращаемые значения, коды ошибок, порядок событий и внешние side effects. Доказательство ограничивается явно поддержанным языковым фрагментом и конкретной парой backend/runtime.

**Нельзя считать три существующих пути одной завершённой цепочкой:** Reaper-authored block IR, legacy Python stack-bytecode IR и native C17 lowering различаются. Сначала нужны producer/consumer adapters, единый verifier и differential conformance suite.

## 6. Память, регионы и ABI

Доступ к области памяти требует владения или действующего заимствования и живого региона:
\[
Access(p,r)\Rightarrow(Own(p,r)\lor Borrow(p,r))\land Live(r).
\]
Освобождение:
\[
Free(r)\Rightarrow\neg Live(r).
\]
Это абстрактный контракт; доказательство borrow exclusivity, aliasing и allocator correctness требует конкретной модели реализации.

ABI frame:
\[
Frame=(version,operation,capability,inputs,outputs,status,ownership,alignment).
\]
Совместимость есть предикат над версией ABI, размером, выравниванием, endian, полномочиями и ownership. Одна JSON-схема не доказывает фактическое соглашение вызова или kernel dispatch.

## 7. Модули, графы и зависимости

\[
G=(V,E),\quad (u,v)\in E\Rightarrow u,v\in V.
\]
Если загрузчик требует DAG, то отсутствие циклов — обязательное условие топологического порядка. Графы областей видимости, вызовов и доказательных зависимостей имеют разные типы рёбер и не должны сливаться в один безтиповый граф.

## 8. Формализация всей поверхности репозитория

[Машиночитаемая карта](MATHEMATICAL_FORMALIZATION_COVERAGE.v1.json) классифицирует **все 694 tracked files** текущего снимка. Исходники получают переходную семантику; схемы — предикаты корректности; тесты — конечные свидетельства; CI — условия допуска; конфигурации — пространства параметров; документация — утверждения с provenance; UI и editor assets — модели состояний, геометрии и доступности.

Полная маршрутизация файлов не равна утверждению, что каждый модуль уже прошёл семантическое доказательство. Для каждого компиляторного шага и системного ABI остаются отдельные proof obligations и тесты на отрицательные случаи.


## Центральная интеграция Kaskad

Канонический межрепозиторный математический атлас, формульный каталог и реестр утверждений находятся в [Ivan-VHS/Kaskad](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/ECOSYSTEM_FULL_FORMALIZATION_ATLAS.md). Каждая локальная формула должна иметь ссылку на исходный commit, реализацию, контракт и применимые тесты. Математическая запись не меняет права доступа, полномочия, runtime и статус реализации.
