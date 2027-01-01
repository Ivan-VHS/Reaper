#include "reaper/markdown.h"
#include <string.h>
typedef struct utf8_unit { uint32_t value; size_t width; } utf8_unit_t;
typedef struct line_view { size_t content_end; size_t next_byte; } line_view_t;
typedef struct fence_view { char marker; size_t marker_count; } fence_view_t;
static void set_error(ReaperMarkdownError *error, ReaperMarkdownStatus code, size_t offset, size_t line) {
 if (error == NULL) return;
 error->code = code; error->byte_offset = offset; error->line = line;
}
static ReaperMarkdownStatus decode_utf8_one(const unsigned char *text, size_t remaining, utf8_unit_t *out) {
 uint32_t value; size_t width;
 if (text == NULL || out == NULL || remaining == 0u) return REAPER_MARKDOWN_E_UTF8;
 if (text[0] < 0x80u) { value=(uint32_t)text[0]; width=1u; }
 else if (text[0]>=0xC2u && text[0]<=0xDFu) {
  if (remaining<2u || (text[1]&0xC0u)!=0x80u) return REAPER_MARKDOWN_E_UTF8;
  value=((uint32_t)(text[0]&0x1Fu)<<6)|(uint32_t)(text[1]&0x3Fu); width=2u;
 } else if (text[0]>=0xE0u && text[0]<=0xEFu) {
  if (remaining<3u || (text[1]&0xC0u)!=0x80u || (text[2]&0xC0u)!=0x80u ||
      (text[0]==0xE0u && text[1]<0xA0u) || (text[0]==0xEDu && text[1]>=0xA0u)) return REAPER_MARKDOWN_E_UTF8;
  value=((uint32_t)(text[0]&0x0Fu)<<12)|((uint32_t)(text[1]&0x3Fu)<<6)|(uint32_t)(text[2]&0x3Fu); width=3u;
 } else if (text[0]>=0xF0u && text[0]<=0xF4u) {
  if (remaining<4u || (text[1]&0xC0u)!=0x80u || (text[2]&0xC0u)!=0x80u ||
      (text[3]&0xC0u)!=0x80u || (text[0]==0xF0u && text[1]<0x90u) ||
      (text[0]==0xF4u && text[1]>0x8Fu)) return REAPER_MARKDOWN_E_UTF8;
  value=((uint32_t)(text[0]&0x07u)<<18)|((uint32_t)(text[1]&0x3Fu)<<12)|
        ((uint32_t)(text[2]&0x3Fu)<<6)|(uint32_t)(text[3]&0x3Fu); width=4u;
 } else return REAPER_MARKDOWN_E_UTF8;
 out->value=value; out->width=width; return REAPER_MARKDOWN_OK;
}

static int line_ending(char value) { return value=='\n' || value=='\r'; }
static line_view_t line_at(const ReaperMarkdownDocument *document, size_t start) {
 line_view_t line; size_t end=start;
 while (end<document->byte_length && !line_ending(document->source[end])) ++end;
 line.content_end=end;
 if (end<document->byte_length && document->source[end]=='\r') {
  ++end; if (end<document->byte_length && document->source[end]=='\n') ++end;
 } else if (end<document->byte_length && document->source[end]=='\n') ++end;
 line.next_byte=end; return line;
}
static size_t indentation(const char *source, size_t start, size_t end) {
 size_t cursor=start;
 while(cursor<end && cursor-start<4u && source[cursor]==' ') ++cursor;
 return cursor-start;
}
static int blank_line(const ReaperMarkdownDocument *d,size_t start,size_t end) {
 size_t i; for(i=start;i<end;++i) if(d->source[i]!=' ' && d->source[i]!='\t') return 0;
 return 1;
}
static int heading_at(const ReaperMarkdownDocument *d,size_t start,size_t end,unsigned *level) {
 size_t i=start+indentation(d->source,start,end),n=0u;
 if(i-start>3u || i>=end || d->source[i]!='#') return 0;
 while(i<end && d->source[i]=='#') {++i;++n;}
 if(n>6u) return 0;
 if(i<end && d->source[i]!=' ' && d->source[i]!='\t') return 0;
 if(level!=NULL) *level=(unsigned)n; return 1;
}
static int fence_at(const ReaperMarkdownDocument *d,size_t start,size_t end,fence_view_t *f) {
 size_t i=start+indentation(d->source,start,end),n=0u; char marker;
 if(i-start>3u || i>=end) return 0;
 marker=d->source[i]; if(marker!='\x60' && marker!='~') return 0;
 while(i<end && d->source[i]==marker) {++i;++n;}
 if(n<3u) return 0;
 if(f!=NULL) {f->marker=marker;f->marker_count=n;} return 1;
}
static int closing_fence_at(const ReaperMarkdownDocument *d,size_t start,size_t end,const fence_view_t *opening) {
 size_t i=start+indentation(d->source,start,end),n=0u;
 if(i-start>3u || i>=end || d->source[i]!=opening->marker) return 0;
 while(i<end && d->source[i]==opening->marker) {++i;++n;}
 if(n<opening->marker_count) return 0;
 while(i<end) {if(d->source[i]!=' ' && d->source[i]!='\t') return 0; ++i;}
 return 1;
}
static int thematic_break_at(const ReaperMarkdownDocument *d,size_t start,size_t end) {
 size_t i=start+indentation(d->source,start,end),n=0u; char marker;
 if(i-start>3u || i>=end) return 0;
 marker=d->source[i]; if(marker!='-' && marker!='_' && marker!='*') return 0;
 for(;i<end;++i) {char v=d->source[i]; if(v==marker) ++n; else if(v!=' ' && v!='\t') return 0;}
 return n>=3u;
}

