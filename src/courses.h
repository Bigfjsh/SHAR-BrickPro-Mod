// Classify once on upload. Mortar, siding and tiles have long horizontal
// transitions, often several rows apart. No draw-time neighbourhood filter.
static unsigned masonry(const unsigned char *base,int w,int h,int stride,const float *rgb){
    if(rgb[1]>rgb[0]+.035f && rgb[1]>rgb[2]+.020f)return 0;
    int edges[512]={0},bright=0,dark=0,chroma=0,valid=0;
    for(int y=0;y<h;y++){
        int up=0,down=0,magnitude=0;
        int prior=y>0?y-1:h-1;
        for(int sx=0;sx<32;sx++){
            int x=((sx*2+1)*w)/64;
            const unsigned char *p=base+(y*w+x)*stride;
            const unsigned char *a=base+(prior*w+x)*stride;
            if(stride==4 && (p[3]<160 || a[3]<160))continue;
            valid++;
            int c=(p[0]+2*p[1]+p[2])/4;
            int d=c-(a[0]+2*a[1]+a[2])/4;
            up+=d>=6;down+=d<=-6;magnitude+=abs(d);
            bright+=c>175;dark+=c<95;
            chroma+=abs(p[0]-p[1])+abs(p[2]-p[1])>100;
        }
        if((up>=19 || down>=19) && magnitude>=32*8)edges[y]=1;
    }
    if(valid<28*h)return 0;
    int per=0,runs=0;
    for(int y=0;y<h;y++)if(edges[y] && (!y || !edges[y-1]))runs++;
    if(runs>=2){
        for(int shift=4;shift<=h/2;shift++){
            if(h%shift)continue;
            int hits=0;
            for(int y=0;y<h;y++)if(edges[y] && (!y || !edges[y-1])){
                int j=(y+shift)%h;
                hits+=edges[j] || edges[(j+1)%h] || edges[(j+h-1)%h];
            }
            if(hits>per)per=hits;
        }
        if(per>=2 || runs>=4)return 1;
    }
    if(bright>valid/9 && dark>valid/12 && chroma>valid/18)return 2;
    return 0;
}
