#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace reaper {
struct Utf8Validation { bool valid; std::size_t error_offset; };
inline Utf8Validation validate_utf8(std::string_view s) noexcept {
 const auto* p=reinterpret_cast<const unsigned char*>(s.data());
 std::size_t i=0;
 while(i<s.size()) {
  const unsigned char c=p[i]; std::uint32_t cp=0; std::size_t n=0;
  if(c<=0x7f){++i;continue;}
  if(c>=0xc2&&c<=0xdf){cp=c&0x1f;n=1;}
  else if(c>=0xe0&&c<=0xef){cp=c&0x0f;n=2;}
  else if(c>=0xf0&&c<=0xf4){cp=c&0x07;n=3;}
  else return {false,i};
  if(n>s.size()-i-1) return {false,i};
  for(std::size_t j=1;j<=n;++j){const unsigned char d=p[i+j];if((d&0xc0)!=0x80)return {false,i+j};cp=(cp<<6)|(d&0x3f);}
  if((n==2&&cp<0x800)||(n==3&&cp<0x10000)||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return {false,i};
  i+=n+1;
 }
 return {true,s.size()};
}
} // namespace reaper