static ReaperMarkdownBlockKind list_kind_at(const ReaperMarkdownDocument *d,size_t start,size_t end) {
 size_t i=start+indentation(d->source,start,end),digits=0u; char marker;
 if(i-start>3u || i>=end) return REAPER_MARKDOWN_BLOCK_PARAGRAPH;
 marker=d->source[i];
 if((marker=='-' || marker=='+' || marker=='*') && i+1u<end &&
    (d->source[i+1u]==' ' || d->source[i+1u]=='\t')) return REAPER_MARKDOWN_BLOCK_UNORDERED_LIST;
 while(i<end && d->source[i]>='0' && d->source[i]<='9' && digits<=9u) {++i;++digits;}
 if(digits==0u || digits>9u || i+1u>=end) return REAPER_MARKDOWN_BLOCK_PARAGRAPH;
 if((d->source[i]=='.' || d->source[i]==')') && (d->source[i+1u]==' ' || d->source[i+1u]=='\t'))
  return REAPER_MARKDOWN_BLOCK_ORDERED_LIST;
 return REAPER_MARKDOWN_BLOCK_PARAGRAPH;
}
static int reference_at(const ReaperMarkdownDocument *d,size_t start,size_t end) {
 size_t i=start+indentation(d->source,start,end);
 if(i-start>3u || i>=end || d->source[i]!='[') return 0;
 ++i; while(i<end && d->source[i]!=']') ++i;
 if(i>=end) return 0; ++i; return i<end && d->source[i]==':';
}
static int html_start_at(const ReaperMarkdownDocument *d,size_t start,size_t end) {
 size_t i=start+indentation(d->source,start,end); char c;
 if(i-start>3u || i+1u>=end || d->source[i]!='<') return 0;
 c=d->source[i+1u];
 return (c>='A'&&c<='Z') || (c>='a'&&c<='z') || c=='!' || c=='?' || c=='/';
}
static int has_pipe(const ReaperMarkdownDocument *d,size_t start,size_t end) {
 size_t i; for(i=start;i<end;++i) if(d->source[i]=='|') return 1; return 0;
}
static int table_separator_at(const ReaperMarkdownDocument *d,size_t start,size_t end) {
 size_t i,dashes=0u; int pipe=0;
 for(i=start;i<end;++i) {
  char c=d->source[i]; if(c=='-') ++dashes; else if(c=='|') pipe=1;
  else if(c!=':' && c!=' ' && c!='\t') return 0;
 }
 return pipe && dashes>=3u;
}
static int table_header_at(const ReaperMarkdownDocument *d,size_t start,const line_view_t *line) {
 line_view_t second;
 if(!has_pipe(d,start,line->content_end) || line->next_byte>=d->byte_length) return 0;
 second=line_at(d,line->next_byte);
 return table_separator_at(d,line->next_byte,second.content_end);
}
static ReaperMarkdownBlockKind classify_line(const ReaperMarkdownDocument *d,size_t start,
 const line_view_t *line,unsigned *heading_level,fence_view_t *fence) {
 unsigned level=0u; fence_view_t marker={'\0',0u}; size_t indent;
 if(blank_line(d,start,line->content_end)) return REAPER_MARKDOWN_BLOCK_BLANK;
 if(fence_at(d,start,line->content_end,&marker)) {
  if(fence!=NULL) *fence=marker; return REAPER_MARKDOWN_BLOCK_FENCED_CODE;
 }
 if(heading_at(d,start,line->content_end,&level)) {
  if(heading_level!=NULL) *heading_level=level; return REAPER_MARKDOWN_BLOCK_HEADING;
 }
 if(thematic_break_at(d,start,line->content_end)) return REAPER_MARKDOWN_BLOCK_THEMATIC_BREAK;
 indent=indentation(d->source,start,line->content_end);
 if(start+indent<line->content_end && d->source[start+indent]=='>') return REAPER_MARKDOWN_BLOCK_QUOTE;
 {
  ReaperMarkdownBlockKind list=list_kind_at(d,start,line->content_end);
  if(list!=REAPER_MARKDOWN_BLOCK_PARAGRAPH) return list;
 }
 if(table_header_at(d,start,line)) return REAPER_MARKDOWN_BLOCK_TABLE;
 if(reference_at(d,start,line->content_end)) return REAPER_MARKDOWN_BLOCK_REFERENCE;
 if(html_start_at(d,start,line->content_end)) return REAPER_MARKDOWN_BLOCK_HTML;
 return REAPER_MARKDOWN_BLOCK_PARAGRAPH;
}

