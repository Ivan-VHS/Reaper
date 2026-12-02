#include "reaper/project_quality.h"

#include <float.h>
#include <math.h>
#include <string.h>

static const char *const specialization_aliases[] = {
"Профилизация", "Профильная направленность",
    "Профессиональная специализация", "Предметная специализация",
    "Отраслевая специализация", "Профессиональное профилирование",
    "Узкопрофильная ориентация", "Экспертная направленность",
    "Функциональная специализация", "Тематическая специализация",
    "Профильная дифференциация", "Предметная концентрация",
    "Профессиональная профилизация", "Специализированная направленность",
    "Компетентностная специализация", "Отраслевое профилирование",
    "Целевая специализация", "Углублённая профильная подготовка",
    "Экспертная специализация", "Системная профилизация"
};

static const char *const tactfulness_aliases[] = {
"Деликатность", "Дипломатичность", "Корректность",
    "Учтивость", "Вежливость", "Обходительность", "Предупредительность",
    "Сдержанность", "Чуткость", "Уважительность", "Этичность",
    "Тактичное поведение", "Корректность взаимодействия",
    "Деликатность общения", "Чувство меры", "Коммуникативная гибкость",
    "Доброжелательность", "Ненавязчивость", "Внимательность к собеседнику",
    "Культура взаимодействия"
};

static const char *const formula_aliases[] = {
"Математическая строгость формул и расчётов",
    "Вычислительная точность",
    "Формальная корректность математических выражений",
    "Расчётная обоснованность", "Алгоритмическая определённость",
    "Математическая выверенность", "Точность вычислительных операций",
    "Строгость математического аппарата",
    "Корректность расчётных зависимостей", "Формальная непротиворечивость",
    "Вычислительная надёжность",
    "Однозначность математической формализации", "Аналитическая точность",
    "Размерная согласованность формул", "Воспроизводимость расчётов",
    "Корректность вычислительных процедур",
    "Точность математического моделирования",
    "Методологическая строгость вычислений",
    "Проверяемость математических выражений",
    "Согласованность формул и расчётных моделей"
};

static const char *const naming_aliases[] = {
"Разработка названий", "Создание названий",
    "Формирование брендов", "Бренд-нейминг", "Создание брендовых имён",
    "Разработка фирменных наименований", "Проектирование названий",
    "Генерация названий", "Брендовая номинация", "Коммерческая номинация",
    "Разработка товарных знаков", "Формирование бренд-идентичности",
    "Создание вербальной идентичности",
    "Лингвистическое проектирование бренда", "Марочная номинация",
    "Разработка корпоративных имён", "Концептуализация названия",
    "Формирование имиджевого имени", "Создание рыночного наименования",
    "Стратегический нейминг"
};

static const char *const marketing_aliases[] = {
"Продвижение", "Рыночное позиционирование",
    "Коммерческое продвижение", "Бренд-менеджмент", "Рыночная коммуникация",
    "Рекламная деятельность", "Марочная стратегия", "Коммерческая стратегия",
    "Рыночное развитие", "Продвижение продукции", "Управление спросом",
    "Продвижение бренда", "Маркетинговое управление", "Рыночная аналитика",
    "Стратегическое продвижение", "Коммуникационный менеджмент",
    "Клиентское взаимодействие", "Формирование спроса",
    "Рыночная дифференциация", "Комплекс маркетинговых мероприятий"
};

static const char *const recognition_aliases[] = {
"Известность", "Распознаваемость", "Идентифицируемость",
    "Узнаваемость бренда", "Брендовая заметность", "Рыночная известность",
    "Потребительская узнаваемость", "Визуальная идентифицируемость",
    "Марочная узнаваемость", "Информационная заметность",
    "Репутационная известность", "Устойчивое распознавание",
    "Брендовая идентификация", "Потребительское распознавание",
    "Медийная заметность", "Общественная известность",
    "Ассоциативная узнаваемость", "Визуальная запоминаемость",
    "Сила брендового присутствия", "Уровень распознавания бренда"
};

