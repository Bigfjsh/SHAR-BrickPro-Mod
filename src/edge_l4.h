// Local experiment for the verified ARM64 build, read-only getters on its render thread.
#include <link.h>
static uintptr_t game_base;
static U edge_program;
static I edge_size,edge_level;
static int edge_bench,edge_trial=1,edge_applied,edge_eligible,edge_seq;
static float edge_kmh,edge_strength;
static int identify_game(struct dl_phdr_info *info,size_t size,void *context){
 if(info->dlpi_name && *info->dlpi_name)return 0;
 uintptr_t base=info->dlpi_addr;
 static const unsigned char id[]={0x22,0x95,0x17,0x87,0xf9,0x38,0xc6,0x91,0xda,0x3a,0x61,0xd6,0xf0,0x2b,0x59,0x10,0xea,0x57,0xba,0x89};
 int match=0,text=0;
 for(int i=0;i<info->dlpi_phnum;i++){
  const ElfW(Phdr)*p=info->dlpi_phdr+i;
  if(p->p_type==PT_LOAD && (p->p_flags&PF_X) && p->p_vaddr<=0x212c80 && p->p_vaddr+p->p_memsz>=0x243f10)text=1;
  if(p->p_type!=PT_NOTE)continue;
  const unsigned char *a=(const unsigned char*)(base+p->p_vaddr),*end=a+p->p_filesz;
  while((size_t)(end-a)>=12){
   ElfW(Nhdr) n;memcpy(&n,a,12);a+=12;
   size_t nn=((size_t)n.n_namesz+3)&~3UL,nd=((size_t)n.n_descsz+3)&~3UL;
   if(nn+nd>(size_t)(end-a))break;
   if(n.n_type==NT_GNU_BUILD_ID && n.n_namesz==4 && !memcmp(a,"GNU",4) && n.n_descsz==sizeof(id) && !memcmp(a+nn,id,sizeof(id)))match=1;
   a+=nn+nd;
  }
 }
 if(match && text && base)game_base=base;
 return 1;
}
static float driver_kmh(void){
 if(!game_base)return 0;
 typedef void *(*Self)(void*);
 void *mgr=((void *(*)(void))(game_base+0x213cf0))();
 if(!mgr)return 0;
 void *avatar=((void *(*)(void*,int))(game_base+0x2140c0))(mgr,0);
 if(!avatar || !((Self)(game_base+0x212c80))(avatar))return 0;
 if(!((int(*)(void*))(game_base+0x213448))(avatar))return 0;
 void *car=((Self)(game_base+0x212d10))(avatar);
 if(!car)return 0;
 float k=((float(*)(void*))(game_base+0x243f08))(car);
 return k>0.f && k<400.f?k:0.f;
}
static void create_edge(void){
 char dir[192];if(!getcwd(dir,sizeof dir))return;
 if(!getenv("SHAR_WORK") || strcmp(dir,getenv("SHAR_WORK")))return;
 dl_iterate_phdr(identify_game,NULL);
 if(!game_base){note("L5 speed unavailable\n");return;}
 static const char fs[]=
 #include "../tables/edge.inc"
 ;
 U v=compile_shader(GL_VERTEX_SHADER,vs),f=compile_shader(GL_FRAGMENT_SHADER,fs);
 if(v&&f){
  U p=qglCreateProgram();I ok=0;
  if(p){
   qglAttachShader(p,v);qglAttachShader(p,f);qglLinkProgram(p);
   qglGetProgramiv(p,GL_LINK_STATUS,&ok);
   if(ok){
    I s=qglGetUniformLocation(p,"scene"),a=qglGetUniformLocation(p,"actorMap"),b=qglGetUniformLocation(p,"palette");
    edge_size=qglGetUniformLocation(p,"size");edge_level=qglGetUniformLocation(p,"edgeAmount");
    if(s>=0&&a>=0&&b>=0&&edge_size>=0&&edge_level>=0){
     I old;qglGetIntegerv(GL_CURRENT_PROGRAM,&old);
     qglUseProgram(p);qglUniform1i(s,0);qglUniform1i(a,2);qglUniform1i(b,1);
     qglUseProgram(old);edge_program=p;
    }
   }
   if(!edge_program){void(*del)(U)=gp("glDeleteProgram");if(del)del(p);}
  }
 }
 if(v)qglDeleteShader(v);
 if(f)qglDeleteShader(f);
 note("L5 speed ready edge=%u base=%u\n",edge_program,play);
}
static int choose_edge(int quick){
 if(!quick||!edge_program||!edge_trial||frame<360)return 0;
 edge_kmh=driver_kmh();
 edge_eligible=edge_kmh>55.f;
 if(!edge_eligible)return 0;
 float a=fminf(1.f,(edge_kmh-55.f)/35.f);
 edge_strength=a*a*(3.f-2.f*a);
 // A B B A, each block spans 20 eligible frames. Mode 19 only.
 int block=(edge_seq++/20)&3;
 edge_applied=edge_trial==1 || block==1 || block==2;
 return edge_applied;
}
