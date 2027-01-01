#ifndef REAPER_KA_PROFILE_H
#define REAPER_KA_PROFILE_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Повертає канонічне написання Reaper для точного українського ключового слова KA.
 * Пам'ять не виділяється, вхідний рядок не змінюється.
 * Для невідомого, порожнього або NULL-рядка повертається NULL.
 * Викликайте API лише після явного вибору профілю KA.
 */
const char *reaper_ka_canonical_keyword(const char *source_word);

#ifdef __cplusplus
}
#endif

#endif
