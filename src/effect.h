#include <GLES2/gl2.h>
#define GL_DEPTH24_STENCIL8 0x88F0
#define GL_DEPTH_STENCIL_ATTACHMENT 0x821A
#define GL_DRAW_FRAMEBUFFER_BINDING 0x8CA6
#include "api.inc"
#include "pc_lookup.h"
static void (*invalidate)(U,I,const U*);
static U rt,texid,depth,post,palette;
static int mode=1,scale=16,active,done,error,ready,beginDraw,lastvp[4]={0,0,1024,768},lastsc[4]={0,0,1024,768};
static int ink_on=1;
// L8 is restricted to the L7 sky and its brief occlusions. No policy changes outside this process.
static int l9_on=1;
// Benchmark only: 1~ alternates old/new every 60 frames, 1: selects control.
static int opt13,trial13,start13;
static int trial19,start19,opt19;
static unsigned held19,skip19,checked19,bad19,slots19;
static void flush19(void);
static U role13,mean13,saved13,tex13,unit13,use13,state13,dropped13,bind13,app13;
static int valid13,texvalid13,unitvalid13;
static unsigned known13,enabled13;
static long long scene13,post13;

static U l9_direct,l9_private;
static int cache_ok;
static int l8_enabled=1,l8_active,l8_until;
static U l8_dup,l8_states,l8_slots,l8_fallback;
static long long l8_first;
static int scale_test,extra_on=1,extra_hits;
static int zone,lock_hd,unpaced,split_off,expand_on=1;
// Full output resolution for line art, even when the 3-D scene scales down.
// 1i is the opt-in M38 comparison. 1h keeps the old full-size stroke.
static int room_k=1,room_shadow,room_beam,check_k;
static int colour_j=1,sign_count,board_count;
static unsigned sign_key;
static int finish_on=1, school_night;
static int shared_on=1, school_on=1, night_lawn_on=1, scenery_on=1;
static int reduced_ink, original_line, eyes_on=1, shaft_on=1, sun_on=1, furniture_on=1;
static U ink_fb,ink_tex;
static int cel_on=1,fleet_on=1,street_on=1,pine_ref=0,truck_on=1,asphalt_on=1,traffic_paint=1;
static int courses_on=1, yard_on=1,core_on=1,halo_on=1,plant_on=1,inspect_tex=0;
static const char *vs="#version 300 es\nout highp vec2 uv;\nvoid main(){vec2 t=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));uv=t;gl_Position=vec4(t*2.-1.,0.,1.);}";
static U compile_shader(U type,const char *s){
 U z=qglCreateShader(type);qglShaderSource(z,1,&s,NULL);qglCompileShader(z);I ok=0;qglGetShaderiv(z,GL_COMPILE_STATUS,&ok);
 if(!ok){char msg[320]={0};qglGetShaderInfoLog(z,sizeof msg,NULL,msg);qglDeleteShader(z);note("compile failed %s\n",msg);return 0;}return z;
}

