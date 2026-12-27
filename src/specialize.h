// CP04. The original linked program remains the source of truth for state.
// Only substitute a program for the duration of one textured draw.
#include "../tables/families.inc"
#define EXTRA_GL(X) X(GetAttachedShaders) X(GetActiveAttrib) X(BindAttribLocation) X(GetAttribLocation) \
 X(GetActiveUniform) X(GetUniformfv) X(GetUniformiv) X(Uniform1fv) X(Uniform2fv) X(Uniform3fv) X(Uniform4fv) \
 X(UniformMatrix2fv) X(UniformMatrix3fv) X(UniformMatrix4fv) X(DeleteProgram) X(GetShaderiv)
#define DECLARE(n) static __typeof__(&gl##n) sp##n;
EXTRA_GL(DECLARE)
static int split_api(void){
 static int ok;
 if(ok)return ok>0;
 ok=-1;
#define LOAD_SP(n) if(!(sp##n=gp("gl"#n)))return 0;
 EXTRA_GL(LOAD_SP)
 ok=1;return 1;
}
typedef struct { I src,dst; U type; } Slot;
typedef struct { U id; int count,attempted,hasMean,hasRole,lastRole; Mean lastMean; uint64_t clean24,all24; unsigned char index24[64]; Slot map[64]; uint64_t valid; F cache[64][16]; } Copy;
typedef struct {char *vs,*fs;U vertex;int small; Copy *copies[FAMILIES+1];} Bundle;
static Bundle bank[128];
// Reverse edges are added only when a validated source is synchronized.
// No work on duplicate writes. Every other write only touches consumers.
static void stale24(U p,U loc,U copies){
 while(copies){
    U f=__builtin_ctz(copies);copies&=copies-1;
    Copy *c=bank[p].copies[f];
    c->clean24 &= ~(UINT64_C(1)<<c->index24[loc]);
 }
}
static void reset24(U p){
 for(U f=0;f<=FAMILIES;f++){
    Copy *c=bank[p].copies[f];
    if(c)c->clean24=0;
 }
}
static inline void synced24(Copy *c,U i,Shadow *s,U bit){
 s->synced|=bit;c->clean24|=UINT64_C(1)<<i;
}
static char *sources[16];
static unsigned char primary[16];
static void (*real_link)(U);
static void (*real_shader)(U,I,const char*const*,const I*);
static void shader(U id,I n,const char*const*s,const I*len){
 if(id<16)primary[id]=0;
 if(id<16 && n==1 && !len && s && *s && real_link && split_api()){
    const char *tail=strstr(*s,style_tail);
    if(tail){
        const char *plain[]={*s,dual_base};
        I sizes[]={(I)(tail-*s),-1};
        real_shader(id,2,plain,sizes);
        primary[id]=1;
    }else real_shader(id,n,s,len);
 }else real_shader(id,n,s,len);
 if(id>=16)return;
 free(sources[id]);sources[id]=NULL;
 if(n<1 || n>4 || !s)return;
 char buf[32768];size_t used=0;
 for(int i=0;i<n;i++){
    if(!s[i])return;
    size_t bytes=len && len[i]>=0?(size_t)len[i]:strlen(s[i]);
    if(bytes>=sizeof buf-used)return;
    memcpy(buf+used,s[i],bytes);used+=bytes;
 }
 buf[used]=0;sources[id]=strdup(buf);
}
static void track_link(U p){
 flush19();valid13=0;
 real_link(p);
 if(p>=128 || !split_api())return;
 Bundle *b=bank+p;
 for(int i=0;i<=FAMILIES;i++)if(b->copies[i]){
    if(b->copies[i]->id)spDeleteProgram(b->copies[i]->id);
    free(b->copies[i]);
 }
 if(b->vertex)qglDeleteShader(b->vertex);
 free(b->vs);free(b->fs);memset(b,0,sizeof *b);
 programs[p]=(Program){0};memset(shadow[p],0,sizeof shadow[p]);
 U ids[2];I n=0;spGetAttachedShaders(p,2,&n,ids);
 if(n!=2)return;
 for(int i=0;i<2;i++){
    U id=ids[i];I type=0;
    if(id>=16 || !sources[id])continue;
    spGetShaderiv(id,GL_SHADER_TYPE,&type);
    if(type==GL_VERTEX_SHADER)b->vs=strdup(sources[id]);
    else if(type==GL_FRAGMENT_SHADER){
        const char *tail=strstr(sources[id],style_tail);
        if(tail){b->fs=strndup(sources[id],tail-sources[id]);b->small=primary[id];}
    }
 }
 note("CP04 link %u vertex=%d textured=%d\n",p,!!b->vs,!!b->fs);
}
static int bind_inputs(U p,U dst){
 I count=0;qglGetProgramiv(p,GL_ACTIVE_ATTRIBUTES,&count);
 for(I i=0;i<count;i++){
    char name[128];I len=0,size;U type;
    spGetActiveAttrib(p,i,sizeof name,&len,&size,&type,name);
    if(len<1 || len>=127 || size!=1)return 0;
    I loc=spGetAttribLocation(p,name);if(loc<0)return 0;
    spBindAttribLocation(dst,loc,name);
 }
 return count>0;
}
static int map_slots(U p,U dst,Copy *c){
 I count=0;qglGetProgramiv(dst,GL_ACTIVE_UNIFORMS,&count);
 for(I i=0;i<count;i++){
    char name[128];I len=0,size;U type;
    spGetActiveUniform(dst,i,sizeof name,&len,&size,&type,name);
    if(len<1 || len>=120 || size<1 || size>64-c->count)return 0;
    switch(type){
    case GL_FLOAT: case GL_FLOAT_VEC2: case GL_FLOAT_VEC3: case GL_FLOAT_VEC4:
    case GL_INT: case GL_BOOL: case GL_SAMPLER_2D: case GL_FLOAT_MAT2:
    case GL_FLOAT_MAT3: case GL_FLOAT_MAT4:break;
    default:note("CP04 unexpected type %s %x\n",name,type);return 0;
    }
    char *sub=strstr(name,"[0]");
    if(size>1 && (!sub || sub[3]))return 0;
    for(int j=0;j<size;j++){
        if(j)snprintf(sub,8,"[%d]",j);
        I src=qglGetUniformLocation(p,name),target=qglGetUniformLocation(dst,name);
        if(src<0 || target<0)return 0;
        for(int k=0;k<c->count;k++)if(c->map[k].src==src)return 0;
        if((U)src<64)c->index24[src]=(unsigned char)c->count;
        c->all24|=UINT64_C(1)<<c->count;
        c->map[c->count++]=(Slot){src,target,type};
    }
 }
 return count>0;
}
static void specialize(U p,int f,Bundle *b,Copy *c){
 c->attempted=1;
 if(!b->vertex)b->vertex=compile_shader(GL_VERTEX_SHADER,b->vs);
 if(!b->vertex)return;
 char buf[16384];
 int len=snprintf(buf,sizeof buf,"%s%s",b->fs,f==FAMILIES?style_tail:fragments[f]);
 if(len<=0 || len>=sizeof buf)return;
 U fs=compile_shader(GL_FRAGMENT_SHADER,buf);
 if(!fs)return;
 U dst=qglCreateProgram();
 if(!dst){qglDeleteShader(fs);return;}
 qglAttachShader(dst,b->vertex);qglAttachShader(dst,fs);qglDeleteShader(fs);
 I ok=0;
 if(bind_inputs(p,dst)){
    qglLinkProgram(dst);
    qglGetProgramiv(dst,GL_LINK_STATUS,&ok);
 }
 if(ok && map_slots(p,dst,c))c->id=dst;
 else spDeleteProgram(dst);
}
static Copy *prepare_copy(U p,int f,Bundle *b){
 Copy *c=b->copies[f];
 if(!c)c=b->copies[f]=calloc(1,sizeof *c);
 if(!c)return NULL;
 if(!c->attempted){
    long long start=ts();
    specialize(p,f,b,c);
    note("CP04 clone p=%u f=%d dst=%u slots=%d frame=%d us=%lld\n",p,f,c->id,c->count,frame,ts()-start);
 }
 return c;
}
// Compile the observed common pairs at the first loading screen, before
// camera motion reveals new shop fronts or props. No draws or state changes.
static void warm_materials(void){
 static int done_warm;
 if(done_warm || !ready || frame<8 || frame>120 || zone>32)return;
 long long start=ts();
 int n=0,fail=0;
 for(U p=1;p<128;p++){
    Bundle *b=bank+p;
    if(!b->vs || !b->fs || !b->small)continue;
    int lit=strstr(b->vs,"normalmatrix")!=NULL;
    int cutout=strstr(b->fs,"discard")!=NULL;
    const unsigned char opaque[]={1,2,3,4,5,7,8,9,10,11,13,14,15,16,17,18,19,20,22,23,24,25,0};
    const unsigned char alpha[]={1,3,4,5,8,9,10,11,14,15,16,17,18,19,20,24,25,0};
    const unsigned char moving[]={6,8,11,21,0};
    const unsigned char *ids=lit?moving:cutout?alpha:opaque;
    for(;*ids;ids++){
        Copy *c=prepare_copy(p,*ids,b);
        n++;if(!c || !c->id)fail++;
    }
 }
 if(n){
    done_warm=1;
    note("CP04 warm frame=%d count=%d failed=%d us=%lld\n",frame,n,fail,ts()-start);
 }
}
static int upload_needed(Copy *c,int i,const void *value,size_t bytes){
    uint64_t bit=UINT64_C(1)<<i;
    if((c->valid&bit) && !memcmp(c->cache[i],value,bytes))return 0;
    memcpy(c->cache[i],value,bytes);c->valid|=bit;
    return 1;
}
static U restore_program,clone19;
_Static_assert(FAMILIES<32,"family sync bit width");
static unsigned split_draws,split_miss,split_generic;
static void split_begin(U p,F weight,int extend){
 // One cached fallback per original game program.
 Bundle *b=bank+p;
 int idx=weight<0?(int)-weight:0;
 if(!b->vs || !b->fs || idx>=sizeof route_id){split_miss++;return;}
 int f=split_off?FAMILIES:(extend?FAMILIES-1:route_id[idx]);
 // The primary program already owns the linked attributes, texture and uniforms.
 // Bypass both program switches only for the opaque, pre-painted world path.
 if(l9_on && l8_active && b->small && !split_off && !extend && weight== -114.f &&
    !programs[p].lit && programs[p].current==1 && programs[p].mean>=0){
    split_draws++;l9_direct++;return;
 }
 if((!f && b->small) || (split_off && !b->small)){split_draws++;return;}
retry:;
 Copy *c=prepare_copy(p,f,b);
 if(!c || !c->id){
    split_miss++;
    if(b->small && f!=FAMILIES){f=FAMILIES;goto retry;}
    return;
 }
 l9_private++;clone19=c->id;
 if(held19){skip19++;if(held19==clone19)skip19++;else qglUseProgram(clone19);}
 else qglUseProgram(clone19);
 held19=0;restore_program=p;
 U mask19=1u<<f;
 split_draws++;split_generic+=extend;
 // Keep the original ordered full walk for validation and cache-off paths.
 const int fast24=cache_ok && !bad19 && !check_k && trial19!=3;
 uint64_t todo24=c->all24;
 if(fast24){
    todo24&=~c->clean24;
    if(edge_bench)slots19+=__builtin_popcountll(c->clean24);
 }
 while(todo24){
    int i=__builtin_ctzll(todo24);todo24&=todo24-1;
    Slot s=c->map[i];F v[16];
    // cpClass and cpMean belong to this wrapper. Each private program
    // retains its own uniform values until track_link rebuilds the bundle.
    Program *src=programs+p;
    if(s.type==GL_FLOAT && s.src==src->role){
        if(!c->hasRole || c->lastRole!=src->current){
            qglUniform1f(s.dst,(F)src->current);
            c->lastRole=src->current;c->hasRole=1;
        }
        continue;
    }
    if(s.type==GL_FLOAT_VEC4 && s.src==src->mean){
        if(!c->hasMean || memcmp(&c->lastMean,&src->prev,sizeof(Mean))){
            const Mean *m=&src->prev;
            uniform4(s.dst,m->rgb[0],m->rgb[1],m->rgb[2],m->weight);
            c->lastMean=*m;c->hasMean=1;
        }
        continue;
    }
    Shadow *saved=cache_ok && (U)s.src<64?&shadow[p][s.src]:NULL;
    // A source slot has a single destination per family in this bundle.
    // Every application write clears all family bits, including array uploads.
    // Do not mark fallback reads or wrapper-owned uniforms as synchronized.
    if(!fast24 && opt19 && saved && saved->type==s.type && (saved->synced&mask19)){
        slots19++;
        if(trial19!=3)continue;
        int length=s.type==GL_FLOAT_MAT4?16:s.type==GL_FLOAT_MAT3?9:s.type==GL_FLOAT_VEC3?3:
                   s.type==GL_FLOAT_VEC2?2:s.type==GL_FLOAT || s.type==GL_INT?1:4;
        checked19++;
        if(!memcmp(c->cache[i],saved->f,length*sizeof(F)))continue;
        bad19++;stale24(p,s.src,saved->synced);saved->synced=0;
    }
    if(s.type==GL_INT || s.type==GL_BOOL || s.type==GL_SAMPLER_2D){
        I a;
        if(saved && saved->type==GL_INT && s.type!=GL_BOOL){
            a=saved->i;cache_hits++;
            if(check_k){I b;spGetUniformiv(p,s.src,&b);if(a!=b){cache_ok=0;cache_faults++;a=b;}}
        }else spGetUniformiv(p,s.src,&a);
        if(upload_needed(c,i,&a,sizeof a))qglUniform1i(s.dst,a);
        if((fast24 || opt19) && saved && saved->type==GL_INT &&
           (s.type==GL_INT || (s.type==GL_SAMPLER_2D && fast24)))synced24(c,i,saved,mask19);
        continue;
    }
    int n=s.type==GL_FLOAT_MAT4?16:s.type==GL_FLOAT_MAT3?9:s.type==GL_FLOAT_VEC3?3:
          s.type==GL_FLOAT_VEC2?2:s.type==GL_FLOAT?1:4;
    // Compare the shadow directly with this program's last submitted bytes.
    // The checked mode still reads back the actual driver values.
    if((fast24 || l8_active) && !check_k && saved && saved->type==s.type){
        if(fast24 || opt19)synced24(c,i,saved,mask19);
        l8_slots++;
        if(!upload_needed(c,i,saved->f,n*sizeof(F)))continue;
        memcpy(v,saved->f,n*sizeof(F));
    }else{
    if(saved && saved->type==s.type){
        memcpy(v,saved->f,n*sizeof(F));cache_hits++;
        if(check_k){
            F b[16];spGetUniformfv(p,s.src,b);
            if(memcmp(b,v,n*sizeof(F))){cache_ok=0;cache_faults++;memcpy(v,b,n*sizeof(F));}
        }
    }else {spGetUniformfv(p,s.src,v);l8_fallback++;}
    if(!upload_needed(c,i,v,n*sizeof(F)))continue;
    }
    switch(s.type){
    case GL_FLOAT:spUniform1fv(s.dst,1,v);break;
    case GL_FLOAT_VEC2:spUniform2fv(s.dst,1,v);break;
    case GL_FLOAT_VEC3:spUniform3fv(s.dst,1,v);break;
    case GL_FLOAT_VEC4:spUniform4fv(s.dst,1,v);break;
    case GL_FLOAT_MAT2:spUniformMatrix2fv(s.dst,1,GL_FALSE,v);break;
    case GL_FLOAT_MAT3:spUniformMatrix3fv(s.dst,1,GL_FALSE,v);break;
    case GL_FLOAT_MAT4:spUniformMatrix4fv(s.dst,1,GL_FALSE,v);break;
    }
 }
}
static void split_end(void){
 if(restore_program){
    if(opt19 && active && !fbo && !bad19)held19=clone19;
    else qglUseProgram(restore_program);
    restore_program=0;
 }
}
