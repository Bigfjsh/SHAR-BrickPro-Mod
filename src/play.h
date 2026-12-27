// Specialized display program for normal gameplay. The same five samples,
// mask and fwidth contour at native output resolution. Keep the original
// for startup, atlas generation, inspection, and any compile/link failure.
static U play;
static I playSize;
static int usePlay=1;
static void create_play(void){
 static const char fs[]=
 #include "../tables/play.inc"
 ;
 U v=compile_shader(GL_VERTEX_SHADER,vs),f=compile_shader(GL_FRAGMENT_SHADER,fs);
 if(v && f){
   U p=qglCreateProgram();I ok=0;
   if(p){
    qglAttachShader(p,v);qglAttachShader(p,f);qglLinkProgram(p);
    qglGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(ok){
    I s=qglGetUniformLocation(p,"scene"),a=qglGetUniformLocation(p,"actorMap"),b=qglGetUniformLocation(p,"palette");
    playSize=qglGetUniformLocation(p,"size");
    if(s>=0 && a>=0 && b>=0 && playSize>=0){
     I old;qglGetIntegerv(GL_CURRENT_PROGRAM,&old);
     qglUseProgram(p);qglUniform1i(s,0);qglUniform1i(a,2);qglUniform1i(b,1);
     qglUseProgram(old);play=p;
    }}
    if(!play){
     void(*del)(U)=gp("glDeleteProgram");if(del)del(p);
    }
   }
 }
 if(v)qglDeleteShader(v);
 if(f)qglDeleteShader(f);
 note("CP04G play=%u\n",play);
}
