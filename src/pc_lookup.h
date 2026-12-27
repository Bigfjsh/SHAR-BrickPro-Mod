// First 1 MiB is a procedural colour cube.
__asm__(".pushsection .rodata\n.balign 16\n.hidden cp_tiles\ncp_tiles:\n.incbin \"build/local_tiles.bin\"\ncp_tiles_end:\n.popsection");
extern const unsigned char cp_tiles[],cp_tiles_end[];
#define CP_VOLUME 0x806F
#define CP_VOLUME_BINDING 0x806A
#define CP_WRAP_R 0x8072
static int tiles_on=1,actor_on=1;
static unsigned baked_draws,actor_tex;
static int unpack_ok(void){
    I v;
    static const U a[]={0x88ef,0x0cf2,0x0cf4,0x0cf3,0x806d,0x806e};
    for(unsigned i=0;i<sizeof(a)/sizeof(a[0]);i++){qglGetIntegerv(a[i],&v);if(v)return 0;}
    qglGetIntegerv(0x0cf5,&v);return v==1||v==2||v==4;
}
static int valid_level(U target,int level,int w,int h){
    static void (*query)(U,I,U,I*);if(!query)query=gp("glGetTexLevelParameteriv");
    if(!query)return 0;
    I a=0,b=0;
    query(target,level,0x1000,&a);query(target,level,0x1001,&b);
    return a==w && b==h;
}
static void actor_create(void){
    void (*volume)(U,I,I,I,I,I,I,U,U,const void*)=gp("glTexImage3D");
    if(!volume||!unpack_ok()||(uintptr_t)cp_tiles_end-(uintptr_t)cp_tiles<1048576)return;
    I old;qglGetIntegerv(CP_VOLUME_BINDING,&old);
    U id=0;qglGenTextures(1,&id);
    if(!id)return;
    qglBindTexture(CP_VOLUME,id);
    volume(CP_VOLUME,0,GL_RGBA,64,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,cp_tiles);
    qglTexParameteri(CP_VOLUME,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    qglTexParameteri(CP_VOLUME,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    qglTexParameteri(CP_VOLUME,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    qglTexParameteri(CP_VOLUME,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    qglTexParameteri(CP_VOLUME,CP_WRAP_R,GL_CLAMP_TO_EDGE);
    if(valid_level(CP_VOLUME,0,64,64))actor_tex=id;
    qglBindTexture(CP_VOLUME,old);
    note("actor LUT=%u\n",actor_tex);
}