#ifdef PRIVATE_BUILD
#include "../psp/tone.h"
#else
// Build the small colour cube once. Compress highlights and simplify luma.
static void toneColorRGB(unsigned char *c){
    float y=(.299f*c[0]+.587f*c[1]+.114f*c[2])/255.f;
    float shade=.65f*y+.35f*roundf(y*7.f)/7.f;
    for(int i=0;i<3;i++){
        float x=(shade-.5f)*1.12f+.5f+1.24f*(c[i]/255.f-y);
        x-=.16f*fmaxf(0.f,x-.76f);
        c[i]=(unsigned char)(fminf(255.f,fmaxf(0.f,255.f*x))+.5f);
    }
}
#endif
static U atlas,atlas_fb;
static int atlas_valid;
// A/B only in the private RAM session. Newly linked uniforms start at zero.
static int l10_original, l10_last[3];
static I l10_loc[3]={-1,-1,-1};
// Assign only after successful link, including hot reloads with recycled GL names.
static struct {I actorMap,useActor,palette,variant,scene,size;} post_loc;
static int load_post(void){
    char source[16384];
    FILE *input=fopen(LAB "post.frag","r");
    if(!input)return 0;
    size_t len=fread(source,1,sizeof(source)-1,input);
    int ok=feof(input) && !ferror(input);
    fclose(input);
    if(!ok || !len)return 0;
    source[len]=0;
    U vertex=compile_shader(GL_VERTEX_SHADER,vs);
    U frag=compile_shader(GL_FRAGMENT_SHADER,source);
    if(!vertex || !frag){
        if(vertex)qglDeleteShader(vertex);
        if(frag)qglDeleteShader(frag);
        return 0;
    }
    U program=qglCreateProgram();
    qglAttachShader(program,vertex);
    qglAttachShader(program,frag);
    qglLinkProgram(program);
    qglDeleteShader(vertex);
    qglDeleteShader(frag);
    qglGetProgramiv(program,GL_LINK_STATUS,&ok);
    void (*release)(U)=gp("glDeleteProgram");
    if(!ok){
        if(release)release(program);
        note("link failed\n");
        return 0;
    }
    if(post && release)release(post);
    post=program;
    l10_loc[0]=qglGetUniformLocation(post,"l10Original");l10_last[0]=0;
    post_loc.actorMap=qglGetUniformLocation(program,"actorMap");
    post_loc.useActor=qglGetUniformLocation(program,"useActor");
    post_loc.palette=qglGetUniformLocation(program,"palette");
    post_loc.variant=qglGetUniformLocation(program,"variant");
    post_loc.scene=qglGetUniformLocation(program,"scene");
    post_loc.size=qglGetUniformLocation(program,"size");

    atlas_valid=0;
    note("loaded post %u\n",post);
    return 1;
}
static void create_palette(void){
    static unsigned char lookup[32][32][32][4];
#ifdef PRIVATE_BUILD
    toneSetSat(156);
    toneSetContrast(150);
    toneToonTex(45);
    toneSetToon(1);
    toneToonPrep();
#endif
    for(int g=0;g<32;g++)for(int b=0;b<32;b++)for(int r=0;r<32;r++){
        unsigned char *c=lookup[g][b][r];
        c[0]=(r*255+15)/31;
        c[1]=(g*255+15)/31;
        c[2]=(b*255+15)/31;
        c[3]=255;
        toneColorRGB(c);
    }
    qglGenTextures(1,&palette);
    qglBindTexture(GL_TEXTURE_2D,palette);
    qglTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1024,32,0,GL_RGBA,GL_UNSIGNED_BYTE,lookup);
    qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}