static const ReaperQualityConcept CONCEPTS[REAPER_QUALITY_CONCEPT_COUNT] = {
    { "specialization", "Specialization", "Специализация",
      "Defines the product's primary domain, supported scope and explicit exclusions.",
      specialization_aliases, sizeof specialization_aliases / sizeof specialization_aliases[0] },
    { "tactfulness", "Tactfulness", "Тактичность",
      "Defines audience, respectful tone, urgency, consent and explicit communication of uncertainty.",
      tactfulness_aliases, sizeof tactfulness_aliases / sizeof tactfulness_aliases[0] },
    { "formula_technicality", "Formula and calculation rigor", "Техничность формул и расчётов",
      "Defines units, finite domains, precision, rounding, tolerances, determinism and reproducible checks.",
      formula_aliases, sizeof formula_aliases / sizeof formula_aliases[0] },
    { "naming", "Naming", "Нейминг",
      "Defines the canonical product name and stable machine-readable slug.",
      naming_aliases, sizeof naming_aliases / sizeof naming_aliases[0] },
    { "marketing", "Marketing", "Маркетинг",
      "Allows only audience-facing claims linked to inspectable project evidence.",
      marketing_aliases, sizeof marketing_aliases / sizeof marketing_aliases[0] },
    { "recognition", "Recognition", "Узнаваемость",
      "Represents recognition as measured evidence; an unmeasured value is not zero or an estimate.",
      recognition_aliases, sizeof recognition_aliases / sizeof recognition_aliases[0] }
};

static size_t bounded_length(const char *value, size_t limit) {
    size_t length = 0u;
    if (value == NULL) return 0u;
    while (length < limit && value[length] != '\0') ++length;
    return length;
}

static int has_text(const char *value, size_t limit) {
    return value != NULL && value[0] != '\0' && bounded_length(value, limit) < limit;
}

static int valid_formula_contract(const ReaperFormulaContract *contract) {
    if (contract == NULL || !has_text(contract->id, 96u) || !has_text(contract->unit, 64u)) return 0;
    if (contract->precision < REAPER_FORMULA_BINARY32 ||
        contract->precision > REAPER_FORMULA_EXACT_INTEGER) return 0;
    if (contract->rounding < REAPER_ROUND_NEAREST_EVEN ||
        contract->rounding > REAPER_ROUND_UP) return 0;
    if (!isfinite(contract->absolute_tolerance) || contract->absolute_tolerance < 0.0) return 0;
    if (!isfinite(contract->relative_tolerance) || contract->relative_tolerance < 0.0) return 0;
    if (contract->precision == REAPER_FORMULA_EXACT_INTEGER &&
        (contract->absolute_tolerance != 0.0 || contract->relative_tolerance != 0.0)) return 0;
    return contract->deterministic == 1;
}

size_t reaper_quality_concept_count(void) {
    return REAPER_QUALITY_CONCEPT_COUNT;
}

const ReaperQualityConcept *reaper_quality_concept_at(size_t index) {
    return index < REAPER_QUALITY_CONCEPT_COUNT ? &CONCEPTS[index] : NULL;
}

const ReaperQualityConcept *reaper_quality_concept_find(const char *id) {
    if (!has_text(id, 96u)) return NULL;
    for (size_t i = 0; i < REAPER_QUALITY_CONCEPT_COUNT; ++i) {
        if (strcmp(CONCEPTS[i].id, id) == 0) return &CONCEPTS[i];
    }
    return NULL;
}

size_t reaper_quality_alias_lookup(
    const char *alias,
    const ReaperQualityConcept **matches,
    size_t capacity
) {
    if (!has_text(alias, 256u)) return 0u;
    size_t count = 0u;
    for (size_t i = 0; i < REAPER_QUALITY_CONCEPT_COUNT; ++i) {
        const ReaperQualityConcept *concept = &CONCEPTS[i];
        int found = strcmp(alias, concept->label_ru) == 0;
        for (size_t j = 0; !found && j < concept->alias_count; ++j) {
            found = strcmp(alias, concept->aliases_ru[j]) == 0;
        }
        if (found) {
            if (matches != NULL && count < capacity) matches[count] = concept;
            ++count;
        }
    }
    return count;
}

