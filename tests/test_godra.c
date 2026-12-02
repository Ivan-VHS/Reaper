#include "reaper/godra.h"
#include <stdio.h>
#include <string.h>
#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); return 0; } } while (0)
static int test_ascii_surface(void) {
 static const char source[] = "section nijenhuis.geometry\nmake M : SmoothManifold := manifold(4)\nmake N : End(T(M)) := op{ X maps_to A * X }\ncheck torsion(N) == 0\nmake P(lambda) := N - lambda * I\nmake Ldot := comm(P(lambda), L)\ncheck compatible(P, pi)\nrepeat 2 { make step := update(step + 1) }\n";
 GodRaError e={0}; REQUIRE(godra_check(source,&e)==1); return 1;
}
static int test_rejects_non_ascii_syntax(void) {
 static const char source[]="section test\nmake \xCE\xBB := 1\n"; GodRaError e={0};
 REQUIRE(godra_check(source,&e)==0); REQUIRE(strcmp(e.code,"GDR-E033")==0); REQUIRE(e.line==2u); return 1;
}
static int test_utf8_comments_and_strings(void) {
 static const char source[]="section test\n# comment \xCE\xBB\nmake label := \"Hello \xCE\xBB\"\ncheck label == \"Hello \xCE\xBB\"\n";
 GodRaError e={0}; REQUIRE(godra_check(source,&e)==1); return 1;
}
static int test_error_cases(void) {
 GodRaError e={0};
 REQUIRE(godra_check("",&e)==0 && strcmp(e.code,"GDR-E023")==0);
 memset(&e,0,sizeof e); REQUIRE(godra_check("check (1 + 2\n",&e)==0 && strcmp(e.code,"GDR-E011")==0);
 memset(&e,0,sizeof e); REQUIRE(godra_check("make N := 1\nmake N := 2\n",&e)==0 && strcmp(e.code,"GDR-E012")==0);
 memset(&e,0,sizeof e); REQUIRE(godra_check("repeat 1000001 { make x := 1 }\n",&e)==0 && strcmp(e.code,"GDR-E020")==0);
 memset(&e,0,sizeof e); REQUIRE(godra_check("make N := op{ X A * X }\n",&e)==0 && strcmp(e.code,"GDR-E009")==0);
 return 1;
}
static int test_gdx_round_trip(void) {
 static const char src[]="section bridge.test\nmake answer := 7 * 6\ncheck answer == 42\n";
 unsigned char wire[1024]; char decoded[1024]; size_t written=0u,decoded_len=0u; GodRaError e={0};
 REQUIRE(godra_exchange_encode(src,wire,sizeof wire,&written,&e)==1);
 REQUIRE(godra_exchange_validate(wire,written,&e)==1);
 REQUIRE(godra_exchange_decode(wire,written,decoded,sizeof decoded,&decoded_len,&e)==1);
 REQUIRE(decoded_len==strlen(src) && strcmp(decoded,src)==0); return 1;
}
int main(void) {
 if(!test_ascii_surface()||!test_rejects_non_ascii_syntax()||!test_utf8_comments_and_strings()||!test_error_cases()||!test_gdx_round_trip()) return 1;
 puts("GodRa v0.2 tests passed"); return 0;
}
