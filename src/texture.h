// Record texture identity at upload. Keep original image and mip data intact.
// Override selected world and vehicle materials only in perspective draws.
typedef struct { float rgb[3],weight; } Mean;
static Mean colours[8192];
static U currentTex,activeUnit=GL_TEXTURE0;
static int uploads,averaged,uses;
static unsigned patterns[8192];
static unsigned char can_mark[8192];
static int course_count,course_draws;
#include "courses.h"
#include "styles.h"
// Only for the artwork class, once at texture upload. Ambiguous
// RGB keys, halos and unrelated artwork are excluded on PC.
static unsigned char lettered[8192];
static int is_sign(unsigned k,int w,int h){
    static const struct {unsigned key;unsigned short w,h;} table[]={
#include "../tables/signs.inc"
    };
    int lo=0,hi=sizeof table/sizeof table[0];
    while(lo<hi){
        int m=(lo+hi)/2;
        if(k>table[m].key)lo=m+1;
        else if(k<table[m].key)hi=m;
        else return w==table[m].w && h==table[m].h;
    }
    return 0;
}
static void (*uniform4)(I,F,F,F,F);
static __typeof__(&glBindTexture) bind_game;
static __typeof__(&glActiveTexture) unit_game;
static __typeof__(&glTexImage2D) image_game;
static __typeof__(&glTexSubImage2D) sub_game;
static __typeof__(&glDeleteTextures) delete_game;
#include "pc_material.h"
#include "ink_bank.h"
static void game_bind(U t,U id){
    if(t==GL_TEXTURE_2D && activeUnit==GL_TEXTURE0){
        bind13++;
        if(opt13 && texvalid13 && currentTex==id){tex13++;return;}
        texvalid13=1;
    }
    bind_game(t,id);
    if(t==GL_TEXTURE_2D && activeUnit==GL_TEXTURE0)currentTex=id;
}
static void game_unit(U unit){
    if(opt13 && unitvalid13 && unit==GL_TEXTURE0 && activeUnit==unit){unit13++;return;}
    unit_game(unit);activeUnit=unit;unitvalid13=1;
}
static unsigned char fabric18[8192];
static U signature18(const unsigned char *p,int n,int stride){
 U h=2166136261u;
 for(int j=0;j<n;j++,p+=stride){
    U a=stride==4?p[3]:255u;
    h=(h^((U)p[0]|((U)p[1]<<8)|((U)p[2]<<16)|(a<<24)))*16777619u;
 }
 return h;
}
static unsigned char identify18(U k,int w,int h,int stride,const unsigned char *p){
 switch(k){
#include "../tables/keys18.inc"
 default:break;
 }
 return 0;
}
static inline int allowed18(unsigned id,int n){
 switch(id){
#include "../tables/counts18.inc"
 default:return 0;
 }
}
static unsigned char fx14[8192];
static unsigned char identify14(U key,int w,int h){
    switch(key){
#include "../tables/fx14.inc"
    default:break;
    }
    return 0;
}
static unsigned char tags12[8192];
static unsigned char tag12(unsigned key,int w,int h){
    switch(key){
#include "../tables/port12.inc"
    default:break;
    }
    return 0;
}
static void game_delete(I n,const U *ids){
    for(int j=0;j<n;j++){
        if(ids[j]<8192){fabric18[ids[j]]=fx14[ids[j]]=tags12[ids[j]]=alternate[ids[j]]=f_skin[ids[j]]=0;colours[ids[j]]=(Mean){0};kind[ids[j]]=MAT_NONE;}
        if(ids[j]==currentTex)currentTex=0;
    }
    texvalid13=0;
    delete_game(n,ids);
}
#include "valley_l.h"
// The row is set only after the full original image signature, dimensions
// and upload have passed. BGR can change the masonry green threshold.
typedef struct { float rgb[3]; unsigned char normal,bgr; } Info16;
static const Info16 info16[]={
#ifdef PRIVATE_BUILD
#include "../build/info16.inc"
#else
{{0,0,0},0,0},
#endif
};
_Static_assert(sizeof(info16)/sizeof(*info16)==F_COUNT,"material metadata size");
static unsigned fast16,images16,base16;
static long long driver16,cpu16;
static void capture(U t,I l,I w,I h,U fmt,U type,const void *data){
    if(t!=GL_TEXTURE_2D || l || activeUnit!=GL_TEXTURE0 || !currentTex || currentTex>=8192)return;
    fabric18[currentTex]=fx14[currentTex]=tags12[currentTex]=alternate[currentTex]=f_skin[currentTex]=0;
    Mean *c=colours+currentTex;
    *c=(Mean){0};
    patterns[currentTex]=0;kind[currentTex]=MAT_NONE;rgbkeys[currentTex]=0;
    uploads++;
    if(uploads<7)note("texture %u %dx%d %x %x data=%d\n",currentTex,w,h,fmt,type,data!=NULL);
    if(!data || w<8 || h<8 || w>2048 || h>2048 || (w&7) || type!=GL_UNSIGNED_BYTE || (fmt!=GL_RGBA && fmt!=GL_RGB && fmt!=0x80e1))return;
    I buffer=0,row=0,skipx=0,skipy=0;
    if(!qglGetIntegerv)qglGetIntegerv=gp("glGetIntegerv");
    if(!qglGetIntegerv)return;
    qglGetIntegerv(0x88ef,&buffer); // PIXEL_UNPACK_BUFFER_BINDING
    qglGetIntegerv(0x0cf2,&row); qglGetIntegerv(0x0cf4,&skipx); qglGetIntegerv(0x0cf3,&skipy);
    if(buffer || (row && row!=w) || skipx || skipy)return;
    int stride=fmt==GL_RGB?3:4;
    kind[currentTex]=(unsigned char)classify_image(data,w,h,stride);
    fabric18[currentTex]=identify18(rgbkeys[currentTex],w,h,stride,data);
    if(edge_bench)fx14[currentTex]=identify14(rgbkeys[currentTex],w,h);
    tags12[currentTex]=tag12(rgbkeys[currentTex],w,h);
    if(w==64 && h==64 && stride==4 && (rgbkeys[currentTex]==0x7b8d2820u||rgbkeys[currentTex]==0x0deec5a0u)){
        U a=2166136261u;for(int i=3;i<16384;i+=4)a=(a^((const unsigned char*)data)[i])*16777619u;
        if(a==0xd318718fu)tags12[currentTex]=10;
    }
    if(h==128 && (w==128 || w==256))valley_upload(rgbkeys[currentTex],w);
    if(!kind[currentTex] || kind[currentTex]>=MAT_CONCRETE)remember_tile(data,w,h,stride);
    if(!kind[currentTex] && !alternate[currentTex])ink_capture(data,w,h,stride);
    lettered[currentTex]=kind[currentTex]==MAT_ARTWORK && is_sign(rgbkeys[currentTex],w,h);
    hits[kind[currentTex]]++;
    can_mark[currentTex]=0;
    if((kind[currentTex]==MAT_HEDGE || kind[currentTex]==MAT_LAWN || kind[currentTex]==MAT_CEDAR) && w>=64 && w<=128 && h==w){
        int opaque=1;
        if(stride==4)for(int i=0;i<w*h;i++)if(((const unsigned char*)data)[4*i+3]!=255){opaque=0;break;}
        can_mark[currentTex]=opaque;
    }
    if(f_skin[currentTex] && !kind[currentTex] && ink_row[currentTex]<F_COUNT){
        const Info16 *v=&info16[ink_row[currentTex]];
        int reverse=fmt==0x80e1;
        U tag=reverse?v->bgr:v->normal;
        fast16++;
        if(tag){
            c->rgb[0]=v->rgb[reverse?2:0];c->rgb[1]=v->rgb[1];c->rgb[2]=v->rgb[reverse?0:2];c->weight=.55f;
            patterns[currentTex]=tag-1;
            if(tag==2)course_count++;
            averaged++;
        }
        return;
    }
    U n=0,sum[3]={0};
    int dx=w>32?w/32:1,dy=h>32?h/32:1;
    for(int y=dy/2;y<h;y+=dy)for(int x=dx/2;x<w;x+=dx){
        const unsigned char *p=(const unsigned char*)data+(y*w+x)*stride;
        if(stride==4 && p[3]<128)continue;
        sum[0]+=p[fmt==0x80e1?2:0];sum[1]+=p[1];sum[2]+=p[fmt==0x80e1?0:2];n++;
    }
    if(n<16)return;
    for(int k=0;k<3;k++)c->rgb[k]=sum[k]/(255.f*n);
    c->weight=.55f;
    if(w>=32 && h>=32 && w<=512 && h<=512 && n>=900){
        patterns[currentTex]=masonry(data,w,h,stride,c->rgb);
        if(patterns[currentTex]==1)course_count++;
    }
    averaged++;
}
static void game_image(U t,I l,I internal,I w,I h,I border,U fmt,U typ,const void *data){
    long long start=edge_bench?ts():0;
    image_game(t,l,internal,w,h,border,fmt,typ,data);
    long long after=edge_bench?ts():0;
    capture(t,l,w,h,fmt,typ,data);
    if(edge_bench){images16++;base16+=l==0;driver16+=after-start;cpu16+=ts()-after;}
}
static void game_sub(U t,I l,I x,I y,I w,I h,U fmt,U typ,const void *data){
    long long start=edge_bench?ts():0;
    sub_game(t,l,x,y,w,h,fmt,typ,data);
    long long after=edge_bench?ts():0;
    if(t==GL_TEXTURE_2D && activeUnit==GL_TEXTURE0 && currentTex<8192){
        if(!x && !y && l==0)capture(t,l,w,h,fmt,typ,data);
        fabric18[currentTex]=fx14[currentTex]=tags12[currentTex]=alternate[currentTex]=f_skin[currentTex]=0; // subimage may cover just part of a level
    }
    if(edge_bench){images16++;base16+=l==0;driver16+=after-start;cpu16+=ts()-after;}
}