ReaperMarkdownStatus reaper_markdown_open(const char *source,size_t byte_length,
 ReaperMarkdownDocument *out_document,ReaperMarkdownError *error) {
 size_t cursor=0u,codepoints=0u,line_endings=0u; int previous_cr=0; ReaperMarkdownDocument doc;
 if(out_document==NULL || (source==NULL && byte_length!=0u)) {
  set_error(error,REAPER_MARKDOWN_E_ARGUMENT,0u,1u); return REAPER_MARKDOWN_E_ARGUMENT;
 }
 if(byte_length>(size_t)REAPER_MARKDOWN_MAX_DOCUMENT_BYTES) {
  set_error(error,REAPER_MARKDOWN_E_LIMIT,0u,1u); return REAPER_MARKDOWN_E_LIMIT;
 }
 if(source==NULL) source="";
 while(cursor<byte_length) {
  utf8_unit_t unit; ReaperMarkdownStatus status=decode_utf8_one(
   (const unsigned char *)source+cursor,byte_length-cursor,&unit);
  if(status!=REAPER_MARKDOWN_OK) {set_error(error,status,cursor,line_endings+1u);return status;}
  if(unit.value==0u) {set_error(error,REAPER_MARKDOWN_E_NUL,cursor,line_endings+1u);return REAPER_MARKDOWN_E_NUL;}
  if(unit.value==(uint32_t)'\r') {++line_endings;previous_cr=1;}
  else if(unit.value==(uint32_t)'\n') {if(!previous_cr) ++line_endings;previous_cr=0;}
  else previous_cr=0;
  cursor+=unit.width; ++codepoints;
 }
 doc.source=source; doc.byte_length=byte_length; doc.codepoint_count=codepoints;
 doc.line_count=byte_length==0u?0u:line_endings+(line_ending(source[byte_length-1u])?0u:1u);
 doc.cursor_byte=0u; doc.cursor_line=1u; *out_document=doc;
 set_error(error,REAPER_MARKDOWN_OK,0u,1u); return REAPER_MARKDOWN_OK;
}

