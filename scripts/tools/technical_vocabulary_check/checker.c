#include "checker.h"
#include <ctype.h>
#include <string.h>
#define TV_PATH_PREFIX "domains/technical_vocabulary/modules/"
#define TV_ID_PREFIX "RPR-TVT-"
#define TV_FILE_PREFIX "rpr-tvt-"
#define TV_ID_DIGITS 4U
static int has(const char *source, const char *value) { return strstr(source, value) != NULL; }
static int valid_layer_char(unsigned char c) {
    return (c >= (unsigned char)'a' && c <= (unsigned char)'z') ||
           (c >= (unsigned char)'0' && c <= (unsigned char)'9') || c == (unsigned char)'-';
}
int tv_validate_module_text(const char *source, const char *path, char *module_id, size_t capacity) {
    const char *layer_start, *layer_end, *filename;
    size_t layer_length, i;
    char layer_id[96], expected_id[32], expected_path[1024];
    if (source == NULL || path == NULL || module_id == NULL || capacity < sizeof(expected_id)) return 0;
    if (strncmp(path, TV_PATH_PREFIX, sizeof(TV_PATH_PREFIX)-1U) != 0 ||
        strstr(path, "..") != NULL || strchr(path, '\\') != NULL) return 0;
    layer_start = path + sizeof(TV_PATH_PREFIX)-1U;
    layer_end = strchr(layer_start, '/');
    if (layer_end == NULL) return 0;
    layer_length = (size_t)(layer_end-layer_start);
    if (layer_length == 0U || layer_length >= sizeof(layer_id)) return 0;
    for (i=0U;i<layer_length;++i) {
        unsigned char c=(unsigned char)layer_start[i];
        if (!valid_layer_char(c)) return 0;
        layer_id[i]=(char)c;
    }
    layer_id[layer_length]='\0';
    filename=layer_end+1;
    if (strncmp(filename,TV_FILE_PREFIX,sizeof(TV_FILE_PREFIX)-1U)!=0) return 0;
    filename += sizeof(TV_FILE_PREFIX)-1U;
    for (i=0U;i<TV_ID_DIGITS;++i) {
        if (!isdigit((unsigned char)filename[i])) return 0;
        expected_id[sizeof(TV_ID_PREFIX)-1U+i]=filename[i];
    }
    if (strcmp(filename+TV_ID_DIGITS,".rpr")!=0) return 0;
    memcpy(expected_id,TV_ID_PREFIX,sizeof(TV_ID_PREFIX)-1U);
    expected_id[sizeof(TV_ID_PREFIX)-1U+TV_ID_DIGITS]='\0';
    if (snprintf(expected_path,sizeof(expected_path),"\"%s\"",path)<0) return 0;
    if (!has(source,"\"reaper.technical-vocabulary.term.v1\"") ||
        !has(source,expected_id) || !has(source,layer_id) || !has(source,expected_path) ||
        !has(source,"\"metadata_only\"") ||
        !has(source,"export craft vocabulary_term_module()") ||
        !has(source,"export craft vocabulary_term_module_valid()")) return 0;
    memcpy(module_id,expected_id,sizeof(TV_ID_PREFIX)-1U+TV_ID_DIGITS+1U);
    return 1;
}
int tv_validate_module_set(const tv_module_source *modules,size_t count,size_t expected,FILE *output,FILE *errors) {
    size_t i,j; char current[32],prior[32];
    if (modules==NULL || count!=expected) {
        if(errors!=NULL)(void)fprintf(errors,"module count mismatch: expected %zu, received %zu\n",expected,count);
        return 0;
    }
    for(i=0U;i<count;++i) {
        if(!tv_validate_module_text(modules[i].source,modules[i].path,current,sizeof(current))) {
            if(errors!=NULL)(void)fprintf(errors,"invalid module: %s\n",modules[i].path==NULL?"(null)":modules[i].path);
            return 0;
        }
        for(j=0U;j<i;++j) {
            if(!tv_validate_module_text(modules[j].source,modules[j].path,prior,sizeof(prior)))return 0;
            if(strcmp(current,prior)==0 || strcmp(modules[i].path,modules[j].path)==0) {
                if(errors!=NULL)(void)fprintf(errors,"duplicate module identity or path: %s\n",modules[i].path);
                return 0;
            }
        }
    }
    if(output!=NULL)(void)fprintf(output,"TECHNICAL_VOCABULARY_C17:PASS modules=%zu\n",count);
    return 1;
}
