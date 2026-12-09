#include "reaper/most_text.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
typedef struct { uint32_t value; size_t width; } Utf8Unit;
static MostTextStatus decode_one(const unsigned char *s,size_t n,Utf8Unit *out){uint32_t cp;size_t w;if(n==0u||s==NULL||out==NULL)return MOST_TEXT_E_UTF8;if(s[0]<0x80u){cp=s[0];w=1u;}else if(s[0]>=0xC2u&&s[0]<=0xDFu){if(n<2u||(s[1]&0xC0u)!=0x80u)return MOST_TEXT_E_UTF8;cp=((uint32_t)(s[0]&0x1Fu)<<6)|(uint32_t)(s[1]&0x3Fu);w=2u;}else if(s[0]>=0xE0u&&s[0]<=0xEFu){if(n<3u||(s[1]&0xC0u)!=0x80u||(s[2]&0xC0u)!=0x80u)return MOST_TEXT_E_UTF8;if((s[0]==0xE0u&&s[1]<0xA0u)||(s[0]==0xEDu&&s[1]>=0xA0u))return MOST_TEXT_E_UTF8;cp=((uint32_t)(s[0]&0x0Fu)<<12)|((uint32_t)(s[1]&0x3Fu)<<6)|(uint32_t)(s[2]&0x3Fu);w=3u;}else if(s[0]>=0xF0u&&s[0]<=0xF4u){if(n<4u||(s[1]&0xC0u)!=0x80u||(s[2]&0xC0u)!=0x80u||(s[3]&0xC0u)!=0x80u)return MOST_TEXT_E_UTF8;if((s[0]==0xF0u&&s[1]<0x90u)||(s[0]==0xF4u&&s[1]>0x8Fu))return MOST_TEXT_E_UTF8;cp=((uint32_t)(s[0]&7u)<<18)|((uint32_t)(s[1]&0x3Fu)<<12)|((uint32_t)(s[2]&0x3Fu)<<6)|(uint32_t)(s[3]&0x3Fu);w=4u;}else return MOST_TEXT_E_UTF8;out->value=cp;out->width=w;return MOST_TEXT_OK;}
MostTextStatus most_text_validate_utf8(const char *text,size_t bytes,size_t *count){size_t i=0u,n=0u;if(text==NULL&&bytes!=0u)return MOST_TEXT_E_ARGUMENT;if(bytes>MOST_TEXT_MAX_BYTES)return MOST_TEXT_E_LIMIT;while(i<bytes){Utf8Unit u;MostTextStatus s=decode_one((const unsigned char*)text+i,bytes-i,&u);if(s!=MOST_TEXT_OK)return s;i+=u.width;++n;}if(count!=NULL)*count=n;return MOST_TEXT_OK;}
static size_t encode(uint32_t c,char *o){if(c<0x80u){o[0]=(char)c;return 1u;}if(c<0x800u){o[0]=(char)(0xC0u|(c>>6));o[1]=(char)(0x80u|(c&63u));return 2u;}if(c<0x10000u){o[0]=(char)(0xE0u|(c>>12));o[1]=(char)(0x80u|((c>>6)&63u));o[2]=(char)(0x80u|(c&63u));return 3u;}o[0]=(char)(0xF0u|(c>>18));o[1]=(char)(0x80u|((c>>12)&63u));o[2]=(char)(0x80u|((c>>6)&63u));o[3]=(char)(0x80u|(c&63u));return 4u;}
MostTextStatus most_text_normalize(const char *src,size_t bytes,unsigned flags,char *out,size_t cap,size_t *out_bytes){size_t i=0u,n=0u;if((src==NULL&&bytes!=0u)||out==NULL||cap==0u)return MOST_TEXT_E_ARGUMENT;if(bytes>MOST_TEXT_MAX_BYTES)return MOST_TEXT_E_LIMIT;if(most_text_validate_utf8(src,bytes,NULL)!=MOST_TEXT_OK)return MOST_TEXT_E_UTF8;while(i<bytes){Utf8Unit u;char tmp[4];size_t w;(void)decode_one((const unsigned char*)src+i,bytes-i,&u);uint32_t c=u.value;if(flags&MOST_TEXT_FOLD_YO){if(c==0x451u)c=0x435u;else if(c==0x401u)c=0x415u;}if((flags&MOST_TEXT_FOLD_ASCII_CASE)&&c>='A'&&c<='Z')c+=(uint32_t)('a'-'A');w=encode(c,tmp);if(w>cap-1u-n)return MOST_TEXT_E_CAPACITY;memcpy(out+n,tmp,w);n+=w;i+=u.width;}out[n]='\0';if(out_bytes!=NULL)*out_bytes=n;return MOST_TEXT_OK;}
MostTextStatus most_alias_resolve(const char *src,size_t bytes,unsigned flags,const MostAliasEntry *entries,size_t count,const char **id){char key[MOST_TEXT_MAX_BYTES+1u];if(id==NULL||(entries==NULL&&count!=0u))return MOST_TEXT_E_ARGUMENT;*id=NULL;MostTextStatus s=most_text_normalize(src,bytes,flags,key,sizeof key,NULL);if(s!=MOST_TEXT_OK)return s;for(size_t i=0u;i<count;++i){char alias[MOST_TEXT_MAX_BYTES+1u];if(entries[i].alias==NULL||entries[i].canonical_id==NULL)continue;s=most_text_normalize(entries[i].alias,strlen(entries[i].alias),flags,alias,sizeof alias,NULL);if(s==MOST_TEXT_OK&&strcmp(key,alias)==0){*id=entries[i].canonical_id;return MOST_TEXT_OK;}}return MOST_TEXT_E_NOT_FOUND;}
MostPluralCategory most_plural_ru_integer(uint64_t v){uint64_t a=v%100u,b=v%10u;if(a>=11u&&a<=14u)return MOST_PLURAL_MANY;if(b==1u)return MOST_PLURAL_ONE;if(b>=2u&&b<=4u)return MOST_PLURAL_FEW;return MOST_PLURAL_MANY;}
MostTextStatus most_plural_format_ru(uint64_t n,const char *one,const char *few,const char *many,char *out,size_t cap){if(one==NULL||few==NULL||many==NULL||out==NULL||cap==0u)return MOST_TEXT_E_ARGUMENT;MostPluralCategory c=most_plural_ru_integer(n);const char *form=c==MOST_PLURAL_ONE?one:c==MOST_PLURAL_FEW?few:many;int k=snprintf(out,cap,"%" PRIu64 " %s",n,form);if(k<0)return MOST_TEXT_E_ARGUMENT;if((size_t)k>=cap){out[0]='\0';return MOST_TEXT_E_CAPACITY;}return MOST_TEXT_OK;}
const char *most_text_status_name(MostTextStatus s){switch(s){case MOST_TEXT_OK:return "MOST_TEXT_OK";case MOST_TEXT_E_ARGUMENT:return "MOST_TEXT_E_ARGUMENT";case MOST_TEXT_E_UTF8:return "MOST_TEXT_E_UTF8";case MOST_TEXT_E_LIMIT:return "MOST_TEXT_E_LIMIT";case MOST_TEXT_E_CAPACITY:return "MOST_TEXT_E_CAPACITY";case MOST_TEXT_E_NOT_FOUND:return "MOST_TEXT_E_NOT_FOUND";default:return "MOST_TEXT_E_UNKNOWN";}}