ReaperMarkdownStatus reaper_markdown_next(ReaperMarkdownDocument *doc,
 ReaperMarkdownBlock *out_block,ReaperMarkdownError *error) {
 size_t start,end,line_start,block_lines=1u; line_view_t line;
 fence_view_t fence={'\0',0u}; unsigned heading_level=0u; ReaperMarkdownBlockKind kind;
 if(doc==NULL || out_block==NULL || (doc->source==NULL && doc->byte_length!=0u) ||
    doc->cursor_byte>doc->byte_length) {
  set_error(error,REAPER_MARKDOWN_E_ARGUMENT,0u,1u); return REAPER_MARKDOWN_E_ARGUMENT;
 }
 if(doc->cursor_byte==doc->byte_length) {
  set_error(error,REAPER_MARKDOWN_END,doc->byte_length,doc->cursor_line); return REAPER_MARKDOWN_END;
 }
 start=doc->cursor_byte; line_start=doc->cursor_line; line=line_at(doc,start);
 kind=classify_line(doc,start,&line,&heading_level,&fence); end=line.next_byte;
 if(kind==REAPER_MARKDOWN_BLOCK_FENCED_CODE) {
  while(end<doc->byte_length) {
   size_t current_start=end; line_view_t current=line_at(doc,current_start);
   int closing=closing_fence_at(doc,current_start,current.content_end,&fence);
   ++block_lines; end=current.next_byte; if(closing) break;
  }
 } else if(kind==REAPER_MARKDOWN_BLOCK_BLANK) {
  while(end<doc->byte_length) {
   line_view_t current=line_at(doc,end);
   if(!blank_line(doc,end,current.content_end)) break;
   ++block_lines; end=current.next_byte;
  }
 } else if(kind==REAPER_MARKDOWN_BLOCK_PARAGRAPH) {
  while(end<doc->byte_length) {
   line_view_t current=line_at(doc,end);
   if(classify_line(doc,end,&current,NULL,NULL)!=REAPER_MARKDOWN_BLOCK_PARAGRAPH) break;
   ++block_lines; end=current.next_byte;
  }
 } else if(kind==REAPER_MARKDOWN_BLOCK_UNORDERED_LIST ||
           kind==REAPER_MARKDOWN_BLOCK_ORDERED_LIST ||
           kind==REAPER_MARKDOWN_BLOCK_QUOTE ||
           kind==REAPER_MARKDOWN_BLOCK_TABLE ||
           kind==REAPER_MARKDOWN_BLOCK_HTML) {
  while(end<doc->byte_length) {
   line_view_t current=line_at(doc,end);
   ReaperMarkdownBlockKind next=classify_line(doc,end,&current,NULL,NULL); int continuation;
   if(kind==REAPER_MARKDOWN_BLOCK_HTML) continuation=next!=REAPER_MARKDOWN_BLOCK_BLANK;
   else if(kind==REAPER_MARKDOWN_BLOCK_TABLE)
    continuation=next==REAPER_MARKDOWN_BLOCK_PARAGRAPH && has_pipe(doc,end,current.content_end);
   else continuation=next==kind;
   if(!continuation) break;
   ++block_lines; end=current.next_byte;
  }
 }
 out_block->kind=kind; out_block->byte_start=start; out_block->byte_end=end;
 out_block->line_start=line_start; out_block->line_count=block_lines;
 out_block->heading_level=heading_level; doc->cursor_byte=end; doc->cursor_line+=block_lines;
 set_error(error,REAPER_MARKDOWN_OK,end,doc->cursor_line); return REAPER_MARKDOWN_OK;
}

