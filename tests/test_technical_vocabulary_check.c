#include "checker.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const char one[] =
"export craft vocabulary_term_module() { yield [\"reaper.technical-vocabulary.term.v1\", \"RPR-TVT-0001\", \"Compiler\", \"Compiler\", [], \"compiler-language\", \"Compiler & Language Frontend\", \"domains/technical_vocabulary/modules/compiler-language/rpr-tvt-0001.rpr\", \"metadata_only\", \"catalog_contract\", 1] } export craft vocabulary_term_module_valid() { yield true }";
static const char two[] =
"export craft vocabulary_term_module() { yield [\"reaper.technical-vocabulary.term.v1\", \"RPR-TVT-0002\", \"Parser\", \"Parser\", [], \"compiler-language\", \"Compiler & Language Frontend\", \"domains/technical_vocabulary/modules/compiler-language/rpr-tvt-0002.rpr\", \"metadata_only\", \"catalog_contract\", 2] } export craft vocabulary_term_module_valid() { yield true }";
int main(void) {
    const tv_module_source good[]={{"domains/technical_vocabulary/modules/compiler-language/rpr-tvt-0001.rpr",one},{"domains/technical_vocabulary/modules/compiler-language/rpr-tvt-0002.rpr",two}};
    const tv_module_source duplicate[]={{"domains/technical_vocabulary/modules/compiler-language/rpr-tvt-0001.rpr",one},{"domains/technical_vocabulary/modules/compiler-language/rpr-tvt-0001.rpr",one}};
    char id[32]; FILE *out=tmpfile(),*err=tmpfile();
    assert(out!=NULL&&err!=NULL);
    assert(tv_validate_module_text(one,good[0].path,id,sizeof(id))==1);
    assert(strcmp(id,"RPR-TVT-0001")==0);
    assert(tv_validate_module_text(one,"domains/technical_vocabulary/modules/memory-management/rpr-tvt-0001.rpr",id,sizeof(id))==0);
    assert(tv_validate_module_text(one,"domains/technical_vocabulary/modules/compiler-language/../rpr-tvt-0001.rpr",id,sizeof(id))==0);
    assert(tv_validate_module_set(good,2U,2U,out,err)==1);
    assert(tv_validate_module_set(good,2U,3U,out,err)==0);
    assert(tv_validate_module_set(duplicate,2U,2U,out,err)==0);
    (void)fclose(out);(void)fclose(err);(void)puts("TECHNICAL_VOCABULARY_C17_TESTS:PASS");return 0;
}
