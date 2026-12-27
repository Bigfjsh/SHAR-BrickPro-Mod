// Only substitute verified opaque images. Keep original for UI/blend/inspection.
typedef struct {U key,hash,off,len;unsigned short w,h;unsigned char group;} Tile;
static const Tile tiles[]={
#ifdef PRIVATE_BUILD
#include "../build/local_tiles.inc"
#else
{.key=0,.off=1048576},
#endif
};
#define TILE_N (sizeof(tiles)/sizeof(tiles[0]))
static U resident[TILE_N],alternate[8192];
static void remember_tile(const unsigned char *data,int w,int h,int stride){
#ifndef PRIVATE_BUILD
 return;
#endif
    unsigned lo=0,hi=TILE_N,k=rgbkeys[currentTex];
    while(lo<hi){unsigned m=(lo+hi)/2;if(tiles[m].key<k)lo=m+1;else hi=m;}
    if(lo==TILE_N || tiles[lo].key!=k)return;
    U hash=2166136261u;
    for(int i=0;i<w*h;i++,data+=stride){
        if(stride==4 && data[3]!=255)return;
        hash=(hash^((U)data[0]|(U)data[1]<<8|(U)data[2]<<16))*16777619u;
    }
    for(;lo<TILE_N && tiles[lo].key==k;lo++){
        const Tile *r=tiles+lo;
        if(r->hash!=hash || r->w!=w || r->h!=h || r->group!=kind[currentTex])continue;
        if((uint64_t)r->off+r->len>(uintptr_t)cp_tiles_end-(uintptr_t)cp_tiles)return;
        if(!resident[lo]){
            if(!ready||!unpack_ok()||!delete_game)return;
            U id=0;qglGenTextures(1,&id);
            if(!id)return;
            qglBindTexture(GL_TEXTURE_2D,id);
            unsigned n=0;int ok=0;
            for(int l=0;l<12;l++){
                unsigned size=4*w*h;
                if(n+size>r->len)break;
                qglTexImage2D(GL_TEXTURE_2D,l,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,cp_tiles+r->off+n);
                if(!valid_level(GL_TEXTURE_2D,l,w,h))break;
                n+=size;
                if(w==1&&h==1){ok=n==r->len;break;}
                if(w>1)w/=2;
                if(h>1)h/=2;
            }
            qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
            qglBindTexture(GL_TEXTURE_2D,currentTex);
            if(!ok){delete_game(1,&id);return;}
            resident[lo]=id;
        }
        alternate[currentTex]=resident[lo];
        break;
    }
}