ReaperMarkdownStatus reaper_markdown_copy_block(const ReaperMarkdownDocument *doc,
 const ReaperMarkdownBlock *block,char *output,size_t output_capacity,size_t *output_bytes) {
 size_t length;
 if(doc==NULL || block==NULL || output==NULL ||
    (doc->source==NULL && doc->byte_length!=0u) ||
    block->byte_start>block->byte_end || block->byte_end>doc->byte_length)
  return REAPER_MARKDOWN_E_ARGUMENT;
 length=block->byte_end-block->byte_start;
 if(output_capacity<=length) return REAPER_MARKDOWN_E_CAPACITY;
 if(length!=0u) memcpy(output,doc->source+block->byte_start,length);
 output[length]='\0'; if(output_bytes!=NULL) *output_bytes=length;
 return REAPER_MARKDOWN_OK;
}
const char *reaper_markdown_block_kind_name(ReaperMarkdownBlockKind kind) {
 switch(kind) {
  case REAPER_MARKDOWN_BLOCK_BLANK:return "blank";
  case REAPER_MARKDOWN_BLOCK_HEADING:return "heading";
  case REAPER_MARKDOWN_BLOCK_FENCED_CODE:return "fenced-code";
  case REAPER_MARKDOWN_BLOCK_QUOTE:return "quote";
  case REAPER_MARKDOWN_BLOCK_UNORDERED_LIST:return "unordered-list";
  case REAPER_MARKDOWN_BLOCK_ORDERED_LIST:return "ordered-list";
  case REAPER_MARKDOWN_BLOCK_TABLE:return "table";
  case REAPER_MARKDOWN_BLOCK_THEMATIC_BREAK:return "thematic-break";
  case REAPER_MARKDOWN_BLOCK_REFERENCE:return "reference";
  case REAPER_MARKDOWN_BLOCK_HTML:return "html";
  case REAPER_MARKDOWN_BLOCK_PARAGRAPH:return "paragraph";
  default:return "unknown";
 }
}
const char *reaper_markdown_status_name(ReaperMarkdownStatus status) {
 switch(status) {
  case REAPER_MARKDOWN_OK:return "REAPER_MARKDOWN_OK";
  case REAPER_MARKDOWN_END:return "REAPER_MARKDOWN_END";
  case REAPER_MARKDOWN_E_ARGUMENT:return "REAPER_MARKDOWN_E_ARGUMENT";
  case REAPER_MARKDOWN_E_LIMIT:return "REAPER_MARKDOWN_E_LIMIT";
  case REAPER_MARKDOWN_E_UTF8:return "REAPER_MARKDOWN_E_UTF8";
  case REAPER_MARKDOWN_E_NUL:return "REAPER_MARKDOWN_E_NUL";
  case REAPER_MARKDOWN_E_CAPACITY:return "REAPER_MARKDOWN_E_CAPACITY";
  default:return "REAPER_MARKDOWN_E_UNKNOWN";
 }
}
static int open_ffi_source(const char *source,ReaperMarkdownDocument *doc) {
 size_t length=0u;
 if(source==NULL) return 0;
 while(source[length]!='\0') {
  if(length>=(size_t)REAPER_MARKDOWN_MAX_DOCUMENT_BYTES) return 0;
  ++length;
 }
 return reaper_markdown_open(source,length,doc,NULL)==REAPER_MARKDOWN_OK;
}
uint32_t reaper_markdown_abi_version_v1(void) {return (uint32_t)REAPER_MARKDOWN_ABI_V1;}
int reaper_markdown_is_valid_v1(const char *source) {
 ReaperMarkdownDocument doc; return open_ffi_source(source,&doc);
}
uint64_t reaper_markdown_codepoint_count_v1(const char *source) {
 ReaperMarkdownDocument doc;
 if(!open_ffi_source(source,&doc)) return REAPER_MARKDOWN_FFI_ERROR;
 return (uint64_t)doc.codepoint_count;
}
uint64_t reaper_markdown_line_count_v1(const char *source) {
 ReaperMarkdownDocument doc;
 if(!open_ffi_source(source,&doc)) return REAPER_MARKDOWN_FFI_ERROR;
 return (uint64_t)doc.line_count;
}
uint64_t reaper_markdown_block_count_v1(const char *source) {
 ReaperMarkdownDocument doc; ReaperMarkdownBlock block;
 uint64_t count=0u; ReaperMarkdownStatus status;
 if(!open_ffi_source(source,&doc)) return REAPER_MARKDOWN_FFI_ERROR;
 while((status=reaper_markdown_next(&doc,&block,NULL))==REAPER_MARKDOWN_OK) {
  if(count>=(uint64_t)REAPER_MARKDOWN_MAX_BLOCKS) return REAPER_MARKDOWN_FFI_ERROR;
  ++count;
 }
 return status==REAPER_MARKDOWN_END?count:REAPER_MARKDOWN_FFI_ERROR;
}
uint64_t reaper_markdown_heading_count_v1(const char *source) {
 ReaperMarkdownDocument doc; ReaperMarkdownBlock block;
 uint64_t count=0u; ReaperMarkdownStatus status;
 if(!open_ffi_source(source,&doc)) return REAPER_MARKDOWN_FFI_ERROR;
 while((status=reaper_markdown_next(&doc,&block,NULL))==REAPER_MARKDOWN_OK) {
  if(block.kind==REAPER_MARKDOWN_BLOCK_HEADING) ++count;
  if(count>(uint64_t)REAPER_MARKDOWN_MAX_BLOCKS) return REAPER_MARKDOWN_FFI_ERROR;
 }
 return status==REAPER_MARKDOWN_END?count:REAPER_MARKDOWN_FFI_ERROR;
}