int reaper_quality_concept_validate(void) {
    for (size_t i = 0; i < REAPER_QUALITY_CONCEPT_COUNT; ++i) {
        const ReaperQualityConcept *concept = &CONCEPTS[i];
        if (!has_text(concept->id, 96u) || !has_text(concept->label_en, 96u) ||
            !has_text(concept->label_ru, 160u) || !has_text(concept->definition, 320u) ||
            concept->aliases_ru == NULL || concept->alias_count != REAPER_QUALITY_ALIASES_PER_CONCEPT) {
            return 0;
        }
        for (size_t previous = 0; previous < i; ++previous) {
            if (strcmp(concept->id, CONCEPTS[previous].id) == 0) return 0;
        }
        for (size_t j = 0; j < concept->alias_count; ++j) {
            if (!has_text(concept->aliases_ru[j], 256u)) return 0;
            for (size_t k = 0; k < j; ++k) {
                if (strcmp(concept->aliases_ru[j], concept->aliases_ru[k]) == 0) return 0;
            }
        }
    }
    return 1;
}

int reaper_quality_slug_valid(const char *slug) {
    const size_t length = bounded_length(slug, 64u);
    if (length == 0u || length >= 64u) return 0;
    if (!((slug[0] >= 'a' && slug[0] <= 'z') || (slug[0] >= '0' && slug[0] <= '9'))) return 0;
    if (!((slug[length - 1u] >= 'a' && slug[length - 1u] <= 'z') ||
          (slug[length - 1u] >= '0' && slug[length - 1u] <= '9'))) return 0;
    int previous_hyphen = 0;
    for (size_t i = 0; i < length; ++i) {
        const char c = slug[i];
        const int hyphen = c == '-';
        if (!hyphen && !((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) return 0;
        if (hyphen && previous_hyphen) return 0;
        previous_hyphen = hyphen;
    }
    return 1;
}

static int valid_text_array(const char *const *values, size_t count, size_t maximum) {
    if (values == NULL || count == 0u || count > maximum) return 0;
    for (size_t i = 0; i < count; ++i) {
        if (!has_text(values[i], 256u)) return 0;
        for (size_t j = 0; j < i; ++j) {
            if (strcmp(values[i], values[j]) == 0) return 0;
        }
    }
    return 1;
}

static int text_array_contains(const char *const *values, size_t count, const char *value) {
    if (values == NULL || value == NULL) return 0;
    for (size_t i = 0; i < count; ++i) {
        if (values[i] != NULL && strcmp(values[i], value) == 0) return 1;
    }
    return 0;
}

int reaper_quality_slug_registry_validate(const char *const *slugs, size_t count) {
    if (slugs == NULL || count == 0u || count > 1024u) return 0;
    for (size_t i = 0; i < count; ++i) {
        if (!reaper_quality_slug_valid(slugs[i])) return 0;
        for (size_t j = 0; j < i; ++j) {
            if (strcmp(slugs[i], slugs[j]) == 0) return 0;
        }
    }
    return 1;
}

ReaperQualityStatus reaper_quality_profile_validate(const ReaperProjectQualityProfile *profile) {
    if (profile == NULL) return REAPER_QUALITY_INVALID_ARGUMENT;
    if (!has_text(profile->specialization_id, 96u) ||
        !valid_text_array(profile->scope_ids, profile->scope_count, 128u) ||
        !valid_text_array(profile->exclusion_ids, profile->exclusion_count, 128u)) {
        return REAPER_QUALITY_INVALID_SPECIALIZATION;
    }
    for (size_t i = 0; i < profile->scope_count; ++i) {
        if (text_array_contains(profile->exclusion_ids, profile->exclusion_count,
                                profile->scope_ids[i])) {
            return REAPER_QUALITY_INVALID_SPECIALIZATION;
        }
    }
    if (profile->audience < REAPER_QUALITY_AUDIENCE_END_USER ||
        profile->audience > REAPER_QUALITY_AUDIENCE_DEVELOPER ||
        profile->tone < REAPER_QUALITY_TONE_RESPECTFUL || profile->tone > REAPER_QUALITY_TONE_NEUTRAL ||
        profile->urgency < REAPER_QUALITY_URGENCY_INFORMATIONAL ||
        profile->urgency > REAPER_QUALITY_URGENCY_CRITICAL ||
        profile->consent_required != 1 || profile->uncertainty_explicit != 1) {
        return REAPER_QUALITY_INVALID_INTERACTION;
    }
    if (!has_text(profile->brand_name, 128u) || !reaper_quality_slug_valid(profile->name_slug)) {
        return REAPER_QUALITY_INVALID_NAME;
    }
    if (profile->formula_count == 0u || profile->formula_count > REAPER_QUALITY_MAX_FORMULAS ||
        profile->formulas == NULL) return REAPER_QUALITY_INVALID_FORMULA;
    for (size_t i = 0; i < profile->formula_count; ++i) {
        if (!valid_formula_contract(&profile->formulas[i])) return REAPER_QUALITY_INVALID_FORMULA;
        for (size_t j = 0; j < i; ++j) {
            if (strcmp(profile->formulas[i].id, profile->formulas[j].id) == 0) {
                return REAPER_QUALITY_INVALID_FORMULA;
            }
        }
    }
    if (profile->claim_count > 64u ||
        (profile->claim_count > 0u &&
         (!has_text(profile->value_proposition, 512u) || profile->claims == NULL))) {
        return REAPER_QUALITY_UNSUPPORTED_MARKETING_CLAIM;
    }
    for (size_t i = 0; i < profile->claim_count; ++i) {
        const ReaperMarketingClaim *claim = &profile->claims[i];
        if (!has_text(claim->id, 96u) || !has_text(claim->statement, 512u) ||
            !valid_text_array(claim->evidence_refs, claim->evidence_count, 32u)) {
            return REAPER_QUALITY_UNSUPPORTED_MARKETING_CLAIM;
        }
        for (size_t j = 0; j < i; ++j) {
            if (strcmp(claim->id, profile->claims[j].id) == 0) {
                return REAPER_QUALITY_UNSUPPORTED_MARKETING_CLAIM;
            }
        }
    }
    if (profile->recognition == REAPER_RECOGNITION_UNMEASURED) {
        if (profile->recognition_sample_count != 0u || profile->recognition_source_id != NULL ||
            profile->recognition_window_days != 0u || profile->recognition_rate != 0.0) {
            return REAPER_QUALITY_INVALID_RECOGNITION;
        }
    } else if (profile->recognition == REAPER_RECOGNITION_MEASURED) {
        if (profile->recognition_sample_count == 0u ||
            !has_text(profile->recognition_source_id, 128u) ||
            profile->recognition_window_days == 0u ||
            !isfinite(profile->recognition_rate) ||
            profile->recognition_rate < 0.0 || profile->recognition_rate > 1.0) {
            return REAPER_QUALITY_INVALID_RECOGNITION;
        }
    } else {
        return REAPER_QUALITY_INVALID_RECOGNITION;
    }
    return REAPER_QUALITY_OK;
}

int reaper_quality_formula_matches(
    const ReaperFormulaContract *contract,
    double actual,
    double expected,
    double *absolute_error
) {
    if (absolute_error != NULL) *absolute_error = 0.0;
    if (!valid_formula_contract(contract) || !isfinite(actual) || !isfinite(expected)) return 0;
    if (contract->precision == REAPER_FORMULA_DECIMAL128) return 0;
    if (contract->precision == REAPER_FORMULA_BINARY32 &&
        ((double)(float)actual != actual || (double)(float)expected != expected)) return 0;
    if (contract->precision == REAPER_FORMULA_EXACT_INTEGER) {
        const double exact_limit = 9007199254740991.0;
        if (trunc(actual) != actual || trunc(expected) != expected ||
            fabs(actual) > exact_limit || fabs(expected) > exact_limit) return 0;
    }
    const long double actual_value = (long double)actual;
    const long double expected_value = (long double)expected;
    const long double difference = fabsl(actual_value - expected_value);
    const long double scale = fmaxl(fabsl(actual_value), fabsl(expected_value));
    const long double limit = (long double)contract->absolute_tolerance +
        (long double)contract->relative_tolerance * scale;
    if (!isfinite(difference) || !isfinite(limit) || difference > (long double)DBL_MAX) return 0;
    if (absolute_error != NULL) *absolute_error = (double)difference;
    return difference <= limit;
}
