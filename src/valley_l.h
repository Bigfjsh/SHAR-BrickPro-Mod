static int valley_day, valley_seen;
static void valley_upload(unsigned k,int w){
    int state=0;
    if(w==128){
        switch(k){
        case 0x89d77832u:case 0x64552530u:case 0xaf82eb9fu:case 0x9cc8e7edu:state=1;break;
        case 0xc4adf29bu:case 0x3d15dba0u:case 0x17654e4du:case 0xcd85c7e7u:
        case 0xe32d295bu:case 0xd4e5caf1u:case 0x6a188c37u:case 0xb0afb4e8u:
        case 0x65ca8b7bu:case 0x276d1bedu:case 0x9b52d14du:case 0x9962d816u:
        case 0xb2d4da19u:case 0x9bf294dcu:case 0x25185723u:case 0xd0eec116u:state=-1;break;
        }
    }else if(w==256){
        if(k==0x894adc40u||k==0x8a675ba6u)state=1;
        else if(k==0x76fd0089u||k==0x9c9dc91fu||k==0x3091c53du||k==0xd045fd0cu)state=-1;
    }
    if(state && valley_day!=(state==1)){
        valley_day=state==1;valley_seen=0;
        note("CP04L terrain day=%d key=%08x\n",valley_day,k);
    }
}
static int valley_rural(unsigned k){
    return valley_day && (k==0x395a27bcu||k==0x000a2c24u||k==0x85a5e3dbu||k==0x9e25aadbu);
}