#include "tufts.h"
#include "play.h"
#include "edge_l4.h"
#include "world_l11.h"
static int setup(void){
 if(ready)return 1;
 if(error||!gp||!view||!bindfb)return 0;
 error=1;
 if(!api_load())return 0;
 invalidate=gp("glInvalidateFramebuffer");
 I max=0;qglGetIntegerv(GL_MAX_TEXTURE_SIZE,&max);if(max<1024)return 0;
 I oldtex,oldrb;qglGetIntegerv(GL_TEXTURE_BINDING_2D,&oldtex);qglGetIntegerv(GL_RENDERBUFFER_BINDING,&oldrb);
 qglGenTextures(1,&texid);qglBindTexture(GL_TEXTURE_2D,texid);
 qglTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1024,768,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 qglBindTexture(GL_TEXTURE_2D,oldtex);
 qglGenRenderbuffers(1,&depth);qglBindRenderbuffer(GL_RENDERBUFFER,depth);
 qglRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,1024,768);qglBindRenderbuffer(GL_RENDERBUFFER,oldrb);
 qglGenFramebuffers(1,&rt);bindfb(GL_FRAMEBUFFER,rt);
 qglFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texid,0);
 qglFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,depth);
 U st=qglCheckFramebufferStatus(GL_FRAMEBUFFER);bindfb(GL_FRAMEBUFFER,0);
 note("FBO %u status=%x\n",rt,st);
 if(st!=GL_FRAMEBUFFER_COMPLETE)return 0;
 if(!load_post())return 0;

 create_palette();
 actor_create();
 create_play();create_edge();world_init();
 if(play)l10_loc[1]=qglGetUniformLocation(play,"l10Original");
 if(edge_program)l10_loc[2]=qglGetUniformLocation(edge_program,"l10Original");
 note("L10 colour uniforms=%d,%d,%d sat=6 shoulder=4\n",l10_loc[0],l10_loc[1],l10_loc[2]);
 make_tufts();
 qglBindTexture(GL_TEXTURE_2D,oldtex);
 ready=1;error=0;note("post ready\n");return 1;
}
static void (*sc)(I,I,I,I);
static int sx(int x){return active?(x*scale+8)/16:x;}
static void clip(I x,I y,I w,I h){
 lastsc[0]=x;lastsc[1]=y;lastsc[2]=w;lastsc[3]=h;sc(sx(x),sx(y),sx(w),sx(h));
}
static void coords(void){
 view(sx(lastvp[0]),sx(lastvp[1]),sx(lastvp[2]),sx(lastvp[3]));
 if(sc)sc(sx(lastsc[0]),sx(lastsc[1]),sx(lastsc[2]),sx(lastsc[3]));
}
// Called with blend/depth/stencil/scissor/cull disabled, color writes enabled,
// the original tone table on unit 1 and the scene texture on unit 0.
static void build_atlas(void){
    if(atlas_valid)return;
    if(!atlas){
        qglGenTextures(1,&atlas);
        qglBindTexture(GL_TEXTURE_2D,atlas);
        qglTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,512,512,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        qglBindTexture(GL_TEXTURE_2D,palette);
        qglGenFramebuffers(1,&atlas_fb);
    }
    if(!atlas || !atlas_fb){atlas_valid=-1;return;}
    bindfb(GL_FRAMEBUFFER,atlas_fb);
    qglFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,atlas,0);
    if(qglCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE){
        view(0,0,512,512);
        qglUniform1i(post_loc.variant,5);
        qglDrawArrays(GL_TRIANGLES,0,3);
        world_upload();atlas_valid=1;
    }else atlas_valid=-1;
    bindfb(GL_FRAMEBUFFER,0);
    view(0,0,1024,768);
    note("atlas ready=%d program=%u frame=%d\n",atlas_valid,post,frame);
}
// Do colour grading and contours at the current scene resolution under
// load. The final sample uses the original scene-only copy path. The HUD
// is submitted later, directly into the unscaled back buffer.
static int ink_ready;
static int ink_target(void){
    if(ink_ready)return ink_ready>0;
    ink_ready=-1;
    qglGenFramebuffers(1,&ink_fb);
    qglGenTextures(1,&ink_tex);
    if(!ink_fb || !ink_tex)return 0;
    qglBindTexture(GL_TEXTURE_2D,ink_tex);
    qglTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1024,768,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    bindfb(GL_FRAMEBUFFER,ink_fb);
    qglFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ink_tex,0);
    if(qglCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE)ink_ready=1;
    bindfb(GL_FRAMEBUFFER,0);
    qglBindTexture(GL_TEXTURE_2D,texid);
    note("ink target=%d frame=%d\n",ink_ready,frame);
    return ink_ready>0;
}
static void resolve(void){
 if(!active)return;
 flush19();
 if(edge_bench)scene13=ts();
 active=0;done=1;zone=draws-beginDraw;
 U discard[]={GL_DEPTH_ATTACHMENT,GL_STENCIL_ATTACHMENT};
 if(invalidate)invalidate(GL_FRAMEBUFFER,2,discard);
 bindfb(GL_FRAMEBUFFER,0);
 I oldprog,unit,texture;GLboolean mask[4];
 qglGetIntegerv(GL_CURRENT_PROGRAM,&oldprog);qglGetIntegerv(GL_ACTIVE_TEXTURE,&unit);
 qglActiveTexture(GL_TEXTURE0);qglGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
 qglGetBooleanv(GL_COLOR_WRITEMASK,mask);qglColorMask(1,1,1,1);
 U states[]={GL_BLEND,GL_DEPTH_TEST,GL_CULL_FACE,GL_STENCIL_TEST,GL_SCISSOR_TEST};
 int enabled[5];for(int i=0;i<5;i++){enabled[i]=qglIsEnabled(states[i]);if(enabled[i])qglDisable(states[i]);}
 view(0,0,1024,768);
 int variant=zone>32 && !inspect_tex ? mode : 0;
 int quick=usePlay && play && variant==1 && atlas_valid==1 && actor_on && actor_tex && !original_line && !reduced_ink;
 // Full opaque triangle replaces every colour pixel before the HUD.
 // Do not request a reload of the previous window contents on a tile GPU.
 if(opt13 && quick && invalidate && !fbo){
    U color=0x1800; // GL_COLOR, default framebuffer
    invalidate(GL_FRAMEBUFFER,1,&color);dropped13++;
 }
 int do_edge=choose_edge(quick);
 using11=quick && world_active();
 WorldProgram *world=do_edge?&cube_edge:&cube_play;
 U p=using11?world->id:do_edge?edge_program:(quick?play:post);
 qglUseProgram(p);
 if(edge_bench && !using11){
    int idx=do_edge?2:quick?1:0;
    if(l10_last[idx]!=l10_original && l10_loc[idx]>=0){
        qglUniform1i(l10_loc[idx],l10_original);
        l10_last[idx]=l10_original;
        note("L10 colour frame=%d program=%d original=%d\n",frame,idx,l10_original);
    }
 }
 I old_actor;
 qglActiveTexture(GL_TEXTURE2);
 qglGetIntegerv(CP_VOLUME_BINDING,&old_actor);
 qglBindTexture(CP_VOLUME,actor_tex);
 if(!quick){qglUniform1i(post_loc.actorMap,2);
 qglUniform1i(post_loc.useActor,actor_on && actor_tex);}
 qglActiveTexture(GL_TEXTURE0);
 qglBindTexture(GL_TEXTURE_2D,texid);
 I old_palette,old_world=0;
 qglActiveTexture(GL_TEXTURE1);
 qglGetIntegerv(GL_TEXTURE_BINDING_2D,&old_palette);
 qglBindTexture(GL_TEXTURE_2D,palette);
 if(!quick)qglUniform1i(post_loc.palette,1);
 if(variant==1 || variant==2){
    build_atlas();
    if(using11){
       qglGetIntegerv(CP_VOLUME_BINDING,&old_world);
       qglBindTexture(CP_VOLUME,cube_tex);
    }else if(atlas_valid==1)qglBindTexture(GL_TEXTURE_2D,atlas);
    else variant=4;
 }
 int reduced=variant==1 && reduced_ink && scale<=12;
 if(reduced){
    qglActiveTexture(GL_TEXTURE0);
    reduced=ink_target();
    if(!reduced)qglActiveTexture(GL_TEXTURE1);
    if(reduced){
        bindfb(GL_FRAMEBUFFER,ink_fb);
        if(invalidate){U attachment=GL_COLOR_ATTACHMENT0;invalidate(GL_FRAMEBUFFER,1,&attachment);}
        view(0,0,scale*64,scale*48);
        variant=6;
    }
 }
 if(variant==1 && original_line)variant=8;
 if(frame%180==0 && zone>32)note("resolve f%d scale=%d ink=%d zone=%d quick=%d\n",frame,scale,reduced,zone,quick);
 if(using11){
    qglUniform1f(world->size,scale*.0625f);
    if(do_edge)qglUniform1f(world->amount,edge_strength);
 }else if(do_edge){qglUniform1f(edge_size,scale*.0625f);qglUniform1f(edge_level,edge_strength);}
 else if(quick)qglUniform1f(playSize,scale*.0625f);else{
 qglUniform1i(post_loc.variant,variant);
 qglUniform1i(post_loc.scene,0);qglUniform1f(post_loc.size,scale*.0625f);}
 qglDrawArrays(GL_TRIANGLES,0,3);
 if(reduced){
    bindfb(GL_FRAMEBUFFER,0);
    view(0,0,1024,768);
    qglBindTexture(GL_TEXTURE_2D,ink_tex);
    qglUniform1i(post_loc.variant,7);
    qglDrawArrays(GL_TRIANGLES,0,3);
    qglActiveTexture(GL_TEXTURE1);
 }
 if(using11)qglBindTexture(CP_VOLUME,old_world);
 qglBindTexture(GL_TEXTURE_2D,old_palette);
 qglActiveTexture(GL_TEXTURE2);qglBindTexture(CP_VOLUME,old_actor);qglActiveTexture(GL_TEXTURE0);
 qglBindTexture(GL_TEXTURE_2D,texture);qglActiveTexture(unit);qglUseProgram(oldprog);
 qglColorMask(mask[0],mask[1],mask[2],mask[3]);
 for(int i=0;i<5;i++)if(enabled[i])qglEnable(states[i]);
 coords();
 if(edge_bench)post13=ts();
}
static void before_clear(U m){
 if((m&GL_COLOR_BUFFER_BIT)&&!active&&!done&&!fbo&&mode&&setup()){
  active=1;beginDraw=draws;bindfb(GL_FRAMEBUFFER,rt);coords();
 }else if(active&&(m&GL_DEPTH_BUFFER_BIT)&&draws-beginDraw>32&&!(m&GL_COLOR_BUFFER_BIT))resolve();
}
#include <errno.h>
#include "pacing.h"
static void tick(long long delta,long long swap_us){
    if((mode==1 || mode==4) && done && zone>32){
        int next=lock_hd?16:adjust(&budget,scale,delta,swap_us,night_harbour);
        static Recovery recovery;
        int restored=recover_school(&recovery,scale,next,school_night&&!lock_hd&&!scale_test,draws,delta,swap_us);
        if(restored!=next){next=restored;budget=(Controller){0};}
        if(scale_test)next=scale_test==4?MIN_SCALE:scale_test==1?14:scale_test==2?(frame%2?16:14):((frame/30)%2?16:14);
        if(!scale_test && next!=scale)note("DRS frame=%d %d->%d zone=%d\n",frame,scale,next,zone);
        scale=legal_scale(next);
    }else{
        budget=(Controller){0};
        scale=(mode==0 || mode==1 || mode==4)?MAX_SCALE:MIN_SCALE;
    }
    if(school_night)l8_until=frame+60;
    static int coast_until;
    if(night_harbour==2 && mode==1 && done && zone>32 && vp>=12)coast_until=frame+60;
    int coast=frame<coast_until && mode==1 && done && zone>32 && vp>=12 && !inspect_tex &&
              !split_off && !scale_test && !lock_hd && night_harbour!=1 && cache_ok;
    int next_cache=l8_enabled && (frame<l8_until || coast);
    if(edge_bench && l8_active!=next_cache)note("L15 frame=%d coast=%d cache=%d sky=%d\n",frame,coast,next_cache,night_harbour);
    l8_active=next_cache;
    int phase13=((frame+1-start13)/60)%4;
    opt13=l8_active && !check_k && !split_off && (!trial13 || (trial13==1 && (phase13==1 || phase13==2)));
    // L7 only. ? is ABBA, < control, > driver consistency check, all RAM only.
    int phase19=((frame+1-start19)/90)%4;
    opt19=opt13 && frame<l8_until && mode==1 && cache_ok && !bad19 &&
        (!trial19 || trial19==3 || (trial19==1 && (phase19==1 || phase19==2)));
    school_night=0;
    previous_harbour=night_harbour;
    night_harbour=0;
    done=zone=0;
}
