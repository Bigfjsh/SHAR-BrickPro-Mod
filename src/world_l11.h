// Reuse the exact RGBA8 world table. A separate program prevents both
// sampling paths from being compiled into one per-pixel branch.
typedef struct { U id; I size,amount; } WorldProgram;
static WorldProgram cube_play,cube_edge;
static U cube_tex;
static int trial11,frame11,using11,crash11=1;
static U car11,fx12[2],paint12[2]; static int fx_mode12,fx_start12;
static WorldProgram world_link(const char *src,int edge){
 WorldProgram out={0};
 U v=compile_shader(GL_VERTEX_SHADER,vs),f=compile_shader(GL_FRAGMENT_SHADER,src);
 if(v&&f){
  U p=qglCreateProgram();I ok=0;
  if(p){
   qglAttachShader(p,v);qglAttachShader(p,f);qglLinkProgram(p);
   qglGetProgramiv(p,GL_LINK_STATUS,&ok);
   if(ok){
    I s=qglGetUniformLocation(p,"scene"),a=qglGetUniformLocation(p,"actorMap"),b=qglGetUniformLocation(p,"worldCube");
    out.size=qglGetUniformLocation(p,"size");out.amount=qglGetUniformLocation(p,"edgeAmount");
    if(s>=0&&a>=0&&b>=0&&out.size>=0&&(!edge||out.amount>=0)){
     I prior;qglGetIntegerv(GL_CURRENT_PROGRAM,&prior);qglUseProgram(p);
     qglUniform1i(s,0);qglUniform1i(b,1);qglUniform1i(a,2);qglUseProgram(prior);
     out.id=p;
    }
   }
   if(!out.id){void(*del)(U)=gp("glDeleteProgram");if(del)del(p);}
  }
 }
 if(v)qglDeleteShader(v);
 if(f)qglDeleteShader(f);
 return out;
}
static void world_init(void){
 if(!edge_bench)return;
 static const char fixed[]=
 #include "../tables/world-play.inc"
 ;
 static const char fast[]=
 #include "../tables/world-edge.inc"
 ;
 cube_play=world_link(fixed,0);cube_edge=world_link(fast,1);
 note("L11 programs %u %u\n",cube_play.id,cube_edge.id);
}
// Bound atlas framebuffer, active texture unit 1, once during loading.
static void world_upload(void){
 if(!cube_play.id||!cube_edge.id||!unpack_ok())return;
 void(*alloc3)(U,I,I,I,I,I,I,U,U,const void*)=gp("glTexImage3D");
 void(*read12)(I,I,I,I,U,U,void*)=gp("glReadPixels");
 U(*err)(void)=gp("glGetError");
 if(!alloc3||!read12||!err||err()!=0)return;
 long long begin=ts();
 I old;qglGetIntegerv(CP_VOLUME_BINDING,&old);
 I pack=0,row=0,x=0,y=0;
 qglGetIntegerv(0x88ed,&pack);qglGetIntegerv(0xd02,&row);
 qglGetIntegerv(0xd04,&x);qglGetIntegerv(0xd03,&y);
 if(pack||row||x||y||err())return;
 unsigned char *buf=malloc(2097152);
 if(!buf)return;
 read12(0,0,512,512,GL_RGBA,GL_UNSIGNED_BYTE,buf);
 if(err()){free(buf);return;}
 for(int b=0;b<64;b++)for(int r=0;r<64;r++)
    memcpy(buf+1048576+(64*b+r)*256,buf+((b/8*64+r)*512+b%8*64)*4,256);
 U id=cube_tex;if(!id)qglGenTextures(1,&id);
 if(!id){free(buf);return;}
 qglBindTexture(CP_VOLUME,id);
 alloc3(CP_VOLUME,0,0x8058,64,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,buf+1048576);free(buf);
 qglTexParameteri(CP_VOLUME,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 qglTexParameteri(CP_VOLUME,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 qglTexParameteri(CP_VOLUME,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
 qglTexParameteri(CP_VOLUME,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 qglTexParameteri(CP_VOLUME,CP_WRAP_R,GL_CLAMP_TO_EDGE);
 int ok=valid_level(CP_VOLUME,0,64,64)&&!err();

 U error11=err();
 qglBindTexture(CP_VOLUME,old);
 cube_tex=ok&&!error11?id:0;
 if(!cube_tex){void(*del)(I,const U*)=gp("glDeleteTextures");if(del)del(1,&id);}
 note("L11 cube=%u error=%x us=%lld\n",cube_tex,error11,ts()-begin);
}
static int world_active(void){
 if(!edge_bench || !cube_tex || l10_original)return 0;
 if(trial11==1)return 1;
 if(trial11==2 || trial11==3){
  int phase=((frame-frame11)/60)%4;
  return phase==1||phase==2;
 }
 return 0;
}
