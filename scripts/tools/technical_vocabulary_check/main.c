#include "checker.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#define TV_MAX_MODULES 1000U
#define TV_PATH_BUFFER 1024U
#define TV_SOURCE_CAPACITY 8192U
static void release_modules(tv_module_source *modules,size_t count) {
    size_t i; for(i=0U;i<count;++i){free((void *)modules[i].path);free((void *)modules[i].source);} free(modules);
}
int main(int argc,char **argv) {
    size_t expected=400U,count=0U; tv_module_source *modules; char line[TV_PATH_BUFFER];
    if(argc>2){(void)fprintf(stderr,"usage: technical-vocabulary-check [expected-count]\n");return 2;}
    if(argc==2){
        char *end=NULL; unsigned long value; errno=0; value=strtoul(argv[1],&end,10);
        if(errno!=0||end==argv[1]||*end!='\0'||value==0UL||value>(unsigned long)TV_MAX_MODULES){
            (void)fprintf(stderr,"invalid expected module count\n");return 2;
        } expected=(size_t)value;
    }
    modules=calloc(TV_MAX_MODULES,sizeof(*modules));
    if(modules==NULL){(void)fprintf(stderr,"unable to allocate module registry\n");return 2;}
    while(fgets(line,sizeof(line),stdin)!=NULL) {
        size_t n=strlen(line),read_count; char *path,*source; FILE *input;
        if(n>0U&&line[n-1U]=='\n')line[--n]='\0';
        else if(!feof(stdin)){(void)fprintf(stderr,"module path exceeds input limit\n");release_modules(modules,count);return 2;}
        if(n==0U)continue;
        if(count>=TV_MAX_MODULES){(void)fprintf(stderr,"module limit exceeded\n");release_modules(modules,count);return 2;}
        path=malloc(n+1U); source=malloc(TV_SOURCE_CAPACITY);
        if(path==NULL||source==NULL){free(path);free(source);release_modules(modules,count);return 2;}
        (void)memcpy(path,line,n+1U);
        input=fopen(path,"rb");
        if(input==NULL){(void)fprintf(stderr,"cannot open module: %s\n",path);free(path);free(source);release_modules(modules,count);return 2;}
        read_count=fread(source,1U,TV_SOURCE_CAPACITY-1U,input);
        if(ferror(input)!=0||fgetc(input)!=EOF){
            (void)fprintf(stderr,"module source exceeds the read limit: %s\n",path);
            (void)fclose(input);free(path);free(source);release_modules(modules,count);return 2;
        }
        (void)fclose(input);source[read_count]='\0';
        modules[count].path=path;modules[count].source=source;++count;
    }
    if(ferror(stdin)!=0){(void)fprintf(stderr,"failed reading module path list\n");release_modules(modules,count);return 2;}
    {const int valid=tv_validate_module_set(modules,count,expected,stdout,stderr);release_modules(modules,count);return valid?0:1;}
}
