(() => {
  "use strict";
  const $ = (id) => document.getElementById(id);
  const source = $("source-text");
  const target = $("target-text");
  const state = { profile: null, branches: [], decisions: [], undo: [] };
  const decisionKey = "kontexa.editorial-decisions.v1";
  const undoKey = "kontexa.editorial-decisions.history.v1";

  function escapeHtml(value) {
    return String(value == null ? "" : value).replace(/[&<>"']/g, (ch) => ({
      "&": "&amp;", "<": "&lt;", ">": "&gt;", "\"": "&quot;", "'": "&#39;"
    })[ch]);
  }
  function toast(message) {
    const node = $("toast");
    if (!node) return;
    node.textContent = message;
    node.classList.add("visible");
    window.setTimeout(() => node.classList.remove("visible"), 2600);
  }
  async function api(path, payload) {
    const response = await fetch(path, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload)
    });
    const body = await response.json().catch(() => ({}));
    if (!response.ok) throw new Error(body.error || ("Request failed: " + response.status));
    return body;
  }
  function readDecisions() {
    try {
      const value = JSON.parse(localStorage.getItem(decisionKey) || "[]");
      state.decisions = Array.isArray(value) ? value : [];
    } catch (_) { state.decisions = []; }
    renderDecisions();
  }
  function persistDecisions(next) {
    try {
      const current = localStorage.getItem(decisionKey) || "[]";
      const history = JSON.parse(localStorage.getItem(undoKey) || "[]");
      history.push(current);
      localStorage.setItem(undoKey, JSON.stringify(history.slice(-30)));
      state.decisions = next;
      localStorage.setItem(decisionKey, JSON.stringify(next));
      renderDecisions();
      toast("Резонанс-контракт сохранён локально");
    } catch (error) {
      toast("Не удалось сохранить решение: " + error.message);
    }
  }
  function addDecision(decision) {
    if (state.decisions.length >= 100) return toast("Резонанс-контракт ограничен 100 решениями");
    const next = state.decisions.concat([Object.assign({ approved: true }, decision)]);
    persistDecisions(next);
  }
  function renderDecisions() {
    const host = $("decision-log");
    if (!host) return;
    if (!state.decisions.length) {
      host.innerHTML = '<div class="cognitive-empty">Пока нет утверждённых редакторских решений.</div>';
      return;
    }
    host.innerHTML = state.decisions.map((item, index) =>
      '<div class="decision-row"><div><span class="cognitive-kicker">' +
      escapeHtml(item.scope) + '</span><strong>' + escapeHtml(item.source_anchor || "Общий голос") +
      '</strong><p>' + escapeHtml(item.rule) + '</p>' +
      (item.target_anchor ? '<small>Опора перевода: ' + escapeHtml(item.target_anchor) + '</small>' : '') +
      '</div><button type="button" class="cognitive-quiet" data-remove-decision="' + index + '">Отозвать</button></div>'
    ).join("");
  }
  function renderProfile(profile) {
    state.profile = profile;
    const pulse = profile.pulse || {};
    $("cognition-status").textContent =
      "Синхро-якорь " + String(profile.sync_anchor || "").slice(0, 16) +
      " · " + (pulse.sections || 0) + " структурных зон · " +
      (pulse.motifs || 0) + " повторяющихся мотивов · " +
      (pulse.tension_points || 0) + " точек решения";
    const motifs = (profile.meaning_timeline && profile.meaning_timeline.motifs) || [];
    $("motif-timeline").innerHTML = motifs.length ? motifs.map((item, index) =>
      '<article class="motif-row"><div class="motif-meta"><span class="cognitive-kicker">' +
      escapeHtml(item.trajectory) + '</span><span>' + item.section_count + ' зон / ' +
      item.occurrences + ' появлений</span></div><strong>' + escapeHtml(item.motif) +
      '</strong><div class="motif-events">' + (item.events || []).slice(0, 4).map((event) =>
      '<div><small>' + escapeHtml(event.section) + '</small><p>' +
      escapeHtml(event.excerpt) + '</p></div>').join("") +
      '</div><div class="motif-contract"><input type="text" maxlength="180" placeholder="Опорная форма на целевом языке" data-motif-target="' + index + '">' +
      '<button type="button" data-remember-motif="' + index + '">Зафиксировать связь</button></div>' +
      '<small class="cognitive-disclaimer">Лексический возврат — наблюдаемый сигнал, не доказательство символического значения.</small></article>'
    ).join("") : '<div class="cognitive-empty">Повторяющиеся многословные мотивы между разделами не обнаружены.</div>';

    const score = profile.score_layer || {};
    const metrics = [
      ["Слов", score.word_count], ["Строк", score.line_count], ["Слогов, оценка", score.syllables_estimate],
      ["Слов в предложении", score.mean_words_per_sentence],
      ["Разброс длины фраз", score.sentence_length_variation],
      ["Пауз на 100 слов", score.pause_marks_per_100_words],
      ["Доля абстрактной лексики", score.abstract_lexicon_ratio]
    ];
    $("score-layer").innerHTML = '<div class="score-grid">' + metrics.map((row) =>
      '<div class="score-metric"><strong>' + escapeHtml(row[1] == null ? "—" : row[1]) +
      '</strong><small>' + escapeHtml(row[0]) + '</small></div>').join("") + '</div>' +
      '<div class="cognitive-subline">Аллитерационные кандидаты: ' +
      escapeHtml((score.alliteration_candidates || []).map(x => x.sound + " ×" + x.count).join(" · ") || "нет устойчивого сигнала") +
      '</div><div class="cognitive-disclaimer">' + escapeHtml(score.method || "") +
      '. Ударение и фонемный состав не восстанавливаются этим приближённым анализом.</div>';

    const tensions = profile.tension_map || [];
    $("tension-map").innerHTML = tensions.length ? tensions.slice(0, 24).map((item, index) =>
      '<article class="tension-row"><div><span class="cognitive-kicker">' + escapeHtml(item.kind) +
      '</span><strong>' + escapeHtml(item.anchor) + '</strong><p>' + escapeHtml(item.excerpt) +
      '</p><small>' + escapeHtml(item.note) + '</small></div><button type="button" data-save-gap="' +
      index + '">Зафиксировать решение</button></article>'
    ).join("") : '<div class="cognitive-empty">Явные зоны многозначности и контраста не найдены.</div>';
  }
  async function analyze() {
    if (!source || !source.value.trim()) return toast("Добавьте исходный документ");
    $("cognition-analyze").disabled = true;
    $("cognition-status").textContent = "Считываем мотивы, структуру, ритм и смысловые напряжения…";
    try {
      const profile = await api("/api/cognition", { text: source.value });
      renderProfile(profile);
    } catch (error) {
      $("cognition-status").textContent = error.message;
      toast(error.message);
    } finally {
      $("cognition-analyze").disabled = false;
    }
  }
  function selectionContext(textarea) {
    const start = textarea.selectionStart || 0;
    const end = textarea.selectionEnd || 0;
    return { start, end, selected: textarea.value.slice(start, end) };
  }
  async function generateBranches() {
    const selection = selectionContext(source);
    if (!selection.selected.trim()) {
      toast("Выделите спорный фрагмент в оригинале");
      source.focus();
      return;
    }
    const context = source.value.slice(Math.max(0, selection.start - 900), Math.min(source.value.length, selection.end + 1800));
    $("generate-branches").disabled = true;
    $("branch-status").textContent = "Строим четыре контрфактические ветви…";
    $("branch-output").innerHTML = "";
    try {
      const result = await api("/api/branches", {
        snippet: selection.selected,
        context,
        source_lang: $("source-language").value,
        target_lang: $("target-language").value,
        style: $("translation-style").value,
        domain: $("translation-domain").value
      });
      state.branches = result.branches || [];
      renderBranches(state.branches, selection.selected);
      $("branch-status").textContent = "Варианты готовы. Выбор не применяется автоматически.";
    } catch (error) {
      $("branch-status").textContent = error.message;
    } finally {
      $("generate-branches").disabled = false;
    }
  }
  function renderBranches(branches, original) {
    $("branch-output").innerHTML = branches.map((item, index) =>
      '<article class="branch-card"><div class="branch-title"><span class="cognitive-kicker">ВЕТВЬ 0' +
      (index + 1) + '</span><strong>' + escapeHtml(item.strategy) + '</strong></div><p class="branch-translation">' +
      escapeHtml(item.text) + '</p><div class="branch-trade"><div><small>Что приобретает</small><p>' +
      escapeHtml(item.meaning_gain) + '</p></div><div><small>Чем жертвует</small><p>' +
      escapeHtml(item.meaning_loss) + '</p></div><div><small>Эффект рядом</small><p>' +
      escapeHtml(item.adjacent_effect) + '</p></div></div><div class="branch-actions">' +
      '<button type="button" data-branch-apply="' + index + '">Заменить выделение в переводе</button>' +
      '<button type="button" class="cognitive-quiet" data-branch-remember="' + index + '">Закрепить как правило</button>' +
      '</div></article>'
    ).join("");
    $("branch-output").dataset.original = original;
  }
  function applyBranch(index) {
    const branch = state.branches[index];
    if (!branch) return;
    const selection = selectionContext(target);
    if (!selection.selected) {
      toast("Выделите участок перевода, который нужно заменить");
      target.focus();
      return;
    }
    if (!window.confirm("Заменить только выделенный участок перевода выбранной ветвью?")) return;
    target.setRangeText(branch.text, selection.start, selection.end, "select");
    target.dispatchEvent(new Event("input", { bubbles: true }));
    toast("Ветка применена к выделенному участку");
  }
  function rememberBranch(index) {
    const branch = state.branches[index];
    if (!branch) return;
    addDecision({
      scope: "compensation",
      source_anchor: $("branch-output").dataset.original || "",
      target_anchor: branch.text,
      rule: (branch.strategy + ": " + branch.meaning_gain + " Loss: " +
        branch.meaning_loss + " Adjacent effect: " + branch.adjacent_effect).slice(0, 1990)
    });
  }
  $("cognition-analyze").addEventListener("click", analyze);
  $("generate-branches").addEventListener("click", generateBranches);
  $("save-editorial-contract").addEventListener("click", () => {
    const rule = $("editorial-contract").value.trim();
    if (!rule) return toast("Опишите голос или ритмическое правило");
    addDecision({ scope: "voice", source_anchor: "document voice", target_anchor: "", rule });
  });
  $("decision-log").addEventListener("click", (event) => {
    const remove = event.target.closest("[data-remove-decision]");
    if (remove) {
      const index = Number(remove.dataset.removeDecision);
      persistDecisions(state.decisions.filter((_, itemIndex) => itemIndex !== index));
      return;
    }
  });
  $("undo-editorial").addEventListener("click", () => {
    try {
      const history = JSON.parse(localStorage.getItem(undoKey) || "[]");
      if (!history.length) return toast("Нет предыдущего состояния для отката");
      const previous = history.pop();
      localStorage.setItem(undoKey, JSON.stringify(history));
      state.decisions = JSON.parse(previous);
      localStorage.setItem(decisionKey, JSON.stringify(state.decisions));
      renderDecisions();
      toast("Предыдущее состояние восстановлено; история решений сохранена");
    } catch (error) { toast(error.message); }
  });
  $("motif-timeline").addEventListener("click", (event) => {
    const button = event.target.closest("[data-remember-motif]");
    if (!button || !state.profile) return;
    const motif = (state.profile.meaning_timeline.motifs || [])[Number(button.dataset.rememberMotif)];
    if (!motif) return;
    const input = button.parentElement.querySelector("[data-motif-target]");
    const targetAnchor = input.value.trim();
    if (!targetAnchor) return toast("Введите устойчивую форму мотива на целевом языке");
    addDecision({
      scope: "motif",
      source_anchor: motif.motif,
      target_anchor: targetAnchor,
      rule: "Preserve this recurring image as a linked motif across the document; track its changing local function without flattening its trajectory."
    });
  });
  $("tension-map").addEventListener("click", (event) => {
    const button = event.target.closest("[data-save-gap]");
    if (!button || !state.profile) return;
    const item = (state.profile.tension_map || [])[Number(button.dataset.saveGap)];
    if (!item) return;
    const rule = window.prompt("Как компенсировать смысловой зазор или сохранить двусмысленность?", item.note);
    if (!rule || !rule.trim()) return;
    if (rule.trim().length > 2000) return toast("Решение ограничено 2000 символами");
    addDecision({ scope: "gap", source_anchor: item.anchor, target_anchor: "", rule: rule.trim() });
  });
  $("branch-output").addEventListener("click", (event) => {
    const apply = event.target.closest("[data-branch-apply]");
    if (apply) return applyBranch(Number(apply.dataset.branchApply));
    const remember = event.target.closest("[data-branch-remember]");
    if (remember) rememberBranch(Number(remember.dataset.branchRemember));
  });

  readDecisions();
})();