MostTextStatus most_alias_resolve_layout(const char *source,size_t bytes,unsigned flags,
 const MostAliasEntry *entries,size_t count,const char **canonical_id)
{
 static const char *const map[128]={
 [113]="й",[119]="ц",[101]="у",[114]="к",[116]="е",[121]="н",[117]="г",[105]="ш",[111]="щ",[112]="з",
 [97]="ф",[115]="ы",[100]="в",[102]="а",[103]="п",[104]="р",[106]="о",[107]="л",[108]="д",
 [122]="я",[120]="ч",[99]="с",[118]="м",[98]="и",[110]="т",[109]="ь"
 };
 char repaired[MOST_TEXT_MAX_BYTES+1u];size_t out=0u;
 if(source==NULL||canonical_id==NULL)return MOST_TEXT_E_ARGUMENT;
 *canonical_id=NULL;if(bytes>MOST_TEXT_MAX_BYTES)return MOST_TEXT_E_LIMIT;
 for(size_t i=0u;i<bytes;++i){unsigned char ch=(unsigned char)source[i];
  if(ch>=128u)return MOST_TEXT_E_NOT_FOUND;
  const char *r=map[ch];
  if(r!=NULL){size_t n=strlen(r);if(n>MOST_TEXT_MAX_BYTES-out)return MOST_TEXT_E_LIMIT;memcpy(repaired+out,r,n);out+=n;}
  else repaired[out++]=(char)ch;
 }
 repaired[out]='\0';
 return most_alias_resolve(repaired,out,flags,entries,count,canonical_id);
}
