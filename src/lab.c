#define _GNU_SOURCE
#include <stdio.h>
#include <sched.h>
#include <sys/syscall.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <dlfcn.h>
#include <unistd.h>
#include <fcntl.h>
#include <math.h>
#include <stdarg.h>
#define LAB "../"
typedef unsigned U;
typedef int I;
typedef float F;
static long long ts(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000000LL+t.tv_nsec/1000;}
#define note(...) do { if(0) fprintf(stderr,__VA_ARGS__); } while(0)
#include <sys/stat.h>
static int owned_dir=-1;
static struct stat owned_hint;
static void clear_hint(void){
    if(owned_dir<0)return;
    struct stat current;
    int ok=!fstatat(owned_dir,"powervr.ini",&current,AT_SYMLINK_NOFOLLOW)
        && owned_hint.st_ino==current.st_ino && owned_hint.st_dev==current.st_dev
        && current.st_size==owned_hint.st_size && current.st_nlink==1;
    int removed=ok && !unlinkat(owned_dir,"powervr.ini",0);
    close(owned_dir);owned_dir=-1;
    note("K4 driver option removed=%d\n",removed);
}
__attribute__((constructor)) static void hint_k(void){
    char path[192];
    if(!getcwd(path,sizeof path))return;
    if(!getenv("SHAR_WORK") || strcmp(path,getenv("SHAR_WORK")))return;
    static const char config[]="[default]\nShaderRecompileEnable=0\n";
    int d=open(".",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if(d<0)return;
    int f=openat(d,"powervr.ini",O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
    if(f<0){close(d);return;}
    ssize_t sent=write(f,config,sizeof(config)-1);
    if(fstat(f,&owned_hint)){close(f);close(d);return;}
    close(f);owned_dir=d;
    if(sent!=sizeof(config)-1){clear_hint();return;}
    note("K4 private shader option; no global file\n");
}
__attribute__((destructor)) static void release_hint(void){clear_hint();}

static void *(*gp)(const char*);
static int frame,draws,tris,vp,fbo,prog,clear,ortho,nd,projloc[128],pc[128],seen[128],persp,changes;
static char track[161];
static int trace,night_harbour,previous_harbour;
static void event(char c){if(trace && nd<160)track[nd++]=c;}
static void (*bindfb)(U,U);
static void (*view)(I,I,I,I);

#include "effect.h"
static void bfb(U t,U b){if(t!=0x8ca8){fbo=b;event(b?'F':'f');}bindfb(t,active&&!b?rt:b);}
static void viewport(I x,I y,I w,I h){vp++;event('V');if(trace && vp<7)note("vp %d %d %d %d fbo %d\n",x,y,w,h,fbo);lastvp[0]=x;lastvp[1]=y;lastvp[2]=w;lastvp[3]=h;view(sx(x),sx(y),sx(w),sx(h));}
static void (*clr)(U);
static void gclear(U m){clear++;event((m&0x4000)?'C':'Z');before_clear(m);clr(m);}
static void (*use)(U);
// The game owns prog. held19 is a private clone left bound only between
// consecutive scene draws. Queries, real uniform writes and pass boundaries
// must all see the application program. No draw calls are merged or reordered.
static void flush19(void){
 if(held19){qglUseProgram(prog);held19=0;}
}
static void (*del19)(U);
static void delete19(U p){flush19();valid13=0;del19(p);}
#define QUERY19(name,T) static void (*real19##name)(U,T*); \
 static void get19##name(U key,T *v){if(key==GL_CURRENT_PROGRAM)flush19();real19##name(key,v);}
QUERY19(GetIntegerv,I)
QUERY19(GetFloatv,F)
QUERY19(GetBooleanv,GLboolean)
static void useprog(U p){
 if(opt13 && valid13 && p && p<128 && prog==p){use13++;return;}
 if(held19){held19=0;skip19++;}
 valid13=1;
 if(prog!=p){changes++;prog=p;event('p');}use(p);}
static I (*getloc)(U,const char*);
static I loc(U p,const char*n){int k=getloc(p,n);if(p<128&&strcmp(n,"projection")==0){projloc[p]=k;seen[p]=1;note("projection p=%u k=%d\n",p,k);}return k;}
typedef struct { U type, synced; union {F f[16];I i;}; } Shadow;
static Shadow shadow[128][64];
static void stale24(U p,U loc,U copies);
static void reset24(U p);
static unsigned cache_hits,cache_faults;
static int cache_ok=1;
// This shadow tracks only application uniforms. A link clears all slots.
static inline int cache19_uniform(I loc,I n,U type,int values,const void *v){
 if((U)prog>=128 || !prog || (U)loc>=64)return 0;
 Shadow *p=shadow[prog]+loc;
 if(!v || n<1 || n>64-loc || !type){reset24(prog);memset(shadow[prog],0,sizeof shadow[prog]);return 0;}
 // Only elide single-slot, bitwise-identical writes after a real write.
 // Always forward arrays, transposed matrices and unknown types.
 if(n==1 && cache_ok && p->type==type && !memcmp(p->f,v,values*4)){
    // Keep the destination clean even where application writes must pass through.
    return l8_active;
 }
 for(int j=0;j<n;j++){
    if(p[j].synced)stale24(prog,loc+j,p[j].synced);
    p[j].synced=0;p[j].type=type;
    memcpy(p[j].f,(const char*)v+j*values*4,4*values);
 }
 return 0;
}
static inline int reuse_uniform(I loc,I n,U type,int values,const void *v){
 int skip=cache19_uniform(loc,n,type,values,v);
 if(!skip)flush19();
 return skip;
}
static __typeof__(&glUniform1fv) origUniform1fv;
static void kUniform1fv(I k,I n,const F*v){if(!reuse_uniform(k,n,GL_FLOAT,1,v))origUniform1fv(k,n,v);}
static __typeof__(&glUniform1f) origUniform1f;
static void kUniform1f(I k,F a){if(!reuse_uniform(k,1,GL_FLOAT,1,(F[]){a}))origUniform1f(k,a);}
static __typeof__(&glUniform2fv) origUniform2fv;
static void kUniform2fv(I k,I n,const F*v){if(!reuse_uniform(k,n,GL_FLOAT_VEC2,2,v))origUniform2fv(k,n,v);}
static __typeof__(&glUniform2f) origUniform2f;
static void kUniform2f(I k,F a,F b){if(!reuse_uniform(k,1,GL_FLOAT_VEC2,2,(F[]){a,b}))origUniform2f(k,a,b);}
static __typeof__(&glUniform3fv) origUniform3fv;
static void kUniform3fv(I k,I n,const F*v){if(!reuse_uniform(k,n,GL_FLOAT_VEC3,3,v))origUniform3fv(k,n,v);}
static __typeof__(&glUniform3f) origUniform3f;
static void kUniform3f(I k,F a,F b,F c){if(!reuse_uniform(k,1,GL_FLOAT_VEC3,3,(F[]){a,b,c}))origUniform3f(k,a,b,c);}
static __typeof__(&glUniform4fv) origUniform4fv;
static void kUniform4fv(I k,I n,const F*v){if(!reuse_uniform(k,n,GL_FLOAT_VEC4,4,v))origUniform4fv(k,n,v);}
static __typeof__(&glUniform4f) origUniform4f;
static void kUniform4f(I k,F a,F b,F c,F d){if(!reuse_uniform(k,1,GL_FLOAT_VEC4,4,(F[]){a,b,c,d}))origUniform4f(k,a,b,c,d);}
static __typeof__(&glUniform1iv) origUniform1iv;
static void kUniform1iv(I k,I n,const I*v){if(!reuse_uniform(k,n,GL_INT,1,v))origUniform1iv(k,n,v);}
static __typeof__(&glUniform1i) origUniform1i;
static void kUniform1i(I k,I a){if(!reuse_uniform(k,1,GL_INT,1,(I[]){a}))origUniform1i(k,a);}
static __typeof__(&glUniform2iv) origUniform2iv;
static void kUniform2iv(I k,I n,const I*v){if(!reuse_uniform(k,n,GL_INT_VEC2,2,v))origUniform2iv(k,n,v);}
static __typeof__(&glUniform2i) origUniform2i;
static void kUniform2i(I k,I a,I b){if(!reuse_uniform(k,1,GL_INT_VEC2,2,(I[]){a,b}))origUniform2i(k,a,b);}
static __typeof__(&glUniform3iv) origUniform3iv;
static void kUniform3iv(I k,I n,const I*v){if(!reuse_uniform(k,n,GL_INT_VEC3,3,v))origUniform3iv(k,n,v);}
static __typeof__(&glUniform3i) origUniform3i;
static void kUniform3i(I k,I a,I b,I c){if(!reuse_uniform(k,1,GL_INT_VEC3,3,(I[]){a,b,c}))origUniform3i(k,a,b,c);}
static __typeof__(&glUniform4iv) origUniform4iv;
static void kUniform4iv(I k,I n,const I*v){if(!reuse_uniform(k,n,GL_INT_VEC4,4,v))origUniform4iv(k,n,v);}
static __typeof__(&glUniform4i) origUniform4i;
static void kUniform4i(I k,I a,I b,I c,I d){if(!reuse_uniform(k,1,GL_INT_VEC4,4,(I[]){a,b,c,d}))origUniform4i(k,a,b,c,d);}
static __typeof__(&glUniformMatrix2fv) origUniformMatrix2fv;
static void kUniformMatrix2fv(I k,I n,GLboolean transpose,const F*v){if(!reuse_uniform(k,n,transpose?0:GL_FLOAT_MAT2,4,v))origUniformMatrix2fv(k,n,transpose,v);}
static __typeof__(&glUniformMatrix3fv) origUniformMatrix3fv;
static void kUniformMatrix3fv(I k,I n,GLboolean transpose,const F*v){if(!reuse_uniform(k,n,transpose?0:GL_FLOAT_MAT3,9,v))origUniformMatrix3fv(k,n,transpose,v);}
static void (*mat)(I,I,unsigned char,const F*);
static void matrix(I k,I n,unsigned char t,const F*v){if(v && (U)prog<128&&seen[prog]&&k==projloc[prog]&&n==1){int z=(fabsf(v[15])<0.01f)?1:2;pc[prog]=z;if(z==2)ortho++;else persp++;event(z==1?'3':'2');}if(!reuse_uniform(k,n,t?0:GL_FLOAT_MAT4,16,v))mat(k,n,t,v);}
#include "texture.h"
#include "material.h"
static void (*da)(U,I,I);
static void (*de)(U,I,U,const void*);
// Sample one in 32 calls in the separate RAM benchmark only.
static unsigned sample_n,sample_mat,sample_draw,sample_back;
static int take_sample(void){return edge_bench && l8_active && !((draws+frame*13)&31);}
static void draw(int count){if(!draws && edge_bench)l8_first=ts();material(count);
 if(!restore_program)flush19();
 if(opt19 && trial19==3 && ((draws+frame)%17)==0){
    I actual=-1;qglGetIntegerv(GL_CURRENT_PROGRAM,&actual);checked19++;
    if((U)actual!=(restore_program?clone19:(U)prog)){
       if(!bad19++)note("L19 mismatch frame=%d p=%d clone=%u actual=%d\n",frame,prog,clone19,actual);
       qglUseProgram(restore_program?clone19:(U)prog);
    }
 }
 draws++;tris+=count/3;if(trace&&draws<8)note("d %d fbo=%d prog=%d pc=%d n=%d\n",draws,fbo,prog,prog<128?pc[prog]:0,count);}
static void arr(U m,I f,I n){
 if(!take_sample()){draw(n);da(m,f,n);end_material();return;}
 long long t0=ts();draw(n);long long t1=ts();da(m,f,n);long long t2=ts();end_material();long long t3=ts();
 sample_n++;sample_mat+=t1-t0;sample_draw+=t2-t1;sample_back+=t3-t2;
}
static void elem(U m,I n,U t,const void*a){
 if(!take_sample()){draw(n);de(m,n,t,a);end_material();return;}
 long long t0=ts();draw(n);long long t1=ts();de(m,n,t,a);long long t2=ts();end_material();long long t3=ts();
 sample_n++;sample_mat+=t1-t0;sample_draw+=t2-t1;sample_back+=t3-t2;
}
void *SDL_GL_GetProcAddress(const char *s){
 if(!gp)gp=dlsym(RTLD_NEXT,"SDL_GL_GetProcAddress");
 void *p=gp(s); if(!p)return p;
#define HOOK(k,f,r) if(!strcmp(s,"gl" #k)){f=p;return r;}
 HOOK(BindTexture,bind_game,game_bind) HOOK(ActiveTexture,unit_game,game_unit)
 HOOK(TexImage2D,image_game,game_image) HOOK(TexSubImage2D,sub_game,game_sub)
 HOOK(DeleteTextures,delete_game,game_delete)
 HOOK(Enable,real_enable,enable_state) HOOK(Disable,real_disable,disable_state)
 HOOK(DepthMask,real_depthmask,mask_depth) HOOK(BlendFunc,real_blend,set_blend)
 HOOK(BlendFuncSeparate,real_separate,set_separate)
 HOOK(BindFramebuffer,bindfb,bfb) HOOK(Scissor,sc,clip) HOOK(Viewport,view,viewport) HOOK(Clear,clr,gclear)
 HOOK(GetIntegerv,real19GetIntegerv,get19GetIntegerv)
 HOOK(GetFloatv,real19GetFloatv,get19GetFloatv)
 HOOK(GetBooleanv,real19GetBooleanv,get19GetBooleanv)
 HOOK(DeleteProgram,del19,delete19)
 HOOK(UseProgram,use,useprog) HOOK(GetUniformLocation,getloc,loc) HOOK(UniformMatrix4fv,mat,matrix)
 HOOK(Uniform1fv,origUniform1fv,kUniform1fv)
 HOOK(Uniform1f,origUniform1f,kUniform1f)
 HOOK(Uniform2fv,origUniform2fv,kUniform2fv)
 HOOK(Uniform2f,origUniform2f,kUniform2f)
 HOOK(Uniform3fv,origUniform3fv,kUniform3fv)
 HOOK(Uniform3f,origUniform3f,kUniform3f)
 HOOK(Uniform4fv,origUniform4fv,kUniform4fv)
 HOOK(Uniform4f,origUniform4f,kUniform4f)
 HOOK(Uniform1iv,origUniform1iv,kUniform1iv)
 HOOK(Uniform1i,origUniform1i,kUniform1i)
 HOOK(Uniform2iv,origUniform2iv,kUniform2iv)
 HOOK(Uniform2i,origUniform2i,kUniform2i)
 HOOK(Uniform3iv,origUniform3iv,kUniform3iv)
 HOOK(Uniform3i,origUniform3i,kUniform3i)
 HOOK(Uniform4iv,origUniform4iv,kUniform4iv)
 HOOK(Uniform4i,origUniform4i,kUniform4i)
 HOOK(UniformMatrix2fv,origUniformMatrix2fv,kUniformMatrix2fv)
 HOOK(UniformMatrix3fv,origUniformMatrix3fv,kUniformMatrix3fv)
 HOOK(DrawArrays,da,arr) HOOK(DrawElements,de,elem) HOOK(ShaderSource,real_shader,source) HOOK(LinkProgram,real_link,track_link)
 HOOK(CompileShader,compile_game,compile_material)
 return p;
}
static void warm_tiles(void){
 static int complete;
 if(complete || frame<10 || frame>120 || zone>32 || !ready || !delete_game)return;
 if(!unpack_ok())return;
 I unit,tex; qglGetIntegerv(GL_ACTIVE_TEXTURE,&unit);
 qglActiveTexture(GL_TEXTURE0);
 qglGetIntegerv(GL_TEXTURE_BINDING_2D,&tex);
 long long start=ts();
 ink_early((U)tex);
 qglActiveTexture(unit);complete=1;
 note("CP04I primed=%u bytes=%u rejected=%u us=%lld frame=%d\n",ink_resident,ink_bytes,ink_reject,ts()-start,frame);
}
static void (*swapreal)(void*);
int SDL_GL_SetSwapInterval(int n){int(*real)(int)=dlsym(RTLD_NEXT,"SDL_GL_SetSwapInterval");int rc=real(n);if(frame<3)note("swapInterval=%d rc=%d\n",n,rc);return rc;}
// Only the game render thread. The initial set must be the stock four CPUs.
// On L7 restore that set around pthread_create so a streaming or sound
// worker does not inherit the render pin. Do not alter explicit attributes.
#include <pthread.h>
#include <errno.h>
static _Thread_local int pinned20,night20,skip20;
static _Thread_local cpu_set_t prior20,one20;
static unsigned calls20;
int pthread_create(pthread_t *thread,const pthread_attr_t *attr,
                   void *(*entry)(void *),void *arg){
    int (*next)(pthread_t *,const pthread_attr_t *,void *(*)(void *),void *)=
        dlsym(RTLD_NEXT,"pthread_create");
    if(!next)return EAGAIN;
    __atomic_add_fetch(&calls20,1,__ATOMIC_RELAXED);
    if(!pinned20 || !night20 || skip20)return next(thread,attr,entry,arg);
    cpu_set_t now;
    if(sched_getaffinity(0,sizeof now,&now)||!CPU_EQUAL(&now,&one20)||
       sched_setaffinity(0,sizeof prior20,&prior20)){
        skip20=1;return next(thread,attr,entry,arg);
    }
    pinned20=0;
    int rc=next(thread,attr,entry,arg);
    if(!sched_getaffinity(0,sizeof now,&now)&&CPU_EQUAL(&now,&prior20)&&
       !sched_setaffinity(0,sizeof one20,&one20))pinned20=1;
    else skip20=1;
    note("L20 thread frame=%d child=%d resumed=%d\n",frame,rc,pinned20);
    return rc;
}
static void render_core(long long work,long long wait){
    static int night_end,hot_until,pressure,seen20;
    if(school_night)night_end=frame+60;
    night20=frame<night_end;
    if(frame%120==0 && night20 && edge_bench)
        note("L20 thread frame=%d count=%u pin=%d skip=%d hot=%d\n",frame,
          __atomic_load_n(&calls20,__ATOMIC_RELAXED),pinned20,skip20,hot_until>frame);
    int play=night20 && vp>=12 && zone>=80 && mode==1 && done && !inspect_tex && !unpaced;
    if(!play){seen20=pressure=hot_until=0;}
    else{
        if(seen20<90)seen20++;
        int busy=draws>=375 || (draws>=325 && work-wait>30500);
        if(busy){if(pressure<4)pressure++;}
        else if(pressure)pressure--;
        if(pressure>=3)hot_until=frame+120;
    }
    int hot=play && seen20>=60 && frame<hot_until &&
        __atomic_load_n(&calls20,__ATOMIC_RELAXED)>=4;
    if(!night20 && frame%12!=0)return;
    int pin=core_on && (!night20 || hot);
    if(skip20 || pinned20==pin || (!pinned20 && (vp<12 || zone<80)))return;
    cpu_set_t now;
    if(syscall(SYS_gettid)!=getpid() || sched_getaffinity(0,sizeof now,&now)){skip20=1;return;}
    if(!pinned20){
        CPU_ZERO(&prior20);for(int i=0;i<4;i++)CPU_SET(i,&prior20);
        if(!CPU_EQUAL(&now,&prior20)){skip20=1;return;}
        CPU_ZERO(&one20);CPU_SET(3,&one20);
    }else if(!CPU_EQUAL(&now,&one20)){skip20=1;return;}
    if(sched_setaffinity(0,sizeof now,pinned20?&prior20:&one20)){skip20=1;return;}
    pinned20=!pinned20;
    note("main affinity frame=%d cpu=%s\n",frame,pinned20?"3":"original");
}


static long long last;
void SDL_GL_SwapWindow(void*w){
 flush19();
 if(!swapreal)swapreal=dlsym(RTLD_NEXT,"SDL_GL_SwapWindow");
 if(frame==90)clear_hint();
 switch_parts=night_lawns=0;
 visible[MAT_ROOM]=0;
 resolve();warm_materials();warm_tiles();long long begin=ts();swapreal(w);long long end=ts();
 pace(!unpaced && (mode==1 || mode==4) && done && zone>32,end);
 long long paced=ts();
 render_core(last?end-last:0,end-begin);
 valid13=texvalid13=unitvalid13=known13=enabled13=0;
 using11=0;car11=0;edge_applied=edge_eligible=0;edge_kmh=edge_strength=0.f;
 invalidate_state();tick(paced-last,end-begin);last=paced;frame++;nd=0;draws=tris=vp=clear=ortho=persp=changes=0;trace=0;
}
