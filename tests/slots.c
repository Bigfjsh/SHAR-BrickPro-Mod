#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
typedef unsigned U;
typedef int I;
typedef float F;
enum {GL_FLOAT=1, GL_FLOAT_VEC2,GL_FLOAT_VEC3,GL_FLOAT_VEC4,GL_INT,GL_BOOL,GL_SAMPLER_2D,GL_FLOAT_MAT2,GL_FLOAT_MAT3,GL_FLOAT_MAT4,GL_FALSE=0,FAMILIES=26};
typedef struct {F rgb[3],weight;} Mean;
typedef struct {int role,current,mean; Mean prev;} Program;
static Program programs[128];
static int prog=2,l8_active=1,l8_dup,trial19,opt19=1,check_k,l8_slots,slots19,checked19,bad19,l8_fallback,edge_bench=1;
static unsigned long long visited;
static U srcType[72],store[72][16], GPU[32][64][16],family,seed=13259;
static U len(U t){return t==GL_FLOAT_MAT4?16:t==GL_FLOAT_MAT3?9:t==GL_FLOAT_MAT2?4:t<=4?t:1;}
static U rand24(void){seed=1664525u*seed+1013904223u;return seed;}
static FILE *out;
static U writes;
static void emit(I k,const void *v,U n){
 if(out){fwrite(&family,4,1,out);fwrite(&k,4,1,out);fwrite(&n,4,1,out);fwrite(v,4,n,out);}
 memcpy(GPU[family][k],v,n*4);writes++;
}
static void qglUniform1i(I k,I a){emit(k,&a,1);}
static void qglUniform1f(I k,F a){emit(k,&a,1);}
static void uniform4(I k,F a,F b,F c,F d){emit(k,(F[]){a,b,c,d},4);}
#define VF(dim) static void spUniform##dim##fv(I k,int n,F*v){emit(k,v,dim);}
VF(1) VF(2) VF(3) VF(4)
#define MF(dim) static void spUniformMatrix##dim##fv(I k,int n,int t,F*v){emit(k,v,dim*dim);}
MF(2) MF(3) MF(4)
static void spGetUniformiv(U p,I i,I*v){memcpy(v,store[i],4);}
static void spGetUniformfv(U p,I i,F*v){memcpy(v,store[i],4*len(srcType[i]));}
// GENERATED
static void setup(int count){
 memset(shadow[prog],0,sizeof shadow[prog]);memset(GPU,0,sizeof GPU);
 memset(store,0,sizeof store);programs[prog]=(Program){.role=0,.mean=1};
 for(int i=0;i<72;i++)srcType[i]=i==0?GL_FLOAT:i==1?GL_FLOAT_VEC4:i==2?GL_SAMPLER_2D:i==3?GL_INT:i==4?GL_FLOAT_MAT4:i==5?GL_FLOAT_VEC4:i<30?GL_FLOAT_VEC4:1+(i%10);
 for(int f=0;f<=FAMILIES;f++){
   Copy *c=bank[prog].copies[f];if(!c)c=bank[prog].copies[f]=malloc(sizeof *c);
   memset(c,0,sizeof *c);
   for(int j=0;j<count;j++){
     I src=(j+f)%count,target=j;if(f==12 && src==5)src=67;
     U type=srcType[src];
     // MAP
   }
 }
}
static void change(U i,U n){
 U t=srcType[i],k=len(t);U data[64*16]={0};
 for(int j=0;j<n*k;j++)data[j]=rand24()&15;
 if(t==GL_BOOL)data[0]&=1;
 if(!cache19_uniform(i,n,(t==GL_SAMPLER_2D||t==GL_BOOL)?GL_INT:t,k,data))
  for(int j=0;j<n;j++)memcpy(store[i+j],data+j*k,4*k);
}
int main(int argc,char **argv){
 out=fopen(argv[1],"wb");assert(out);
 int sizes[]={6,29,64};
 for(int a=0;a<3;a++){
   int n=sizes[a];
   for(int step=0;step<20000;step++){
     if(!(step%2301))setup(n);
     trial19=step%37==3?3:0;check_k=step%71==5;
     l8_active=step%5==0;opt19=l8_active && step%17!=0&&!check_k;cache_ok=step%499!=0;opt19&=cache_ok;
     if(!(step%187))cache19_uniform(4,0,0,0,NULL);
     if(!(step%29)&&n>=29)change(6,23);
     if(!(step%3))change(2+rand24()%(n-2),1);
     if(!(step%7))change(2,1);
     if(!(step%5))change(4,1);
     if(!(step%9))programs[prog].current=(int)(rand24()%8);
     if(!(step%11))programs[prog].prev.rgb[0]=(F)(rand24()%30);
     family=rand24()%(FAMILIES+1);Copy *c=bank[prog].copies[family];
     fwrite(&step,4,1,out);sync24test(prog,family,c);
     for(int j=0;j<n;j++){
       int s=c->map[j].src;F role=programs[prog].current;
       const void *want=s==0?(void*)&role:s==1?(void*)&programs[prog].prev:(void*)store[s];
       assert(!memcmp(GPU[family][j],want,4*len(srcType[s])));
     }
     assert(!bad19&&!cache_faults);
   }
 }
 fclose(out);out=NULL;
 printf("test draws=60000 slots=%llu writes=%u\n",visited,writes);
 trial19=check_k=edge_bench=0;cache_ok=1;opt19=l8_active=0;
 for(int a=0;a<2;a++){
   int n=sizes[a];setup(n);visited=0;writes=0;
   for(int j=2;j<n;j++)change(j,1);
   clock_t start=clock();
   for(int j=0;j<500000;j++){
     if(!(j%3))change(4,1);
     if(!(j%11))change(5,1);
     if(n==29 && !(j%81))change(6,23);
     family=(j/2)%4;programs[prog].current=(j/3)%5;
     sync24test(prog,family,bank[prog].copies[family]);
   }
   printf("width=%d slots=%llu writes=%u ms=%.2f\n",n,visited,writes,(clock()-start)*1000./CLOCKS_PER_SEC);
 }
}
