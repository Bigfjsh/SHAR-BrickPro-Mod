// Local PC-built material bank. No extra framebuffer, passes or shader lookup.
// RGB8 ETC2 is uploaded in GPU-native blocks. Cutouts retain their original alpha.
__asm__(".pushsection .rodata\n.balign 16\n.hidden f_tiles\nf_tiles:\n.incbin \"build/ink.bin\"\nf_end:\n.popsection");
extern const unsigned char f_tiles[],f_end[];
typedef struct {U key,match;unsigned short w,h;U off,len;unsigned char category,raw;unsigned short index;} FTile;
static const FTile ink_table[]={
#ifdef PRIVATE_BUILD
#include "../build/ink.inc"
#else
{.key=0,.index=65535},
#endif
};
#define F_COUNT (sizeof ink_table/sizeof *ink_table)
#define F_ETC_RGB 0x9274
static U ink_cache[F_COUNT],f_skin[8192],ink_row[8192];
static U ink_frames[8],ink_unique,ink_bytes,ink_reject,ink_resident;
static unsigned char ink_seen[F_COUNT];
static __typeof__(&glCompressedTexImage2D) upload_etc;
__asm__(".pushsection .rodata\n.balign 16\n.hidden camp17\ncamp17:\n.incbin \"build/camp17.bin\"\n.popsection");
extern const unsigned char camp17[];
static U ink_prepare(U first,U lo,U restore){
    const FTile *r=ink_table+lo;
    int w=r->w,h=r->h;
    if(r->index>=F_COUNT || r->category>=8 || (uint64_t)r->off+r->len>(uintptr_t)f_end-(uintptr_t)f_tiles)return 0;
    // RGB and BGR signatures can share the exact same mip chain. Only
    // search the equal-key range during upload, never during rendering.
    U slot=first;
    while(slot<lo && ink_table[slot].off!=r->off)slot++;
    if(!ink_cache[slot]){
      const unsigned char *source17=f_tiles+r->off;
      U length17=r->len,raw17=r->raw;
      switch(r->key){
#ifdef PRIVATE_BUILD
#include "../build/camp17.inc"
#else

#endif
       default:break;
      }
      if(!upload_etc)upload_etc=gp("glCompressedTexImage2D");
      if((!raw17 && !upload_etc) || !unpack_ok()){ink_reject++;return 0;}
      U id=0;qglGenTextures(1,&id);if(!id){ink_reject++;return 0;}
      qglBindTexture(GL_TEXTURE_2D,id);
      U n=0;int ok=0;
      for(int l=0;l<12;l++){
        U size=raw17?4*w*h:8*((w+3)/4)*((h+3)/4);
        if(n+size>length17)break;
        const unsigned char *buf=source17+n;
        if(raw17)qglTexImage2D(GL_TEXTURE_2D,l,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,buf);
        else upload_etc(GL_TEXTURE_2D,l,F_ETC_RGB,w,h,0,size,buf);
        if(!valid_level(GL_TEXTURE_2D,l,w,h))break;
        n+=size;
        if(w==1 && h==1){ok=n==length17;break;}
        if(w>1)w/=2;
        if(h>1)h/=2;
      }
      qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
      qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
      qglBindTexture(GL_TEXTURE_2D,restore);
      if(!ok){delete_game(1,&id);ink_reject++;return 0;}
      ink_cache[slot]=id;ink_bytes+=n;ink_resident++;
    }
    return ink_cache[slot];
}
// Only prime GPU storage. The original full signature is still required
// before any game texture receives a substitute. Never change game IDs.
static void ink_early(U restore){
 static const unsigned short list[]={
 #ifdef PRIVATE_BUILD
#include "../build/early.inc"
#else
65535,
#endif
 };
 for(unsigned i=0;i<sizeof list/sizeof *list;i++){
    U slot=list[i];if(slot>=F_COUNT)continue;
    U first=slot;while(first && ink_table[first-1].key==ink_table[slot].key)first--;
    ink_prepare(first,slot,restore);
 }
}
static void ink_capture(const unsigned char *px,int w,int h,int stride){
#ifndef PRIVATE_BUILD
 return;
#endif
 U k=rgbkeys[currentTex],lo=0,hi=F_COUNT;
 while(lo<hi){U m=(lo+hi)/2;if(ink_table[m].key<k)lo=m+1;else hi=m;}
 if(lo>=F_COUNT || ink_table[lo].key!=k || !ready || !delete_game)return;
 // Include alpha in the complete match, even for cutout candidates.
 U hash=2166136261u;
 for(int i=0;i<w*h;i++,px+=stride){
    U a=stride==4?px[3]:255;
    hash=(hash^((U)px[0]|((U)px[1]<<8)|((U)px[2]<<16)|(a<<24)))*16777619u;
 }
 U first=lo;
 for(;lo<F_COUNT && ink_table[lo].key==k;lo++){
    const FTile *r=ink_table+lo;
    if(r->match!=hash || w!=r->w || h!=r->h)continue;
    U texture=ink_prepare(first,lo,currentTex);
    if(texture){f_skin[currentTex]=texture;ink_row[currentTex]=lo;}
    return;
 }
}
