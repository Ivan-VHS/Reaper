#include "reaper/markdown.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void test_spans(void) {
 static const char source[]="# Документ\r\n\r\nТекст **ж**.\n~~~rpr\n# это код, а не заголовок\n~~~\n- пункт\n";
 ReaperMarkdownDocument d; ReaperMarkdownBlock b; ReaperMarkdownError e;
 size_t seen=0u,previous=0u,headings=0u,fences=0u,blanks=0u,lists=0u,copied_bytes=0u;
 char copied[128]; ReaperMarkdownStatus s;
 assert(reaper_markdown_open(source,sizeof source-1u,&d,&e)==REAPER_MARKDOWN_OK);
 assert(d.byte_length==sizeof source-1u && d.line_count==7u);
 while((s=reaper_markdown_next(&d,&b,&e))==REAPER_MARKDOWN_OK) {
  assert(b.byte_start==previous && b.byte_start<b.byte_end && b.byte_end<=sizeof source-1u);
  assert(b.line_count>0u); previous=b.byte_end; ++seen;
  if(b.kind==REAPER_MARKDOWN_BLOCK_HEADING) {++headings;assert(b.heading_level==1u&&b.line_start==1u);}
  else if(b.kind==REAPER_MARKDOWN_BLOCK_BLANK) ++blanks;
  else if(b.kind==REAPER_MARKDOWN_BLOCK_FENCED_CODE) {
   ++fences;assert(b.line_count==3u);
   assert(reaper_markdown_copy_block(&d,&b,copied,sizeof copied,&copied_bytes)==REAPER_MARKDOWN_OK);
   assert(copied_bytes==b.byte_end-b.byte_start);
   assert(strcmp(copied,"~~~rpr\n# это код, а не заголовок\n~~~\n")==0);
  } else if(b.kind==REAPER_MARKDOWN_BLOCK_UNORDERED_LIST) ++lists;
 }
 assert(s==REAPER_MARKDOWN_END && previous==sizeof source-1u);
 assert(seen==5u&&headings==1u&&blanks==1u&&fences==1u&&lists==1u);
}
static void test_unicode_lines(void) {
 static const char source[]="ёж\r\nduck\n"; ReaperMarkdownDocument d;
 assert(reaper_markdown_open(source,sizeof source-1u,&d,NULL)==REAPER_MARKDOWN_OK);
 assert(d.codepoint_count==9u&&d.line_count==2u);
}
static void test_empty(void) {
 ReaperMarkdownDocument d; ReaperMarkdownBlock b;
 assert(reaper_markdown_open("",0u,&d,NULL)==REAPER_MARKDOWN_OK);
 assert(d.codepoint_count==0u&&d.line_count==0u);
 assert(reaper_markdown_next(&d,&b,NULL)==REAPER_MARKDOWN_END);
}
static void test_invalid(void) {
 static const char malformed[]={(char)0xC0,(char)0xAF};
 static const char nul[]={'a','\0','b'};
 ReaperMarkdownDocument d; ReaperMarkdownError e; ReaperMarkdownBlock b; char small[2];
 assert(reaper_markdown_open(malformed,sizeof malformed,&d,&e)==REAPER_MARKDOWN_E_UTF8);
 assert(e.byte_offset==0u);
 assert(reaper_markdown_open(nul,sizeof nul,&d,&e)==REAPER_MARKDOWN_E_NUL);
 assert(reaper_markdown_open("paragraph",9u,&d,&e)==REAPER_MARKDOWN_OK);
 assert(reaper_markdown_next(&d,&b,&e)==REAPER_MARKDOWN_OK);
 assert(reaper_markdown_copy_block(&d,&b,small,sizeof small,NULL)==REAPER_MARKDOWN_E_CAPACITY);
}
static void test_table_rule(void) {
 static const char source[]="| name | value |\n| --- | ---: |\n| duck | 1 |\n\n---\n";
 ReaperMarkdownDocument d; ReaperMarkdownBlock b;
 assert(reaper_markdown_open(source,sizeof source-1u,&d,NULL)==REAPER_MARKDOWN_OK);
 assert(reaper_markdown_next(&d,&b,NULL)==REAPER_MARKDOWN_OK);
 assert(b.kind==REAPER_MARKDOWN_BLOCK_TABLE&&b.line_count==3u);
 assert(reaper_markdown_next(&d,&b,NULL)==REAPER_MARKDOWN_OK&&b.kind==REAPER_MARKDOWN_BLOCK_BLANK);
 assert(reaper_markdown_next(&d,&b,NULL)==REAPER_MARKDOWN_OK&&b.kind==REAPER_MARKDOWN_BLOCK_THEMATIC_BREAK);
 assert(reaper_markdown_next(&d,&b,NULL)==REAPER_MARKDOWN_END);
}
static void test_ffi(void) {
 const char *source="# Ёж\n\nТекст\n";
 assert(reaper_markdown_abi_version_v1()==1u);
 assert(reaper_markdown_is_valid_v1(source)==1);
 assert(reaper_markdown_codepoint_count_v1(source)!=REAPER_MARKDOWN_FFI_ERROR);
 assert(reaper_markdown_line_count_v1(source)==3u);
 assert(reaper_markdown_block_count_v1(source)==3u);
 assert(reaper_markdown_heading_count_v1(source)==1u);
 assert(reaper_markdown_is_valid_v1("\xC0\xAF")==0);
}
int main(void) {
 test_spans();test_unicode_lines();test_empty();test_invalid();test_table_rule();test_ffi();
 puts("Reaper Markdown Document Core v1: OK");return 0;
}
