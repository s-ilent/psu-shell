/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
typedef uint8_t u8;
typedef int32_t GHR;
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define GM(o,i,T) ((T)(*(void***)(o))[i])
typedef GHR (*GBCompile)(const void*,u32,const char*,const void*,void*,const char*,const char*,u32,u32,void**,void**);
typedef GHR (*Gshader)(void*,const u32*,void**);
typedef void* (*GBPointer)(void*);
#include "native_shader_match.inc"
typedef struct {void** vt; u32 refs;} Obj;
static void *device_vt[120], *blob_vt[5];
static Obj device={device_vt,1}, blob={blob_vt,0}, replacement[64];
static u32 calls, creates, stage, fail_compile, fail_create, diagnostics;
static char last_entry[64];
static void ms_release(void** p){if(*p){Obj* o=*p;HOST_CHECK(o->refs);--o->refs;*p=0;}}
static void g_msg(const char* s){HOST_CHECK(s&&*s);}
static void gp_compiler_diagnostic(void* e,const char* s){(void)e;HOST_CHECK(s&&*s);++diagnostics;}
static void* pointer(void* p){HOST_CHECK(p==&blob);return p;}
static GHR compile(const void* s,u32 n,const char* name,const void* m,void* i,const char* entry,const char* profile,u32 f,u32 e,void** out,void** err){
    (void)m;(void)i;(void)f;(void)e;(void)err;
    HOST_CHECK(s&&n&&name&&entry&&strcmp(entry,"main"));HOST_CHECK(n==strlen(s));
    HOST_CHECK(!strcmp(profile,"ps_3_0")||!strcmp(profile,"vs_3_0"));
    stage=!strcmp(profile,"ps_3_0");HOST_CHECK(strlen(entry)<sizeof last_entry);strcpy(last_entry,entry);++calls;
    if(fail_compile==calls)return -1;
    ++blob.refs;*out=&blob;return 0;
}
static GBCompile gb_get_compiler(void){return compile;}
static GHR create(void* d,const u32* code,void** out){
    HOST_CHECK(d==&device&&code==(const u32*)&blob);HOST_CHECK(creates<COUNT(replacement));
    Obj* o=&replacement[creates++];HOST_CHECK(!o->refs);++o->refs;*out=o;
    return fail_create==creates?-1:0;
}
static GHR create_vs(void* d,const u32* code,void** out){HOST_CHECK(!stage);return create(d,code,out);}
static GHR create_ps(void* d,const u32* code,void** out){HOST_CHECK(stage);return create(d,code,out);}
#include "native_shared_compile.inc"
static u32 id(const char* name,u32 pixel){for(u32 i=0;i<COUNT(ns_programs);++i)if(ns_programs[i].pixel==pixel&&!strcmp(ns_programs[i].name,name))return i+1;HOST_CHECK(0);return 0;}
static void clear(void){ns_shared_free();HOST_CHECK(!blob.refs);for(u32 i=0;i<COUNT(replacement);++i)HOST_CHECK(!replacement[i].refs);calls=creates=fail_compile=fail_create=diagnostics=0;}
int main(void){
    blob_vt[3]=pointer;device_vt[91]=create_vs;device_vt[106]=create_ps;
    u32 v=id("SceneC1T1",0),p=id("SceneC1T1",1),va=id("SceneC2T1Add",0),pa=id("SceneC2T1Add",1);
    void *a=0,*b=0,*x=0,*y=0;
    HOST_CHECK(!ns_shared_pair(&device,p,v,&a,&b)&&!a&&!b&&!calls);
    HOST_CHECK(!ns_shared_pair(&device,0,p,&a,&b)&&!a&&!b&&!calls);
    HOST_CHECK(ns_shared_pair(&device,v,p,&a,&b)&&a&&b&&calls==2&&creates==2);
    HOST_CHECK(!strcmp(last_entry,"SceneT1PS"));
    HOST_CHECK(ns_shared_pair(&device,va,pa,&x,&y)&&x==a&&y==b&&calls==2);
    clear();
    fail_compile=2;HOST_CHECK(!ns_shared_pair(&device,v,p,&a,&b)&&!a&&!b&&calls==2&&diagnostics==1);
    HOST_CHECK(!ns_shared_pair(&device,va,pa,&a,&b)&&!a&&!b&&calls==2);
    clear();
    fail_create=1;HOST_CHECK(!ns_shared_pair(&device,v,p,&a,&b)&&!a&&!b&&calls==1&&!replacement[0].refs);
    clear();
    HOST_CHECK(ns_shared_pair(&device,v,p,&a,&b)&&calls==2);clear();
    /* A fog-specific failure must neither poison the neutral cache nor
       expose a half-pair. The compiler consumes the suffix synchronously. */
    HOST_CHECK(ns_shared_pair(&device,v,p,&a,&b)&&calls==2);
    HOST_CHECK(ns_shared_pair_variant(&device,v,p,&x,&y,1)&&x!=a&&y!=b&&calls==4);
    HOST_CHECK(!strcmp(last_entry,"SceneT1PSFog"));
    HOST_CHECK(ns_shared_pair_variant(&device,va,pa,&a,&b,1)&&a==x&&b==y&&calls==4);
    HOST_CHECK(!ns_shared_pair_variant(&device,v,p,&a,&b,2)&&!a&&!b&&calls==4);
    clear();
    fail_compile=2;
    HOST_CHECK(!ns_shared_pair_variant(&device,v,p,&a,&b,1)&&!a&&!b&&calls==2);
    HOST_CHECK(ns_shared_pair(&device,v,p,&a,&b)&&calls==4);
    clear();
    puts("PASS neutral/fog pair admission, alias caches, failure isolation, cleanup and reset");
}
