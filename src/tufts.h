// Three original ink patterns. R for lawn, G for hedge, B for cedar.
// Only used for opaque, catalogued draws. Static mesh coordinates anchor the grass and leaves.
#include <math.h>
#include <stdlib.h>
static void ink_tip(unsigned char *p,int channel,float x,float y,float radius){
    if(channel==2){x*=2.f;y*=2.f;radius*=2.f;}
    for(int j=(int)y-2;j<=(int)y+2;j++)for(int i=(int)x-2;i<=(int)x+2;i++){
        float dx=i+.5f-x,dy=j+.5f-y;
        float cover=radius+.5f-sqrtf(dx*dx+dy*dy);
        if(cover<=0)continue;
        unsigned char *v=p+4*((j&511)*512+(i&511))+channel;
        int c=(int)(255.f*fminf(cover,1.f)+.5f);
        if(c>*v)*v=(unsigned char)c;
    }
}
static void tuft_map(unsigned char *p){
    static const struct {float x,y,size,angle;int blades,hedge;} marks[]={
        // Irregular islands, close pairs and deliberately open spaces.
        {18,34,.98f,.19f,3,0},{48,25,.71f,-.25f,2,0},{197,10,.78f,.35f,4,0},
        {348,89,.89f,-.17f,2,0},{399,106,1.07f,.35f,4,0},{439,93,.87f,.07f,2,0},
        {243,155,1.12f,-.42f,4,0},{121,121,.91f,.54f,2,0},{96,157,.86f,.24f,3,0},
        {308,217,.9f,.05f,3,0},{478,169,.69f,.71f,2,0},{19,257,.71f,-.51f,3,0},
        {166,275,1.07f,-.23f,4,0},{183,252,.83f,.11f,2,0},{209,282,.74f,.48f,2,0},
        {362,311,.83f,-.68f,3,0},{444,275,.89f,.35f,2,0},{64,349,.87f,-.28f,3,0},
        {322,390,1.15f,-.07f,4,0},{293,402,.69f,.38f,2,0},{418,422,.87f,.47f,3,0},
        {162,429,.77f,.14f,2,0},{45,468,.88f,.37f,3,0},{17,449,.65f,-.38f,2,0},
        {392,493,.86f,-.21f,3,0},{217,336,.76f,-.19f,2,0},{265,50,.96f,-.15f,3,0},
        {41,47,.84f,.21f,3,1},{153,20,.94f,1.15f,4,1},{207,126,1.06f,1.72f,5,1},
        {68,130,.97f,-.32f,3,1},{147,194,.82f,-1.27f,4,1},{19,225,.76f,.28f,2,1},
        {285,72,.87f,-.15f,4,1},{402,22,.76f,1.45f,3,1},{478,115,1.08f,.5f,3,1},
        {313,206,.84f,.42f,3,1},{431,237,.88f,1.67f,5,1},{52,311,.75f,1.24f,4,1},
        {223,281,.99f,.18f,3,1},{309,354,.93f,-.34f,3,1},{183,387,.97f,1.7f,4,1},
        {92,461,.78f,-.22f,3,1},{275,483,.74f,-1.42f,3,1},{395,404,.94f,.35f,4,1},
        {454,361,.74f,.25f,2,1},{492,468,.92f,-1.32f,5,1}
    };
    for(int k=0;k<512*512;k++){p[4*k]=p[4*k+1]=p[4*k+2]=0;p[4*k+3]=255;}
    for(unsigned m=0;m<sizeof(marks)/sizeof(*marks);m++){
        float c=cosf(marks[m].angle)*marks[m].size,s=sinf(marks[m].angle)*marks[m].size;
        int h=marks[m].hedge;
        float u=0.f;
        for(int j=0;j<marks[m].blades;j++){
            float width=(h?6.f:4.f)+((j+2*m)%3);
            float height=(h?4.4f:3.6f)+((j*2+m)%3);
            for(int n=0;n<=40;n++){
                float t=n/40.f;
                float a=h?4.f*t*(1.f-t):1.f-fabsf(2.f*t-1.f);
                float x=u+width*t+(h?-.9f:1.15f)*a;
                float y=-height*a+.58f*sinf((u+width*t)*.32f);
                ink_tip(p,h,marks[m].x+c*x-s*y,marks[m].y+s*x+c*y,h?.82f:.71f);
            }
            u+=width;
        }
    }
    // Eight broad boards. Narrow joints, a few grain strokes with tapered
    // ends and small knots. Alpha stays opaque for the original alpha test.
    for(int b=0;b<8;b++){
        for(int y=0;y<256;y++){
            float x=b*32.f+.29f*sinf(.049f*y+.5f*b);
            ink_tip(p,2,x,y,.84f);
        }
        for(int j=0;j<2;j++){
            int len=17+((b*31+j*13)%58);
            int start=12+((b*57+j*111)%(228-len));
            for(int y=0;y<len;y++){
                float x=b*32+6+((b*7+j*11)%21)+.64f*sinf(y*.092f+b);
                ink_tip(p,2,x,start+y,.19f+.36f*sinf(y*3.14159f/len));
            }
        }
        if(b==2 || b==5)for(int i=0;i<52;i++){
            float a=.1f*i;
            ink_tip(p,2,b*32+15+1.7f*cosf(a)+.65f*sinf(a),21+b*34+4.f*sinf(a),.48f);
        }
    }
}
#ifndef TEST_TUFTS
static U tuft_tex;
static float tuft_scale=1.f;
static int restore_tuft,lawn_marks,hedge_marks;
static void make_tufts(void){
    void (*mips)(U)=gp("glGenerateMipmap");
    if(!mips)return;
    unsigned char *p=malloc(512*512*4);
    if(!p)return;
    tuft_map(p);
    qglGenTextures(1,&tuft_tex);
    if(tuft_tex){
        qglBindTexture(GL_TEXTURE_2D,tuft_tex);
        qglTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,512,512,0,GL_RGBA,GL_UNSIGNED_BYTE,p);
        qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        qglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        mips(GL_TEXTURE_2D);
    }
    free(p);
}
#endif
