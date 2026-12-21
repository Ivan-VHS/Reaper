#ifndef HYR_SCENE_H
#define HYR_SCENE_H

#include "hyr/hyr.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_SCENE_HISTORY_CAPACITY 64u
#define HYR_SCENE_SAVE_VERSION 1u
#define HYR_SCENE_SAVE_BYTES (32u + HYR_MAX_ENTITIES * 124u + 4u)

typedef struct HyrEditorCommand {
    HyrHandle entity;
    HyrTransform before;
    HyrTransform after;
} HyrEditorCommand;

/* Scene editor model: deterministic selection and transform command history.
 * A graphical editor is a host UI built on this command surface. */
typedef struct HyrSceneEditor {
    HyrWorld *world;
    HyrHandle selected;
    HyrEditorCommand history[HYR_SCENE_HISTORY_CAPACITY];
    uint32_t history_count;
    uint32_t history_cursor;
} HyrSceneEditor;

HyrStatus hyr_scene_save(
    const HyrWorld *world,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes);
HyrStatus hyr_scene_load(
    HyrWorld *world,
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint64_t destination_world_id);
HyrStatus hyr_scene_editor_init(HyrSceneEditor *editor, HyrWorld *world);
HyrStatus hyr_scene_editor_select(HyrSceneEditor *editor, HyrHandle entity);
HyrStatus hyr_scene_editor_transform(HyrSceneEditor *editor, HyrTransform transform);
HyrStatus hyr_scene_editor_undo(HyrSceneEditor *editor);
HyrStatus hyr_scene_editor_redo(HyrSceneEditor *editor);

#ifdef __cplusplus
}
#endif
#endif
