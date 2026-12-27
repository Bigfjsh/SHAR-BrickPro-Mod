// Mark opaque lit objects in the private scene alpha channel, before the HUD.
// Preserve the alpha used by the game's blend and discard operations.
static unsigned mesh_hits,art_hits,moon_hits,roof_hits;
static unsigned switch_parts,night_lawns,scenery_hits;
static int pickup_painted,van_painted;
static int marked_draws,light_layers,cel_draws;

static void shader(U,I,const char*const*,const I*);
static void (*compile_game)(U);
static char original_sources[16][4096];
static void compile_material(U id){
    compile_game(id);
    if(id>=16 || !original_sources[id][0])return;
    void (*check)(U,U,I*)=gp("glGetShaderiv");
    I ok=0;
    if(!check){original_sources[id][0]=0;return;}
    check(id,GL_COMPILE_STATUS,&ok);
    if(!ok){
        note("material rejected %u, reverting to original\n",id);
        const char *original=original_sources[id];
        shader(id,1,&original,NULL);
        compile_game(id);
    }
    original_sources[id][0]=0;
}
static void source(U id,I n,const char*const*s,const I*len){
    if(n!=1 || !s || !s[0]){shader(id,n,s,len);return;}
    size_t size=len && len[0]>=0?(size_t)len[0]:strlen(s[0]);
    const char *pattern="varying vec4 cpri;";
    const char *mainfn="void main()";
    const char *mainpos=memmem(s[0],size,mainfn,strlen(mainfn));
    // The hedge atlas is projected down the side of long, thin triangles.
    // Use the static mesh position instead for short, undistorted ink strokes.
    const char fixedSig[]="csec = vec4(0.0, 0.0, 0.0, 0.0);";
    if(mainpos && id<16 && size<sizeof(original_sources[0]) &&
       memmem(s[0],size,fixedSig,sizeof(fixedSig)-1)){
        const char *header="\nuniform mediump vec4 cpMean;\nvoid staticMain()";
        const char *wrap="\nvoid main(){staticMain();"
            // The room shader consumes small offsets, avoiding half-float
            // precision loss at world X=502. The original mesh stays put.
            " if(cpMean.a== -97.)csec.xyz=position.xyz-vec3(501.88,-18.05,-394.6662);"
            " if(cpMean.a==0. && cpMean.r< -3.){"
            "  if(cpMean.r== -6. && position.x>500.7 && position.x<503.1 &&"
            "    position.y> -19.6 && position.y< -16.8 && position.z< -395. && position.z> -396.6)"
            "   gl_Position=vec4(2.,2.,2.,1.);"
            "  if(cpMean.r== -5.){"
            "   if(abs(position.z+394.679)<.009 && position.x>499. && position.x<500.94"
            "       && position.y> -18.7 && position.y< -17.4)cpri.a=0.;"
            "  }"
            " }"
            " if(cpMean.a<=-100. && cpMean.a>=-111.){"
            "  float n=mod(-cpMean.a,4.);"
            "  if(all(lessThanEqual(abs(position.xyz),vec3(.174,.267,.166)))"
            "   &&(n>.5||distance(tc,vec2(1.28735,.65311))<.003))csec.a=1.+n;"
            " }"
            // L11. The wreck tank shares the character swatch with Lard Lad.
            // Only its disconnected barrel vertices carry world height.
            " if(cpMean.a<=-116. && cpMean.a>=-119. && position.x>165. && position.x<184. &&"
            "    position.z< -376. && position.z> -388. && position.y>1.8 && position.y<6.4 && tc.x<.60)"
            "    csec.a=position.y+2.;"
            // Only M36 daylight roads replace the unused static secondary RGB.
            // Their RGB is fully overwritten below. Keep tc for paint coverage.
            " if(cpMean.a== -8. && cpMean.r<0.)csec.xy=mat2(.185,.067,-.067,.185)*position.xz;"
            " if(cpMean.r>0.){"
            " if(cpMean.a== -11.)tc=vec2(dot(position.xz,vec2(.161,.143)),-position.y*.1715)*cpMean.r;"
            " if(cpMean.a== -19.)tc=mat2(.123,.041,-.046,.137)*position.xz*cpMean.r;}}\n";
        const char *rest=mainpos+strlen(mainfn);
        const char *pieces[]={s[0],header,rest,wrap};
        I lens[]={(I)(mainpos-s[0]),-1,(I)(s[0]+size-rest),-1};
        memcpy(original_sources[id],s[0],size);
        original_sources[id][size]=0;
        shader(id,4,pieces,lens);
        note("garden vertex %u\n",id);
        return;
    }
    const char litSig[]="csec = vec4(spec, 0.0);";
    if(mainpos && id<16 && size<sizeof(original_sources[0]) &&
       memmem(s[0],size,litSig,sizeof(litSig)-1)){
        const char *header="\nuniform mediump float cpClass;\nvoid litMain()";
        const char *wrap=
            "\nvoid main(){if(cpClass>1.5 || cpClass< -0.5){"
            " vec4 v=modelview*vec4(position,1.0);"
            " vec3 n=normalize(mat3(normalmatrix)*normal);"
            " float shade=abs(cpClass)>2.5?.95:.86+.09*smoothstep(-.35,-.18,n.y);"
            " vec3 base=max(max(dcm.rgb,acm.rgb),ecm.rgb);"
            " tc=texcoord;cpri=color*vec4(base*shade,dcm.a);"
            // Use the unused specular alpha as a varying. Base shading ignores it.
            " float light=dot(n,vec3(.72,.59,.365));"
            " csec=vec4(0.,0.,0.,abs(cpClass)>2.5?light:0.);gl_Position=projection*v;"
            "}else litMain();}\n";
        const char *rest=mainpos+strlen(mainfn);
        const char *pieces[]={s[0],header,rest,wrap};
        I lens[]={(I)(mainpos-s[0]),-1,(I)(s[0]+size-rest),-1};
        memcpy(original_sources[id],s[0],size);
        original_sources[id][size]=0;
        shader(id,4,pieces,lens);
        note("flat vertex %u\n",id);
        return;
    }
    if(!mainpos || !memmem(s[0],size,pattern,strlen(pattern)) || !memmem(s[0],size,"gl_FragColor",12)){
        shader(id,n,s,len);
        return;
    }
    // Original csec.a is always zero. Mask the carrier out in baseMain
    // before any alpha test. Keep the RGB specular term unchanged.
    const char *prefix="\nuniform float cpClass;uniform vec4 cpMean;\nvoid baseMain()";
    const char *tail="\nvoid main(){baseMain();if(cpClass== -4.){float mask=smoothstep(.785,.822,cpri.r);gl_FragColor.rgb=vec3(.718,.73,.795)+mask*vec3(.282,.27,.205);return;}if(abs(cpClass)>2.5)gl_FragColor.rgb*=.785+.215*smoothstep(-.19,-.055,csec.a);gl_FragColor.rgb=mix(gl_FragColor.rgb,cpMean.rgb*cpri.rgb,cpMean.a);if(cpClass>0.5){gl_FragColor.a=(cpClass>1.5)?0.0:1.0;}}\n";
    if(memmem(s[0],size,"uniform sampler2D tex;",22))tail=style_tail;
    if(tail==style_tail)prefix="\nuniform float cpClass;uniform vec4 cpMean;vec4 cpSample;\nvoid baseMain()";
    const char *center=mainpos+strlen(mainfn);
    const char *end=s[0]+size;
    const char *parts[]={s[0],prefix,center,tail};
    I lengths[]={(I)(mainpos-s[0]),-1,(I)(end-center),-1};
    // Only rewrite the two known texture shader bodies. Preserve original
    // blend/discard and mask the secondary alpha before comparison.
    const char *texel="texture2D(tex, tc)";
    const char *fetch=tail==style_tail?memmem(center,end-center,texel,strlen(texel)):NULL;
    if(tail==style_tail && !fetch){shader(id,n,s,len);return;}
    char combined[32768];
    // Native GLSL ES 1.00. Fall back to the ambient band without derivatives.
    const char *extensions=tail==style_tail ?
        "#ifdef GL_OES_standard_derivatives\n#extension GL_OES_standard_derivatives : enable\n#endif\n":"";
    size_t used=strlen(extensions);
    memcpy(combined,extensions,used);
    for(int i=0;i<4;i++){
        size_t count=lengths[i]<0?strlen(parts[i]):(size_t)lengths[i];
        if(count>=sizeof(combined)-used){shader(id,n,s,len);return;}
        memcpy(combined+used,parts[i],count);
        used+=count;
    }
    combined[used]=0;
    if(fetch){
        char *where=strstr(combined,texel);
        if(!where){shader(id,n,s,len);return;}
        memset(where,' ',strlen(texel));
        memcpy(where,"cpSample",8);
    }
    char *secondary=strstr(combined,"+ csec;");
    if(!secondary){shader(id,n,s,len);return;}
    const char opaque[]="+ vec4(csec.rgb,0.);";
    size_t extra=sizeof(opaque)-1-7;
    if(used+extra>=sizeof(combined)){shader(id,n,s,len);return;}
    memmove(secondary+7+extra,secondary+7,used-(secondary-combined)-7+1);
    memcpy(secondary,opaque,sizeof(opaque)-1);
    const char *result=combined;
    if(id>=16 || size>=sizeof(original_sources[0])){shader(id,n,s,len);return;}
    memcpy(original_sources[id],s[0],size);
    original_sources[id][size]=0;
    shader(id,1,&result,NULL);
    note("material fragment %u\n",id);
}
typedef struct { int ready,lit,role,current,mean,actualRole; Mean prev,actualMean; } Program;
static Program programs[128];
#include "specialize.h"
static void (*blend_separate)(U,U,U,U);
static I src_rgb,dst_rgb,src_a,dst_a;
// Invalidate partial state on calls made by the engine. The overlay restores
// the original blend state using real GL entry points before leaving a draw.
static void (*real_enable)(U),(*real_disable)(U),(*real_depthmask)(GLboolean);
static void (*real_blend)(U,U),(*real_separate)(U,U,U,U);
static int restore_blend, known_depth, known_blend, known_factors;
static int blended;
static GLboolean writesDepth;
// Only the states restored by resolve(). Forget them every frame.
static int skip13(U cap,int on){
 if(!opt13)return 0;
 unsigned bit=cap==GL_CULL_FACE?1u:cap==GL_DEPTH_TEST?2u:cap==GL_SCISSOR_TEST?4u:cap==GL_STENCIL_TEST?8u:0u;
 if(!bit)return 0;
 if((known13&bit) && !!(enabled13&bit)==on){state13++;return 1;}
 known13|=bit;
 if(on)enabled13|=bit;else enabled13&=~bit;
 return 0;
}
static void enable_state(U cap){
    if(skip13(cap,1))return;
    if(l8_active && cap==GL_BLEND && known_blend && blended){l8_states++;return;}
    real_enable(cap);
    if(cap==GL_BLEND){known_blend=1;blended=1;}
}
static void disable_state(U cap){
    if(skip13(cap,0))return;
    if(l8_active && cap==GL_BLEND && known_blend && !blended){l8_states++;return;}
    real_disable(cap);
    if(cap==GL_BLEND){known_blend=1;blended=0;}
}
static void mask_depth(GLboolean value){
    if(l8_active && known_depth && value==writesDepth){l8_states++;return;}
    real_depthmask(value);
    writesDepth=value;known_depth=1;
}
static void factors(U a,U b,U c,U d){
    src_rgb=a;dst_rgb=b;src_a=c;dst_a=d;known_factors=1;
}
static void set_blend(U a,U b){if(l8_active && known_factors && a==src_rgb && b==dst_rgb && a==src_a && b==dst_a){l8_states++;return;}real_blend(a,b);factors(a,b,a,b);}
static void set_separate(U a,U b,U c,U d){if(l8_active && known_factors && a==src_rgb && b==dst_rgb && c==src_a && d==dst_a){l8_states++;return;}real_separate(a,b,c,d);factors(a,b,c,d);}
static void invalidate_state(void){known_blend=known_factors=known_depth=0;}
// Preserve the real coverage of blended eyeballs. Store the eye marker
// only in destination alpha, never in GL_SRC_ALPHA used for visible RGB.
static void (*constant_colour)(F,F,F,F);
static void (*read_float)(U,F*);
static int restore_colour;
static F prior_colour[4];
static int tag_eye(void){
    if(!constant_colour)constant_colour=gp("glBlendColor");
    if(!read_float)read_float=gp("glGetFloatv");
    if(!constant_colour || !read_float)return 0;
    read_float(GL_BLEND_COLOR,prior_colour);
    constant_colour(0.f,0.f,0.f,.125f);
    blend_separate(src_rgb,dst_rgb,GL_CONSTANT_ALPHA,GL_ZERO);
    restore_colour=1;
    return 1;
}
static Mean wall12(U key){
    switch(key){
#include "../tables/pier12.inc"
    default:return (Mean){0};
    }
}
static int unblend12;
static void end_material(void){
    if(unblend12){real_enable(GL_BLEND);unblend12=0;}
    split_end();
    if(restore_colour){
        constant_colour(prior_colour[0],prior_colour[1],prior_colour[2],prior_colour[3]);
        restore_colour=0;
    }
    if(restore_tuft){qglBindTexture(GL_TEXTURE_2D,currentTex);restore_tuft=0;}
    if(restore_blend){
        blend_separate(src_rgb,dst_rgb,src_a,dst_a);
        restore_blend=0;
    }
}
// Sparse per-frame counts. A material match alone is not an emitter identity.
static U counts14[64],calls14[64],first14[64];
static uint64_t active14;
static int tinted,feet,underbody;
static void material(int count){
    if(!ready || (unsigned)prog>=128 || !prog || !getloc)return;
    Program *p=&programs[prog];
    if(!p->ready){
        p->role=getloc(prog,"cpClass");
        p->current=p->actualRole=-2;
        if(!uniform4)uniform4=gp("glUniform4f");
        p->mean=getloc(prog,"tex")>=0?getloc(prog,"cpMean"):-1;
        p->lit=getloc(prog,"normalmatrix")>=0;

        p->ready=1;
        note("program %d lit=%d role=%d\n",prog,p->lit,p->role);
    }
    if(p->role<0)return;
    int role=0;

    if(active && !fbo && pc[prog]==1){
        if(!known_depth){
            qglGetBooleanv(GL_DEPTH_WRITEMASK,&writesDepth);
            known_depth=real_depthmask!=NULL;
        }
        if(!known_blend){
            blended=qglIsEnabled(GL_BLEND);
            known_blend=real_enable && real_disable;
        }
        if(blended && !known_factors){
            qglGetIntegerv(GL_BLEND_SRC_RGB,&src_rgb);
            qglGetIntegerv(GL_BLEND_DST_RGB,&dst_rgb);
            qglGetIntegerv(GL_BLEND_SRC_ALPHA,&src_a);
            qglGetIntegerv(GL_BLEND_DST_ALPHA,&dst_a);
            known_factors=real_blend!=NULL;
        }
        if(trace && draws<12)note("mat p%d blend %d %x %x depth %d\n",prog,blended,src_rgb,dst_rgb,writesDepth);
        // One bounded sample of the actual additive textures, for diagnosis.
        static unsigned seen_light[40];
        static int samples;
        if(frame<1500 && blended && dst_rgb==GL_ONE && currentTex && currentTex<8192 && samples<40){
            unsigned key=rgbkeys[currentTex];
            int i=0;
            while(i<samples && seen_light[i]!=key)i++;
            if(i==samples){
                seen_light[samples++]=key;
                note("sky-pass f%d draw=%d n=%d unit=%x tex=%u key=%08x kind=%d prog=%d src=%x depth=%d mean=%d\n",frame,draws,count,activeUnit,currentTex,key,kind[currentTex],prog,src_rgb,writesDepth,p->mean);
            }
        }
        // Alpha in our private framebuffer labels the surface underneath.
        // Additive billboards can have opaque alpha even in their black border.
        // Keep their RGB operation exact, but never ink a transparent quad.
        int overlay=blended && (dst_rgb==GL_ONE ||
                    (!writesDepth && (src_rgb!=GL_ONE || dst_rgb!=GL_ZERO)));
        if(halo_on && overlay){
            if(!blend_separate)blend_separate=gp("glBlendFuncSeparate");
            if(blend_separate){
                blend_separate(src_rgb,dst_rgb,GL_ZERO,GL_ONE);
                restore_blend=1;
                light_layers++;
                // In the test capture the 144-index foot discs and the paired
                // 26/36 car strips multiply the ground, with white outer edges.
                // Restrict quantisation to untextured, unlit, non-depth draws.
                if(fleet_on && cel_on && !p->lit && p->mean<0 && !writesDepth &&
                   src_rgb==GL_DST_COLOR && dst_rgb==GL_ZERO &&
                   (count==144 || count==26 || count==36)){
                    role=-4;
                    if(count==144)feet++;else underbody++;
                }
            }
        }else if(writesDepth || (blended && src_rgb==GL_ONE && dst_rgb==GL_ZERO)){
        role=p->lit?2:1;
        if(blended && p->lit && (src_rgb!=GL_ONE || dst_rgb!=GL_ZERO)){
            if(!blend_separate)blend_separate=gp("glBlendFuncSeparate");
            role=0;
            if(blend_separate){
                // Blended materials need texture alpha. Preserve it and suppress specular only.
                role=-1;
                blend_separate(src_rgb,dst_rgb,GL_ZERO,GL_ZERO);
                restore_blend=1;
            }
        }else if(blended && (src_rgb!=GL_ONE || dst_rgb!=GL_ZERO)){
            role=0;
        }
        if(p->lit)marked_draws++;
        }
    }
    if(edge_bench && active && !fbo && pc[prog]==1 && blended && currentTex<8192 && activeUnit==GL_TEXTURE0){
        U id=fx14[currentTex];
        if(id){
            if(!calls14[id])first14[id]=(writesDepth?1u:0u)|(p->lit?2u:0u)|(src_rgb==GL_SRC_ALPHA?4u:0u)|(dst_rgb==GL_ONE_MINUS_SRC_ALPHA?8u:0u);
            counts14[id]+=count;calls14[id]++;active14|=UINT64_C(1)<<id;
        }
    }
    if(p->mean>=0 && uniform4){
        Mean m=(role==1 && currentTex<8192)?colours[currentTex]:(Mean){0};
        if(m.weight>0){
            uses++;
            if(courses_on && patterns[currentTex]){
                if(patterns[currentTex]==1){
                    // Restore joints without bringing back full surface noise.
                    m.weight=.21f;
                    course_draws++;
                }else m.weight=.10f; // multicolour signs
            }
        }
        unsigned tag=(currentTex<8192)?tags12[currentTex]:0;
        if(tag>=25){
            // Only the lit opaque hearse. Keep the windshield, shared colour strips,
            // damage lights, shadows, transparency and cutscene passes untouched.
            if(!active||fbo||pc[prog]!=1||!p->lit||activeUnit!=GL_TEXTURE0||inspect_tex||
               split_off||role!=2||blended||!writesDepth||!cel_on||!fleet_on||!crash11)tag=0;
        }else if(tag){
            if(!crash11||!active||fbo||pc[prog]!=1||p->lit||activeUnit!=GL_TEXTURE0||inspect_tex||split_off)tag=0;
            if((tag==3&&count!=231)||(tag==4&&count!=4)||(tag==5&&count!=198))tag=0;
            if(((tag>=6&&tag<=8)||tag>=11)&&role!=1)tag=0;
            if(tag && role!=1 && !(blended&&src_rgb==GL_SRC_ALPHA&&dst_rgb==GL_ONE_MINUS_SRC_ALPHA))tag=0;
            // Do not repaint lamp quads, background cutouts or general concrete.
            if((tag==21&&count!=114)||(tag==24&&count!=392))tag=0;
            if(tag==9||tag==10){
               int phase=((frame-fx_start12)/60)%4;
               if(!edge_bench||!blended||writesDepth||!real_enable||!real_disable||role!=0)tag=0;
               else{
                   fx12[tag-9]+=count;
                   if(!fx_mode12 || (fx_mode12==2 && (phase==0||phase==3)))tag=0;
               }
            }
        }
        // L18. Only the verified static primitives. Keep the glow, beam, window glass
        // and shadow draws on their original shader and original blend operation.
        unsigned obj=currentTex<8192?fabric18[currentTex]:0;
        int fence=obj>=27 && obj<=29;
        if(obj && active && !fbo && pc[prog]==1 && !p->lit && !inspect_tex && !split_off &&
           cel_on && courses_on && activeUnit==GL_TEXTURE0 && allowed18(obj,count) &&
           ((role==1 && !blended && writesDepth) ||
            (fence && role==0 && blended && src_rgb==GL_SRC_ALPHA && dst_rgb==GL_ONE_MINUS_SRC_ALPHA))){
            m=(Mean){{(float)obj,0.f,0.f},fence?-129.f:obj<=8?-127.f:-128.f};
            static U noted18;
            if(!(noted18&(1u<<obj))){
                noted18|=1u<<obj;
                note("L18 obj=%u key=%08x count=%d frame=%d role=%d\n",obj,rgbkeys[currentTex],count,frame,role);
            }
        }else if(tag){
            if(tag>=25)m=(Mean){{(float)tag,0.f,0.f},-126.f};
            else if(tag==11)m=wall12(rgbkeys[currentTex]);
            else if(tag==12)m=(Mean){{0.f,0.f,0.f},-124.f};
            else if(tag>=13)m=(Mean){{(float)tag,0.f,0.f},-125.f};
            else m=(Mean){{(float)tag,0.f,0.f},tag<=5?-120.f:tag<=8?-121.f:-122.f};
            static U seen[8192];
            if(edge_bench && seen[currentTex]!=rgbkeys[currentTex]){
                seen[currentTex]=rgbkeys[currentTex];
                note("L12 tag=%u key=%08x n=%d role=%d frame=%d\n",tag,seen[currentTex],count,role,frame);
            }
        }else if(courses_on && active && !fbo && pc[prog]==1 && currentTex<8192){
            unsigned group=kind[currentTex];
            // The two moving lights use 72 indices. Only change the fixed 552-index support.
            if(count==552 && role==1 && writesDepth && !blended && !p->lit && activeUnit==GL_TEXTURE0 &&
               !inspect_tex && !split_off && school_on && cel_on &&
               (rgbkeys[currentTex]==0xdc70ee44u || rgbkeys[currentTex]==0xfa446a98u)){
               group=MAT_EQUIPMENT;
               static int seen17;
               if(edge_bench&&!seen17){note("L17 housing frame=%d key=%08x\n",frame,rgbkeys[currentTex]);seen17=1;}
            }
            // A single bounded inventory of perspective draws per test scene.
            static int sample,rows;
            if(!sample && frame>635 && draws>130)sample=frame+1;
            if(frame==sample && rows<900){
                note("surface %d %d %08x %u %d %d %d %d %x %x %d %d\n",draws,count,rgbkeys[currentTex],group,prog,role,blended,writesDepth,src_rgb,dst_rgb,(int)(m.weight*100),patterns[currentTex]);
                rows++;
            }
            // L1 uses flare1Shape, not the animated sunshine group. Its
            // 32px white scratch differs from the mission icon and car lights.
            unsigned key=rgbkeys[currentTex];
            // Sky is the first world draw in L7. Never infer the scene from
            // a shared wall, lawn colour, time since boot or a previous level.
            if(finish_on && shared_on && cel_on && !p->lit && role==1 &&
               (key==0x3091c53du || key==0xd045fd0cu))school_night=1;
            if(finish_on && sun_on && cel_on && !p->lit && blended && draws-beginDraw<24){
                if(count==4 && src_rgb==GL_ONE && dst_rgb==GL_ONE &&
                   (key==0xc9f8e92eu || key==0xedd225f7u || key==0x392192e1u || key==0x025b3798u)){
                    m.weight=-112.f;moon_hits++;
                }
                if(count==12 && src_rgb==GL_SRC_ALPHA && dst_rgb==GL_ONE_MINUS_SRC_ALPHA &&
                   (key==0x548e740eu || key==0x02d2838eu)){
                    m.weight=-113.f;moon_hits++;
                }
            }
            if(sun_on && blended && src_rgb==GL_ONE && dst_rgb==GL_ONE &&
               !writesDepth && !p->lit && count==6 && draws-beginDraw<20 &&
               (key==0x15ecbee0u || key==0x6a98d5a7u || key==0xb062e1ffu || key==0x0fa40b23u)){
                group=MAT_SUN_GLOW;
            }
            // willie_switch5Shape uses four unrelated shared textures. Match
            // the strip length too. The vertex stage checks local extents,
            // plus the single unwrapped swatch used on the handle.
            if(group>=MAT_SHACK_DOOR && group<=MAT_DIRT_PATH && (!school_on || role!=1 || p->lit))group=MAT_NONE;
            if(school_on && shared_on && furniture_on && cel_on && !p->lit){
                int opaque=role==1 && m.weight>0.f;
                int transparent=role==0 && blended && src_rgb==GL_SRC_ALPHA && dst_rgb==GL_ONE_MINUS_SRC_ALPHA;
                int part=-1;
                if(opaque && group==MAT_SHAFT && count==37)part=0;
                if(group==MAT_NONE){
                    if(count==22 && (key==0x071e8098u || key==0x1b10f649u))part=1;
                    if(count==12 && (key==0x6613a8ceu || key==0x9c406450u))part=2;
                    if(count==90 && (key==0x3006ef32u || key==0x5e7fae22u))part=3;
                }
                // Bounded trace of the actual draw state before matching.
                static unsigned observed;
                if(part>=0 && !(observed&(1u<<part))){
                    note("lever part=%d f=%d key=%08x n=%d role=%d blend=%d src=%x dst=%x z=%d mean=%d\n",
                        part,frame,key,count,role,blended,src_rgb,dst_rgb,writesDepth,(int)(m.weight*100));
                    observed|=1u<<part;
                }
                if(part>=0 && (opaque || (finish_on && part>0 && transparent))){
                    switch_parts|=1u<<part;
                    m.weight=-(float)(100+part+(m.weight==.21f?4:m.weight==.10f?8:0));
                    group=MAT_NONE;
                }
            }
            // The mailbox post uses a common texture. Require an opaque
            // unlit draw and one of the L1/L4/L7 post strip lengths. The
            // shader checks the exact UV island before changing a pixel.
            if(group==MAT_SHAFT){
                if(shaft_on && furniture_on && cel_on && role==1 && m.weight>0.f &&
                   (count==22 || count==26 || count==18 || count==24)){

                    m.weight=m.weight==.21f?-MAT_SHAFT_JOINT:m.weight==.10f?-MAT_SHAFT_SIGN:-MAT_SHAFT;
                }
                group=MAT_NONE;
            }
            if(group==MAT_EYE){
                if(eyes_on && cel_on && p->lit && (role==2 || (role==-1 && restore_blend && src_rgb==GL_SRC_ALPHA && dst_rgb==GL_ONE_MINUS_SRC_ALPHA && tag_eye()))){

                    m.weight=-MAT_EYE;
                }
                group=MAT_NONE;
            }
            if(group==MAT_RACK_TRUCK){
                visible[MAT_ROOM]|=(group==MAT_ROOM);
                group=MAT_AUTO;
            }
            if(group==MAT_CARGO_GLASS && (!truck_on || !fleet_on || !cel_on))group=MAT_NONE;
            if(group==MAT_FAMILY || group==MAT_TRAFFIC || group==MAT_HUB){
                visible[MAT_ROOM]|=(group==MAT_ROOM);
                group=group==MAT_HUB && !fleet_on?MAT_NONE:MAT_AUTO;
            }
            // Feed the same daylight asphalt path for the zebra crossing.
            // Keep raw stripe coverage, road tint and shadow response intact.
            if(group==MAT_DAY_CROSS){
                visible[MAT_ROOM]|=(group==MAT_ROOM);
                group=MAT_ROAD;
                m.rgb[0]=.339f;m.rgb[1]=.301f;m.rgb[2]=.453f;
            }
            // L1, L4 and L7 share byte-identical rural roads. The old hue
            // test missed L1 here. Reuse the existing daytime road program.
            if(group==MAT_ROAD && role==1 && asphalt_on && valley_rural(key) && !school_night){
                m.rgb[0]=-1.f;
                if(!valley_seen){note("CP04L rural day f%d key=%08x\n",frame,key);valley_seen=1;}
            }
            if(group==MAT_ROAD && !night_harbour && m.rgb[2]-m.rgb[1]>.084f && m.rgb[0]>m.rgb[1])night_harbour=3;
            if(group==MAT_ROAD && asphalt_on && role==1 && m.rgb[2]-m.rgb[1]>.084f && m.rgb[0]>m.rgb[1])
                m.rgb[0]=-1.f;
            unsigned street=group>=MAT_FIR && group<=MAT_POLE?group:0;
            if(street){
                if(group<=MAT_PINE_LINE)group=MAT_LEAVES;
                else if(!street_on || !cel_on)group=MAT_NONE;
            }
            if(group==MAT_SUN || group==MAT_SUN_GLOW){
                // Do not reinterpret opaque quads or overlays used outside the sky.
                if(!sun_on || !blended || (group==MAT_SUN && dst_rgb!=GL_ONE_MINUS_SRC_ALPHA) ||
                   (group==MAT_SUN_GLOW && dst_rgb!=GL_ONE))group=MAT_NONE;
            }
            int added=group>=MAT_CONCRETE && pigment[currentTex][2]==44;
            int detail=group>=MAT_CONCRETE && pigment[currentTex][2]==45;
            if(detail && !finish_on)group=MAT_NONE;
            if(added && !scenery_on)group=MAT_NONE;
            // Never tag a glow, a HUD overlay or a lit NPC as street scenery.
            if(group>=MAT_CONCRETE && (!shared_on || p->lit ||
               (role!=1 && !(blended && src_rgb==GL_SRC_ALPHA && dst_rgb==GL_ONE_MINUS_SRC_ALPHA))))
                group=MAT_NONE;
            if(group>=MAT_BOOTH && (!furniture_on || !cel_on))group=MAT_NONE;
            int spring=group==MAT_SPRING;
            if(spring)group=MAT_LEAVES;
            if(group==MAT_SKY6)night_harbour=1;
            if(group==MAT_SKY3)night_harbour=2;
            if(!yard_on && ((group>=MAT_CEDAR && group<=MAT_CORNER) || group==MAT_ENTRY || group==MAT_PAVING || group==MAT_WHITE || (group>=MAT_PEACH && group<MAT_FIR)))group=MAT_NONE;
            if(!plant_on && group>=MAT_SAGE && group<=MAT_LEAVES)group=MAT_NONE;
            if(group && (role>0 || group>=MAT_CONCRETE || group==MAT_BOOTH || group==MAT_SUN || group==MAT_SUN_GLOW || group==MAT_WHITE || group==MAT_PICKET || group==MAT_SKY6 || group==MAT_SKY3 || group==MAT_LEAVES || group==MAT_GLASS || group==MAT_CARGO_GLASS || group==MAT_AUTO || group==MAT_SHADOW || group==MAT_BARK)){
                if(group!=MAT_ROAD)m=(Mean){0};
                if(group==MAT_WHITE){visible[MAT_ROOM]|=(group==MAT_ROOM);group=MAT_PICKET;m.rgb[0]=1.f;}
                if(group==MAT_ENTRY){visible[MAT_ROOM]|=(group==MAT_ROOM);group=MAT_PLASTER;m.rgb[0]=1.f;}
                if(spring){m.rgb[0]=1.f;}
                if(street && street_on && cel_on && group==MAT_LEAVES){
                    m.rgb[0]=2.f+(float)(street-MAT_FIR);
                    m.rgb[1]=pine_ref?1.f:0.f;

                }
                // L7 has its own outdoor lawn and dirt. No camera or sky
                // dependence, and never infer night from generic green paint.
                if(cel_on && role==1 && !p->lit && night_lawn_on && group==MAT_LAWN &&
                   (key==0x6e52706bu || key==0x5c27ab6du)){
                    m.rgb[1]=1.f;
                    night_lawns++;
                }
                if(group==MAT_DIRT_PATH && (key==0x5c56eb74u || key==0x91db65f7u ||
                   key==0xfd5fff1bu || key==0x83885c6du))m.rgb[1]=1.f;
                if(group==MAT_LANES){group=MAT_COBBLE;m.rgb[0]=1.f;}
                // The sky can draw after opaque geometry. Carry its scene tag
                // over exactly one presentation, never across arbitrary levels.
                unsigned sky=night_harbour?night_harbour:previous_harbour;
                if((group>=MAT_SHOP_GREEN && group<=MAT_CAFE_SEA) ||
                   group==MAT_AWNING || group==MAT_SAGE || group==MAT_BUTTER ||
                   group==MAT_DINER || group==MAT_DINER_ROOF)m.rgb[0]=sky==1?1.f:0.f;
                if(group==MAT_WALK || group==MAT_CORNER)m.rgb[0]=sky==3?0.f:(float)sky;
                if(group==MAT_COBBLE && sky==1)m.rgb[0]+=2.f;
                // B is unused for these materials. Keep the road mean untouched.
                if(group!=MAT_ROAD && cel_on){
                    m.rgb[2]=1.f;
                    if(group>=MAT_BRONZE || group==MAT_PAINTED || group==MAT_EQUIPMENT || group==MAT_ARTWORK || group<=MAT_TILES || (group>=MAT_PEACH && group<MAT_FIR) || (group>=MAT_BLOCK && group<=MAT_PALEBLOCK) ||
                       group==MAT_SAGE || group==MAT_BUTTER ||
                       (group>=MAT_SHOP_GREEN && group<=MAT_CAFE_SEA))
                        m.rgb[1]=(float)(scale*48);
                    if(group==MAT_SHACK_DOOR || group==MAT_SHACK_WINDOW){
                        m.rgb[0]=(float)pigment[currentTex][0];
                        m.rgb[1]=(float)(scale*48);
                    }
                    if(group==MAT_SHADOW && fleet_on)m.rgb[0]=1.f;
                    if(group==MAT_AUTO){
                        const unsigned char *rgb=pigment[currentTex];
                        if(kind[currentTex]==MAT_FAMILY)m.rgb[0]=1.f;
                        else if(fleet_on && truck_on && kind[currentTex]==MAT_RACK_TRUCK){
                            m.rgb[0]=4.f;m.rgb[1]=rgb[0]?.75f:.25f;
                        }else if(fleet_on && kind[currentTex]==MAT_HUB)m.rgb[0]=2.f;
                        else if(fleet_on && kind[currentTex]==MAT_TRAFFIC){
                            m.rgb[0]=3.f;m.rgb[1]=rgb[0]?.75f:.25f;
                            // sportsA has a centred wheel in both orientations.
                            // The body uses the same texture but separate geometry.
                            if(key==0x4b3a5507u || key==0x8505914du){
                                m.rgb[1]=count==85?.5f:8.f;
                                if(traffic_paint && count==589)m.rgb[2]=4.f;
                            }else if(traffic_paint && rgb[1]){
                                m.rgb[2]=1.f+rgb[1];
                                if(rgb[1]==1)pickup_painted++;else van_painted++;
                            }
                        }else if(fleet_on && (rgb[0] || rgb[1] || rgb[2])){
                            m.rgb[0]=-1.f-rgb[0]/255.f;
                            m.rgb[1]=rgb[1]/255.f;m.rgb[2]=rgb[2]/255.f;
                            tinted++;
                        }
                    }
                    if(group==MAT_TILES){
                        const float *rgb=colours[currentTex].rgb;
                        m.rgb[0]=rgb[0]>rgb[1]+.10f?(rgb[1]<.22f?2.f:1.f):
                                 rgb[1]>rgb[0]+.15f?0.f:-1.f;
                    }
                }
                // Match only fully opaque lawn and hedge tiles. Unit 0 is
                // restored immediately after this draw, even in a mixed batch.
                if((group==MAT_HEDGE || group==MAT_LAWN || group==MAT_CEDAR) && role==1 && !inspect_tex &&
                   activeUnit==GL_TEXTURE0 && can_mark[currentTex] && tuft_tex && cel_on && tuft_scale>0.f){
                    m.rgb[0]=tuft_scale;
                    qglBindTexture(GL_TEXTURE_2D,tuft_tex);
                    restore_tuft=1;
                    if(group==MAT_HEDGE)hedge_marks++;else if(group==MAT_LAWN)lawn_marks++;
                }
                if(group==MAT_WALK || group==MAT_CORNER || group==MAT_PAVING)
                    m.rgb[1]=tuft_scale>0.f?.5f:0.f;
                if(detail && group==MAT_IRONWORK){
                    m.rgb[0]=school_night?2.f:1.f;
                    mesh_hits++;
                }
                if(detail && group==MAT_ARTWORK)art_hits++;
                // G still carries the original viewport height for face shading.
                if(group==MAT_ARTWORK){
                    m.rgb[0]=colour_j && lettered[currentTex] ? .175f : 0.f;
                    if(lettered[currentTex]){sign_count++;sign_key=key;}
                }
                if(group==MAT_ROOM)m.rgb[0]=!colour_j?0.f:room_k?2.f:1.f;
                if(school_night && school_on){
                    if(group==MAT_SHACK_DOOR || group==MAT_SHACK_WINDOW)m.rgb[2]=2.f;
                    if(group==MAT_TILES && (key==0xc34cbc26u || key==0x47e462a2u)){
                        m.rgb[0]=3.f;roof_hits++;
                    }
                }
                if(added)scenery_hits++;
                m.weight=-(float)group;
                if((group!=MAT_ARTWORK || colour_j) && tiles_on && group>=MAT_CONCRETE && group==kind[currentTex] && role==1 &&
                   !blended && !inspect_tex && activeUnit==GL_TEXTURE0 && alternate[currentTex]){
                    qglBindTexture(GL_TEXTURE_2D,alternate[currentTex]);
                    restore_tuft=1;
                    m.weight=-114.f;
                    if(group==MAT_ARTWORK)board_count++;
                    baked_draws++;
                }
                visible[MAT_ROOM]|=(group==MAT_ROOM);
            }
            // PC-only scenery. An unrecognised texture requires both the
            // sparsely sampled key and the full, opaque texel fingerprint.
            // Never override another assignment or an alpha-dependent pass.
            if(extra_on && !kind[currentTex] && alternate[currentTex] && !p->lit &&
               role==1 && !blended && writesDepth && tiles_on && !inspect_tex &&
               m.weight>0 && activeUnit==GL_TEXTURE0 && !restore_tuft){
                qglBindTexture(GL_TEXTURE_2D,alternate[currentTex]);
                restore_tuft=1;
                m=(Mean){{0.f,0.f,0.f},-114.f};
                extra_hits++;
                if(edge_bench && (key==0x82e71451u || key==0x405d4df8u)){
                    static int sacks17;
                    if(!sacks17){note("L17 bags frame=%d key=%08x\n",frame,key);sacks17=1;}
                }
                if(trace)note("CP04 scenery frame=%d key=%08x\n",frame,key);
            }
            // Preserve the game's lighting and alpha on moving objects. Scenery
            // with no earlier match uses the same two-tone path as the E bank.
            if(ink_on && f_skin[currentTex] && !blended && writesDepth && tiles_on &&
               !inspect_tex && activeUnit==GL_TEXTURE0 && !restore_tuft && m.weight>=0.f &&
               ((role==1 && !p->lit && m.weight>0.f) || (role==2 && p->lit))){
                qglBindTexture(GL_TEXTURE_2D,f_skin[currentTex]);
                restore_tuft=1;
                if(role==1)m=(Mean){{0.f,0.f,0.f},-114.f};

            }
        }
        // Only opaque static mesh materials. No new pass or texture sampling.
        if(!tag && crash11 && role==1 && !p->lit && currentTex<8192 && writesDepth &&
           activeUnit==GL_TEXTURE0 && !inspect_tex && !split_off){
            U key=rgbkeys[currentTex];int part=0;
            switch(key){
             case 0x88b99776u:case 0x43a7bfc7u:part=1;break;
             case 0x88d52c27u:case 0x61983a77u:part=2;break;
             case 0x55918030u:case 0xe5e4e670u:part=3;break;
             case 0x7b4c293bu:case 0x7cbc97a6u:part=4;break;
             case 0xa6fa20d8u:case 0x7b7868eeu:part=5;break;
             case 0x88feca5du:case 0x79d91739u:part=6;break;
             case 0x2c473f98u:case 0xb95a9c8eu:
                if((count==3461 || count==904) && m.weight>=0.f && !restore_tuft)part=7;
                break;
            }
            if(part){
                static unsigned seen11;
                if(!(seen11&(1u<<part))){
                   note("L11 car part=%d key=%08x n=%d frame=%d\n",part,key,count,frame);
                   seen11|=1u<<part;
                }
                car11|=1u<<part;
                if(part==7)m.weight=m.weight==.55f?-116.f:m.weight==.21f?-117.f:m.weight==.10f?-118.f:-119.f;
                else{
                    if(restore_tuft){qglBindTexture(GL_TEXTURE_2D,currentTex);restore_tuft=0;}
                    m=(Mean){{(float)part,0.f,0.f},-115.f};
                }
            }
        }
        // Temporary false-colour material inspection in isolated tests only.
        // Transparent meshes share a draw with the window glass and floor.
        // Match material AND strip length, then restrict to the offending
        // vertices in the static vertex program. No draw-order assumptions.
        if(room_k && colour_j && !p->lit && active && !fbo && pc[prog]==1 && blended &&
           src_rgb==GL_SRC_ALPHA && dst_rgb==GL_ONE_MINUS_SRC_ALPHA && currentTex<8192){
            unsigned k=rgbkeys[currentTex];
            if((k==0xd00b5456u || k==0xfe1e7fb2u) &&
               (count==454 || count==428 || count==28)){
                m=(Mean){{-5.f,0,0},0};room_shadow++;
            }
            if(k==0xb95a9c8eu && count==32 && visible[MAT_ROOM]){
                m=(Mean){{-6.f,0,0},0};room_beam++;
            }
        }
        if(inspect_tex && active && !fbo && pc[prog]==1 && currentTex<8192 && p->lit==0 && (!blended || dst_rgb==GL_ZERO)){
            unsigned k=rgbkeys[currentTex];
            m=(Mean){{(k&255)/255.f,((k>>8)&255)/255.f,((k>>16)&255)/255.f},-99.f};
        }
        if(memcmp(&p->prev,&m,sizeof(m))){
            mean13++;
            p->prev=m;
        }
    }
    // Characters also use the alpha-blended lit program. Reuse the original
    // source alpha and blend function. Painted body panels use the same normals.
    if(cel_on && (role==2 || role==-1) && (p->mean<0 || p->prev.weight>=0 || p->prev.weight== -126.f || p->prev.weight==-MAT_AUTO || p->prev.weight==-MAT_EYE)){
        role=role==2?3:-3;
        cel_draws++;
    }
    if(role!=p->current){role13++;p->current=role;}
    // cpMean and cpClass are private to this overlay. The specialized path
    // consumes logical values (prev/current), never the primary driver's copy.
    if(!opt13){
        if(p->mean>=0 && uniform4 && memcmp(&p->actualMean,&p->prev,sizeof(Mean))){
            const Mean *m=&p->prev;uniform4(p->mean,m->rgb[0],m->rgb[1],m->rgb[2],m->weight);
            p->actualMean=*m;app13++;
        }
        if(p->actualRole!=role){qglUniform1f(p->role,role);p->actualRole=role;app13++;}
    }
    if(p->mean>=0 && uniform4)
        split_begin(prog,p->prev.weight,expand_on && role==1 && !blended && writesDepth &&
                    currentTex<8192 && !kind[currentTex] && p->prev.weight>.0f);
    if(opt13){
        // Flush only for a real primary draw, including all clone failures.
        if(!restore_program){flush19();
            if(p->mean>=0 && uniform4 && memcmp(&p->actualMean,&p->prev,sizeof(Mean))){
                const Mean *m=&p->prev;uniform4(p->mean,m->rgb[0],m->rgb[1],m->rgb[2],m->weight);
                p->actualMean=*m;app13++;
            }
            if(p->actualRole!=role){qglUniform1f(p->role,role);p->actualRole=role;app13++;}
        }else saved13++;
    }
    if(p->mean>=0 && p->prev.weight== -122.f && restore_program && bank[prog].copies[route_id[122]] &&
       bank[prog].copies[route_id[122]]->id==restore_program && blended && real_disable && real_enable){
        real_disable(GL_BLEND);unblend12=1;
        paint12[(int)p->prev.rgb[0]-9]+=count;
    }
}
