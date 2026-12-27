// Match decoded texture content once, not GL handles or the screen position.
// Ignore alpha and accept RGB/BGR and either row order. Unknown images use L.
enum { MAT_NONE, MAT_PLASTER, MAT_WALL, MAT_TILES, MAT_AUTO, MAT_GLASS, MAT_BARK, MAT_SHADOW, MAT_ROAD, MAT_CEDAR, MAT_PICKET, MAT_HEDGE, MAT_BLOCK, MAT_PALEBLOCK, MAT_COBBLE, MAT_WALK, MAT_CORNER, MAT_SAGE, MAT_BUTTER, MAT_LAWN, MAT_LEAVES, MAT_SKY3, MAT_SHOP_GREEN, MAT_SHOP_ORANGE, MAT_SHOP_CREAM, MAT_SHOP_BLUE, MAT_SHOP_PURPLE, MAT_CAFE_PLUM, MAT_CAFE_SEA, MAT_SKY6, MAT_LANES, MAT_BARRIER, MAT_AWNING, MAT_SPRING, MAT_ENTRY, MAT_PAVING, MAT_WHITE, MAT_PEACH, MAT_ROSE, MAT_OAKDOOR, MAT_REDDOOR, MAT_NUTROOF, MAT_LILACROOF, MAT_FRAME, MAT_PANE, MAT_VIOLET, MAT_AQUA, MAT_CREAM, MAT_BLUSH, MAT_DINER, MAT_DINER_ROOF, MAT_DAY_CROSS, MAT_FAMILY, MAT_TRAFFIC, MAT_HUB, MAT_FIR, MAT_FIR_FAR, MAT_PINE_LINE, MAT_HYDRANT, MAT_LAMP, MAT_LAMP_HEAD, MAT_CAST, MAT_POLE, MAT_RACK_TRUCK, MAT_CARGO_GLASS, MAT_SUN, MAT_SUN_GLOW, MAT_BOOTH, MAT_POSTBOX, MAT_NAMEPLATE, MAT_BENCH, MAT_BINS, MAT_SLATS, MAT_SHAFT, MAT_EYE, MAT_STOP, MAT_SIGNAL, MAT_VENDING, MAT_GAS_SIGN,
       MAT_CONCRETE, MAT_STAIRS, MAT_SHAFT_JOINT, MAT_SHAFT_SIGN,
       MAT_IRONWORK, MAT_PLANKS, MAT_FLOWERS, MAT_EQUIPMENT, MAT_PAINTED, MAT_ARTWORK, MAT_HAUNTED,
       MAT_SHACK_DOOR, MAT_SHACK_WINDOW, MAT_DIRT_PATH,
       MAT_BRONZE, MAT_SQUARE, MAT_GROVE, MAT_SOFA, MAT_ROOM, MAT_FABRIC, MAT_COUNT };
_Static_assert(MAT_CONCRETE==79 && MAT_SHAFT_JOINT==81 && MAT_HAUNTED==89 && MAT_SHACK_DOOR==90 && MAT_DIRT_PATH==92 && MAT_BRONZE==93 && MAT_FABRIC==98,"style ids");
static unsigned char kind[8192];
static unsigned rgbkeys[8192];
static unsigned char pigment[8192][3];
static int hits[MAT_COUNT],visible[MAT_COUNT];
static unsigned classify_image(const unsigned char *data,int w,int h,int stride){
    static const struct { unsigned key; unsigned short w,h; unsigned char kind,rgb[3]; } keys[]={
#include "keys.inc"
    };
    unsigned key=(unsigned)(w*4096+h);
    for(int i=0;i<32;i++){
        int x=(i*71+31)%w,y=(i*37+11)%h;
        const unsigned char *p=data+(y*w+x)*stride;
        key=(key^((p[0]+p[2])*256u+p[1]))*16777619u;
    }
    rgbkeys[currentTex]=key;
    // Raw character swatches are shared. This is only a candidate until
    // the unlit draw, strip size and unwrapped UV island also agree.
    if(w==64 && h==64){
        if(key==0x2c473f98u || key==0xb95a9c8eu)return MAT_SHAFT;
        // The sparse key alone cannot tell a white particle from an eye.
        // Require the small black pupil, an opaque texture and white sclera.
        if(key==0x7b8d2820u || key==0xe682bbf8u || key==0x3136e656u ||
           key==0x0598d4fbu || key==0xb9c72458u || key==0x17e85110u ||
           key==0xafa37ae0u || key==0xaba44eb8u || key==0x78d94615u ||
           key==0x5dd93a28u || key==0x648e1070u){
            int black=0,white=0;
            for(int i=0;i<4096;i++){
                const unsigned char *p=data+i*stride;
                if(stride==4 && p[3]!=255)return MAT_NONE;
                if(!(p[0]|p[1]|p[2])){
                    if((i%64)<26 || (i%64)>37 || i/64<26 || i/64>37)return MAT_NONE;
                    black++;
                }
                if((p[0]&p[1]&p[2])==255)white++;
            }
            if(black>=10 && black<=32 && white>=200)return MAT_EYE;
        }
    }
    int lo=0,hi=(int)(sizeof(keys)/sizeof(keys[0]));
    while(lo<hi){
        int mid=(lo+hi)/2;
        if(keys[mid].key<key)lo=mid+1;
        else if(keys[mid].key>key)hi=mid;
        else if(keys[mid].w==w && keys[mid].h==h){
            memcpy(pigment[currentTex],keys[mid].rgb,3);
            return keys[mid].kind;
        }
        else break;
    }
    return MAT_NONE;
}
// cpMean.a less than 0 identifies a catalogued material. The game's fragment
// already performed alpha testing. Use the original UVs and leave alpha alone
// for any translucent draw, including the driver's windshield.
static const char *style_tail=
    // Static meshes have vertex colours instead of usable normals. Use the
    // same 21.5% shadow step as actors and a small ambient range for night.
    "\nfloat inkLight(float sun){return .785+.215*smoothstep(.406,.50,sun);}"
    "\nvoid main(){cpSample=texture2D(tex,tc);baseMain();if(abs(cpClass)>2.5)gl_FragColor.rgb*=.785+.215*smoothstep(-.19,-.055,csec.a);"
    " if(cpMean.a>=0.0){gl_FragColor.rgb=mix(gl_FragColor.rgb,cpMean.rgb*cpri.rgb,cpMean.a);"
    " if(cpClass>0.5)gl_FragColor.a=cpClass>1.5?0.0:1.0; return;}"
    // Private draw keys 100..111 retain the pre-existing mean for rejected
    // switch candidates. Only local switch vertices carry a nonzero tag.
    // The L4/L7 additive quad must be black outside the disc. L6 uses
    // source alpha instead and keeps the game's coverage and edge fade.
    " if(cpMean.a== -112.){"
    "  vec2 q=fract(tc)-.5;float r=dot(q,q);"
    "  gl_FragColor.rgb=vec3(.83,.73,.49)*(1.-smoothstep(.181,.195,r))*cpri.rgb;return;}"
    " if(cpMean.a== -113.){gl_FragColor.rgb=vec3(.99,.931,.728)*cpri.rgb;return;}"
    " if(cpMean.a<=-100. && cpMean.a>=-111.){"
    "  float t=csec.a;"
    "  if(t<.99 && cpClass==0.)return;"
    "  if(t<.99)gl_FragColor.rgb=mix(gl_FragColor.rgb,cpMean.rgb*cpri.rgb,cpMean.a>-104.?.55:cpMean.a>-108.?.21:.10);"
    "  else{vec3 c=t<1.5?vec3(.54,.82,.98):t<2.5?vec3(.23,.38,.54):t<3.5?vec3(.105,.143,.215):vec3(.16,.52,.60);"
    "   gl_FragColor.rgb=c*(.68+.32*step(.48,cpri.g));}"
    "  if(cpClass>0.)gl_FragColor.a=t<.99?1.:.62;return;}"
    " if(cpMean.a== -99.){gl_FragColor.rgb=cpMean.rgb;return;}"
    " vec3 raw=cpSample.rgb;"
    " float id=-cpMean.a;"
    " vec3 color;"
    " bool cel=cpMean.b>.5;"
    // Wall panels often have no normals. Reciprocal depth is affine on a plane.
    // Scale the horizontal slope to the actual viewport before thresholding.
    " highp float face=1.;"
    " if(cpMean.g>1.){"
    "\n#ifdef GL_OES_standard_derivatives\n"
    " highp float z=gl_FragCoord.w;"
    " face=.785+.215*smoothstep(-.52,-.23,dFdx(z)*cpMean.g/max(z,.00001));"
    "\n#endif\n"
    " }"
    // Known hedge, lawn and foliage draws bypass the long prop and vehicle paths.
    " if(id==11.){"
    "  float shade=smoothstep(.12,.78,cpri.r);"
    // Residential hedges. A solid emerald crown with a darker green face.
    "  color=mix(vec3(.052,.226,.141),vec3(.047,.491,.201),shade);"
    "  if(cel)color*=inkLight(cpri.g);"
    "  if(cpMean.r>0.)color*=1.-.77*raw.g;"
    "  gl_FragColor.rgb=color*face;if(cpClass>0.5)gl_FragColor.a=.62;return;}"
    " if(id==19.||id==20.){if(id==19.){"
    "  float day=smoothstep(.065,.91,cpri.g);"
    "  color=mix(vec3(.030,.206,.172),vec3(.022,.616,.272),day);"
    // L7 only. Sample the M42 ramp at two fixed light levels, darken and cool it before ink.
    "  if(cpMean.g>.5)color=mix(vec3(.056,.225,.153),vec3(.111,.351,.238),smoothstep(.47,.55,day));"
    "  else if(cel)color=mix(vec3(.035,.301,.207),vec3(.211,.578,.354),day)*inkLight(day);"
    "  else color+=vec3(.072,.133,.062)*(raw.g-.45);"
    "  if(cpMean.r>0.)color*=1.-.71*raw.r;"
    " }else{"
    // Only known foliage images may choose the canopy palette. Preserve alpha
    // and non-green texels in mixed branch and trunk atlases. Leaf-only
    // textures use a separate spring palette including their brown pixels.
    // Use vertex lighting for broad tiers. No needle texture on close boughs.
    // Only the distant billboard contains a trunk. Alpha comes from baseMain.
    "  if(cpMean.r>1.5){"
    "   float sun=dot(cpri.rgb,vec3(.30,.57,.13));"
    "   float tier=cpMean.r>3.5?smoothstep(.226,.252,raw.g):"
    "       (cpMean.r>2.5?smoothstep(.173,.207,raw.g):smoothstep(.49,.54,sun));"
    // The distant stand sits directly behind teal roofs. Keep the whole
    // silhouette darker than the shingles, with two values within each stand.
    "   if(cpMean.g>.5)color=mix(vec3(.044,.292,.265),vec3(.091,.438,.373),tier);"
    "   else if(cpMean.r>3.5)color=mix(vec3(.034,.190,.184),vec3(.046,.282,.248),tier);"
    "   else color=mix(vec3(.035,.218,.212),vec3(.059,.343,.298),tier);"
    "   if(cpMean.r==3. && raw.r>raw.g)color=vec3(.352,.212,.119);"
    "   color*=mix(vec3(.46,.54,.69),vec3(1.),smoothstep(.06,.29,sun));"
    "  }else{"
    "  float leaf=smoothstep(.012,.084,min(raw.g-raw.r,raw.g-raw.b));"
    "  float day=smoothstep(.052,.87,cpri.g);"
    "  vec3 tint=mix(vec3(.016,.234,.169),vec3(.034,.401,.218),smoothstep(.253,.43,raw.g));"
    "  if(cpMean.r>.5){"
    "   leaf=1.;"
    "   tint=mix(vec3(.196,.447,.133),vec3(.333,.616,.183),smoothstep(.31,.43,raw.g));"
    "  }"
    "  color=mix(gl_FragColor.rgb,tint*(cel?(.69+.31*day)*inkLight(day):.47+.53*day),leaf);"
    "  }"
    " }"
    "  gl_FragColor.rgb=color*face;if(cpClass>0.5)gl_FragColor.a=.62;return;}"
    // Combining the face and light tests before multiplication avoids
    // stacking two 21.5 percent shadows on the same wall.
    // 58..62. Keep each texture's seams, flatten the cylindrical highlight.
    // Only the pale transparent parts of the rack panel carry the blue streaks.
    // Keep the original decal, antialiased edges, blend mode and fragment alpha.
    // Sun and additive lens texture have different blend modes. Never
    // replace alpha on the lens, or multiply its black surround by a tint.
    " if(id==74.){if(cpClass>0.)gl_FragColor.a=.125;return;}"
    " if(id==73. || id==81. || id==82.){"
    "  vec2 p=abs(vec2(tc.x,abs(tc.y-.5))-vec2(.468,1.278));"
    "  if(p.x<.021 && p.y<.022){"
    "   float lit=dot(cpri.rgb,vec3(.32,.55,.13));"
    "   gl_FragColor=vec4(mix(vec3(.229,.246,.316),vec3(.419,.465,.579),smoothstep(.469,.508,lit))"
    "     *mix(vec3(.59,.62,.82),vec3(1.),smoothstep(.10,.29,lit)),.62);"
    "  }else {gl_FragColor.rgb=mix(gl_FragColor.rgb,cpMean.rgb*cpri.rgb,id==81.?.21:id==82.?.10:.55);gl_FragColor.a=1.;}"
    "  return;}"
    // Door and window are entire wall sheets. Preserve the framing in
    // texture space, including the door skirt extending below UV zero.
    " if(id>=90.&&id<93.){"
    "  float s=dot(cpri.rgb,vec3(.32,.55,.13));"
    "  if(id==92.){"
    "   float light=smoothstep(.413,.453,s);"
    "   color=cpMean.g>.5?mix(vec3(.302,.229,.256),vec3(.435,.344,.351),light):"
    "     mix(vec3(.482,.373,.323),vec3(.612,.503,.405),light);"
    "  }else{"
    "   bool door=id==90.;"
    "   vec2 u=vec2(fract(tc.x),cpMean.r>.5?tc.y:1.-tc.y);"
    "   vec2 p=abs(vec2(u.x-.5,door?max(u.y,0.):fract(u.y)-.394));"
    "   vec3 ink=vec3(.19,.105,.128);"
    "   color=mix(vec3(.626,.376,.206),vec3(.72,.46,.269),step(.47,s));"
    "   float k=abs(fract(8.*u.x+.014)-.5);"
    "   bool night=cpMean.b>1.5;"
    "   if(night)color=mix(vec3(.349,.248,.304),vec3(.536,.362,.338),step(.47,s));"
    "   float width=.026;"
    "\n#ifdef GL_OES_standard_derivatives\n"
    "   width=clamp(fwidth(u.x)*4.,.026,.14);"
    "\n#endif\n"
    "   color*=1.-.45*smoothstep(.457-width,.457+width,k);"
    "   if(p.x<.208&&p.y<(door?.541:.15)){"
    "    color=ink;"
    "    if(door){"
    "     if(p.x<.179&&p.y<.505)color=vec3(.848,.594,.333);"
    "     if(p.x<.145&&p.y<.47)color=ink;"
    "     if(p.x<.128&&p.y<.45)color=vec3(.558,.234,.155);"
    "     if(distance(u,vec2(.407,.222))<.022)color=vec3(.98,.771,.332);"
    "    }else if(p.x<.174&&p.y<.115&&p.x>.015&&p.y>.014)color=night?vec3(.94,.752,.468):vec3(.53,.759,.787);"
    "   }"
    "   color*=face;"
    "  }"
    "  gl_FragColor=vec4(color,.62);return;}"
    // M42: target the original texture, never the final framebuffer.
    // 81/82 are private mailbox fallbacks handled above. Keep the alpha
    // tested silhouette, vertex alpha and blending on flowers and railings.
    " if(id>78.5){"
    "  float v=dot(raw,vec3(.30,.59,.11));"
    "  float sun=dot(cpri.rgb,vec3(.32,.55,.13));"
    "  float band=smoothstep(.306,.358,sun);"
    "  if(id==114.)color=raw;"
    "  else if(id==93.)color=mix(vec3(.54,.33,.10),vec3(.88,.65,.21),smoothstep(.51,.55,v));"
    "  else if(id==94.)color=raw.g>raw.r+.03?vec3(.17,.39,.22):vec3(.59,.55,.48)*(.79+.21*smoothstep(.41,.435,v));"
    "  else if(id==95.)color=mix(vec3(.105,.291,.164),vec3(.275,.485,.207),smoothstep(.299,.34,v));"
    "  else if(id==96.)color=mix(vec3(.39,.096,.085),vec3(.61,.183,.122),smoothstep(.20,.22,v));"
    "  else if(id==97.)color=vec3(.933,.629,.714)*(.84+.16*smoothstep(.64,.68,v));"
    "  else if(id<80.5){"
    "   color=vec3(.671,.666,.694)*(.975+.025*smoothstep(.516,.668,v));"
    "   if(id>79.5)color*=.62+.38*smoothstep(.365,.487,v);"
    "   else color*=.79+.21*smoothstep(.328,.429,v);"
    "  }else if(id<83.5 && cpMean.r>.5){"
    "   vec3 dark=cpMean.r>1.5?vec3(.121,.143,.238):vec3(.18,.213,.272);"
    "   vec3 wire=cpMean.r>1.5?vec3(.37,.431,.589):vec3(.514,.58,.646);"
    "   gl_FragColor.rgb=mix(dark,wire,step(.568,v));return;"
    "  }else if(id<83.5){"
    "   color=mix(vec3(.182,.201,.254),vec3(.365,.411,.461),smoothstep(.32,.384,v));"
    "   if(v>.506)color=vec3(.51,.552,.591);"
    "   if(raw.r>raw.g+.072)color=vec3(.465,.252,.321);"
    "  }else if(id<84.5){"
    "   color=mix(vec3(.225,.105,.072),vec3(.663,.329,.165),smoothstep(.117,.194,v));"
    "   color*=.805+.195*smoothstep(.27,.315,v);"
    "  }else if(id<85.5){"
    "   color=raw.g>raw.r?vec3(.157,.469,.212):"
    "     (raw.b>.42?vec3(.988,.942,.809):(raw.g>.39?vec3(1.,.76,.158):vec3(.819,.22,.11)));"
    "   color*=.73+.27*smoothstep(.23,.316,v);"
    "  }else if(id<86.5){"
    "   color=mix(vec3(.18,.20,.248),vec3(.39,.44,.501),smoothstep(.209,.26,v));"
    "   color=mix(color,vec3(.652,.696,.734),smoothstep(.493,.542,v));"
    "  }else if(id<87.5||id==98.){"
    // Multi-colour trim: keep hue boundaries and thin seams. Compress baked gradients.
    "   float shade=.13+.19*smoothstep(.17,.225,v)+.19*smoothstep(.372,.432,v)"
    "     +.18*smoothstep(.566,.616,v)+.155*smoothstep(.758,.82,v);"
    "   color=raw*mix(1.,shade/max(v,.12),.64);"
    "  }else if(id<88.5){color=raw;}"
    "  else{color=mix(vec3(.119,.215,.224),vec3(.217,.393,.383),smoothstep(.318,.385,v));}"
    "  color*=mix(vec3(.53,.58,.751),vec3(1.),smoothstep(.064,.285,sun));"
    "  gl_FragColor.rgb=color*min(face,.785+.215*band);"
    "  if(cpClass>0.5)gl_FragColor.a=.62;return;"
    " }"
    " if(id>64.5 && id<66.5){"
    "  if(id>65.5){gl_FragColor.rgb=vec3(0.);return;}"
    "  vec2 q=fract(tc)-.5;float r=dot(q,q);"
    "  float core=1.-smoothstep(.097,.109,r);"
    "  float halo=.18*(1.-smoothstep(.097,.205,r));"
    "  gl_FragColor=vec4(mix(vec3(1.,.585,.368),vec3(.979,.890,.624),core),max(core,halo)*cpri.a);return;"
    " }else if(id>66.5){"
    "  float sun=dot(cpri.rgb,vec3(.32,.55,.13));"
    "  float value=dot(raw,vec3(.30,.59,.11));"
    "  float light=.785+.215*smoothstep(.305,.352,sun);"
    // Keep the original lettering, signal lens colours and vending keypad.
    "  if(id>77.5){color=raw;}"
    "  else if(id>76.5){color=raw; if(raw.b-raw.r>.21 && value>.20)color=vec3(.31,.38,.676);}"
    "  else if(id>75.5){color=raw; if(min(raw.r,raw.g)-raw.b>.43 && abs(raw.r-raw.g)<.041)color=vec3(.933,.716,.124);}"
    "  else if(id>74.5){color=mix(vec3(.815,.155,.16),vec3(.965,.952,.877),smoothstep(.32,.79,raw.g));}"
    "  else if(id<67.5){"
    "   bool pane=raw.b-raw.r>.205 && value>.452;"
    "   color=pane?vec3(.396,.752,.802):mix(vec3(.30,.344,.439),vec3(.615,.676,.748),step(.512,value));"
    "   if(raw.b-raw.r>.195 && !pane)color=vec3(.181,.26,.584);"
    "   if(value>.838 || value<.14)color=raw;"
    "  }else if(id<68.5){"
    "   color=vec3(.285,.455,.765)*(.77+.23*smoothstep(.378,.418,value));"
    "   if(value<.205)color=vec3(.139,.174,.306);"
    "  }else if(id<69.5){"
    // Nameplates have a yellow or chalk-white inscription and a coloured body.
    "   bool letters=(raw.g-raw.b>.148 && raw.g>.41) || min(raw.b,raw.g)>.57;"
    "   color=raw.b>raw.g+.085?vec3(.87,.36,.641):(raw.g>raw.r?vec3(.284,.551,.493):vec3(.85,.367,.207));"
    "   if(letters || value<.19)color=raw;"
    "  }else if(id<70.5){"
    "   color=raw.r>.61?vec3(.787,.481,.166):vec3(.574,.32,.145);"
    "  }else if(id<71.5){"
    "   color=raw.g>raw.r?(raw.b>raw.g?vec3(.254,.349,.615):vec3(.068,.605,.51)):"
    "      (raw.g>.43?vec3(.932,.67,.147):vec3(.638,.241,.213));"
    "   if(value<.155)color*=.62;"
    "  }else{"
    "   color=raw.r>raw.g?(raw.b>raw.r?vec3(.512,.252,.524):vec3(.68,.366,.274)):vec3(.354,.462,.542);"
    "   color*=.618+.382*smoothstep(.314,.369,value);"
    "  }"
    "  color*=light*mix(vec3(.49,.56,.73),vec3(1.),smoothstep(.081,.302,sun));"
    " }else if(id>63.5){"
    "  float clearPart=1.-smoothstep(.404,.49,cpSample.a);"
    "  gl_FragColor.rgb=mix(gl_FragColor.rgb,vec3(.341,.619,.689),clearPart);return;"
    " }else if(id>57.5){"
    "  float sun=dot(cpri.rgb,vec3(.32,.55,.13));"
    "  float v=dot(raw,vec3(.333));"
    "  float band=1.;"
    "  if(id<58.5){"
    "   color=vec3(.86,.232,.177);band=smoothstep(.348,.364,v);"
    "   color*=.54+.46*smoothstep(.206,.236,v);"
    "  }else if(id<59.5){"
    "   color=vec3(.48,.56,.706);band=smoothstep(.614,.636,v);"
    "  }else if(id<60.5){"
    "   bool brass=raw.r>raw.g;"
    "   color=brass?vec3(.743,.39,.164):vec3(.156,.48,.484);"
    "   band=smoothstep(.327,.344,v);"
    "   if(v>.48 || v<.187)color=raw;"
    "  }else if(id<61.5){"
    "   bool green=raw.g>raw.r;"
    "   color=green?vec3(.227,.46,.42):(raw.b<.105?vec3(.68,.347,.161):vec3(.545,.25,.325));"
    "   float cut=green?.351:(raw.b<.105?.222:.305);"
    "   band=smoothstep(cut-.008,cut+.008,v);"
    "   if(v>.55)color=raw;"
    "  }else{"
    "   color=raw.b>.49?vec3(.59,.605,.66):vec3(.555,.346,.185);"
    "   band=smoothstep(.261,.278,v);"
    "  }"
    "  color*=mix(vec3(.48,.52,.68),vec3(1.),smoothstep(.092,.46,sun));"
    "  color*=.745+.255*min(band,smoothstep(.326,.375,sun));"
    " }else if(id<1.5){"
    "  float glass=smoothstep(.060,.135,raw.b-raw.r);"
    "  float wall=smoothstep(.49,.765,raw.r)*(1.0-glass);"
    "  vec2 q=fract(tc)*64.0;"
    "  float row=floor(q.y/3.0);"
    "  float u=q.x+mod(row,2.0)*3.0;"
    "  float mark=1.0-step(3.0,mod(floor(u/7.0)*7.0+row*11.0+mod(row*row,7.0),31.0));"
    "  float mortar=1.0-smoothstep(.20,.61,mod(q.y,3.0));"
    "  mortar=max(mortar, (1.0-smoothstep(.20,.5,mod(u,7.0)))*.65);"
    "  vec3 paint=(cel?vec3(.887,.635,.472):vec3(.985,.717,.424))-vec3(.143,.141,.104)*mark*mortar;"
    "  paint-=vec3(.05,.065,.042)*(1.0-smoothstep(.838,.89,raw.r));"
    "  if(cel)face=min(face,.785+.215*smoothstep(.425,.464,dot(cpri.rgb,vec3(.47,.39,.14))));"
    "  color=mix(vec3(.208,.086,.082),paint,wall);"
    "  color=mix(color,(cel?vec3(.301,.559,.527):vec3(.27,.733,.942)),glass*smoothstep(.29,.48,raw.b));"
    // wiggum_b has plaster, a recessed door and a brass handle in one atlas.
    // Reuse the same plaster shading as adjacent panels on both sides.
    "  if(cpMean.r>.5){"
    "   float outside=smoothstep(.011,.052,raw.g-raw.b)*smoothstep(.79,.88,raw.r);"
    "   float panel=smoothstep(.649,.776,raw.g);"
    "   float knob=smoothstep(.21,.43,raw.g-raw.b);"
    "   vec3 door=mix(vec3(.192,.094,.105),vec3(.584,.285,.191),panel);"
    "   color=mix(mix(door,paint,outside),vec3(.973,.709,.145),knob);"
    "  }"
    " }else if(id<3.5){"
    "  float grey=dot(raw,vec3(.299,.587,.114));"
    "  float sun=dot(cpri.rgb,vec3(.47,.39,.14));"
    "  color=mix(vec3(grey),raw,1.26)*(cel?vec3(inkLight(sun)):mix(vec3(.76),vec3(1.0),cpri.rgb));"
    // Two pane colours of the residential texture set. Blue clapboards
    // have similar red/green but less blue, so test full RGB distance.
    "  vec3 d1=abs(raw-vec3(.5294,.7451,.8745)),d2=abs(raw-vec3(.6667,.8235,.9137));"
    "  float delta=min(max(max(d1.r,d1.g),d1.b),max(max(d2.r,d2.g),d2.b));"
    "  float glass=1.0-smoothstep(.008,.030,delta);"
    "  float trim=1.0-smoothstep(.035,.095,distance(raw,vec3(.35,.57,.785)));"
    "  if(id<2.5)color=mix(color,vec3(.16,.205,.302),trim*.84);"
    // Retain original shingle lines, compress only the tile field.
    "  if(cel && id>2.5 && cpMean.r>=0.)color=mix(color,(cpMean.r>1.5?vec3(.79,.248,.184):cpMean.r>.5?vec3(.537,.323,.166):vec3(.205,.411,.404))*inkLight(sun),.63);"
    "  if(id==3. && cpMean.r>2.5)color=mix(vec3(.155,.19,.289),vec3(.309,.371,.504),smoothstep(.365,.411,grey))*inkLight(sun);"
    "  if(id<2.5)color=mix(color,(cel?vec3(.343,.607,.594):vec3(.27,.733,.942)),glass);"
    " }else if(id<4.5){"
    "  vec3 body=gl_FragColor.rgb;"
    "  float v=max(raw.r,max(raw.g,raw.b));"
    "  float bands=.114+.222*smoothstep(.21,.25,v)+.253*smoothstep(.375,.42,v)"
    "             +.174*smoothstep(.66,.703,v)+.167*smoothstep(.81,.86,v);"
    "  color=body*mix(1.0,bands/max(v,.065),.94);"
    // Never infer glass from blue paint. Body colour comes from the vehicle
    // texture and the draw tint. Only windsheild[t].bmp selects MAT_GLASS.
    "  float lamp=smoothstep(.25,.47,raw.g-raw.r)*smoothstep(.405,.55,raw.g)"
    "   *(1.0-smoothstep(.09,.185,abs(raw.b-raw.g)));"
    "  color=mix(color,vec3(.85,.929,.978),lamp);"
    // The family sedan has gradients and white glints baked into its pink paint.
    // Keep neutral trim, headlamps and deep collision marks from the original.
    // Half-wheel images use the left edge as their axis. Traffic atlases
    // contain a half wheel in a quarter-height tile at the same edge.
    "  float light=abs(cpClass)>2.5?smoothstep(.13,.177,csec.a):step(.786,raw.r);"
    "  if(cpMean.r>1.5){"
    "   vec2 p=vec2(tc.x,2.*(tc.y-.5));"
    "   if(cpMean.r>3.5){"
    // Glass truck: the half wheel is on the right. The door outline, grille,
    // flags, headlights and signals share this texture with the paint.
    "    vec2 uv=fract(tc);"
    "    p=(uv-vec2(.746,cpMean.g))*4.14;"
    "    if(p.x<-.018)p.x=2.;"
    "    float y=cpMean.g>.5?uv.y:1.-uv.y;"
    "    float shade=abs(cpClass)>2.5?light:smoothstep(.46,.53,cpri.g);"
    "    float blue=smoothstep(.063,.135,raw.b-raw.r)*smoothstep(.30,.46,raw.b);"
    "    vec3 coat=mix(vec3(.31,.475,.625),vec3(.492,.694,.836),shade);"
    "    if(y>.19 && y<.416 && uv.x>.526){"
    "     color=v<.39?vec3(.126,.155,.195):vec3(.653,.697,.76);"
    "     if(uv.x<.70)color=y<.327?vec3(.85,.937,.96):vec3(.926,.523,.15);"
    "    }else if(y>.5 && uv.x>.746)color=vec3(.113,.12,.157);"
    "    else color=mix(color,coat,blue);"
    "   }else if(cpMean.r>2.5){"
    "    p=4.*vec2(tc.x,tc.y-cpMean.g);"
    "    float cover=1.-smoothstep(.894,.969,cpSample.a);"
    "    cover*=smoothstep(.14,.245,v);"
    // Authored alpha 223 identifies the paint. Preserve the tint for all other
    // traffic and the grille, glass, lights and rim on these two atlases.
    "    vec3 enamel=cpri.rgb*mix(.433,.58,light);"
    "    if(cpMean.b>1.5){"
    "     vec3 coat=cpMean.b>3.5?mix(vec3(.54118,.00392,.01569),vec3(.56471,.06863,.01961),light):(cpMean.b>2.5?vec3(1.,.558,.222):vec3(.212,.661,.899));"
    "     enamel=coat*cpri.rgb*mix(.765,1.044,light);"
    "    }"
    "    color=mix(color,enamel,cover);"
    "   }"
    "   float r=dot(p,p);"
    "   if(r<1.){"
    "    vec3 rim=mix(vec3(.65,.691,.755),vec3(.386,.441,.515),smoothstep(.215,.246,r));"
    "    rim=mix(rim,vec3(.254,.305,.378),1.-smoothstep(.016,.035,r));"
    "    color=mix(rim,vec3(.113,.12,.157),smoothstep(.328,.372,r));"
    "   }"
    "  }else if(cpMean.r<0.){"
    "   vec3 paint=vec3(-1.-cpMean.r,cpMean.gb);"
    "   float lum=max(paint.r,max(paint.g,paint.b));"
    "   vec3 diff=raw*lum-paint*v;"
    "   float same=1.-smoothstep(.001,.008,dot(diff,diff));"
    "   same*=smoothstep(.43,.625,v/lum);"
    "   color=mix(color,paint*mix(.805,1.042,light),same);"
    "  }else if(cpMean.r>.5){"
    "   float pink=smoothstep(.025,.093,min(raw.r-raw.b,raw.b-raw.g))*smoothstep(.367,.532,raw.r);"
    "   vec3 rose=mix(vec3(.746,.299,.493),vec3(.953,.463,.702),light);"
    "   color=mix(color,rose,pink);"
    "  }"
    " }else if(id<5.5)color=vec3(.147,.408,.625);"
    " else if(id<6.5){"
    "  float tone=smoothstep(.28,.325,dot(raw,vec3(.299,.587,.114)));"
    "  color=mix(vec3(.308,.127,.067),vec3(.372,.164,.080),tone);"
    " }else if(id<7.5){"
    // Cut the tree silhouette before vertex alpha so distance fades survive.
    "  float a=gl_FragColor.a*.57;"
    "  if(cpMean.r>.5)a=.345*cpri.a*smoothstep(.262,.345,cpSample.a);"
    "  gl_FragColor=vec4(.043,.26,.159,a);return;}"
    // Draw lane markings directly from the
    // original filtered texture before the world tone curve or averaging.
    " else if(id<8.5){"
    "  float yellow=smoothstep(.052,.173,raw.r-raw.b)*smoothstep(.35,.52,raw.r);"
    "  float white=smoothstep(.434,.567,min(raw.r,min(raw.g,raw.b)))*(1.0-yellow);"
    "  gl_FragColor.rgb=mix(gl_FragColor.rgb,cpMean.rgb*cpri.rgb,.55);"
    "  float coverage=max(white,yellow);"
    // L1 has a unique violet source. Other map palettes (teal downtown, green at
    // sunset) use a slate base illuminated by the scene, never the grass LUT.
    "  bool day=cpMean.r<0.;"
    "  bool violet=day || (cpMean.b-cpMean.g>.084 && cpMean.r>cpMean.g);"
    "  if(violet)gl_FragColor.rgb=mix(vec3(.405,.369,.373),vec3(.55,.504,.473),smoothstep(.41,.55,cpri.g));"
    "  if(day){"
    "   vec3 grey=mix(vec3(.323,.323,.359),vec3(.46,.461,.475),smoothstep(.41,.55,cpri.g));"
    // Sparse short scuffs, anchored to static ground, fading to solid at 14 m.
    "   highp vec2 uv=csec.xy;"
    "   highp float h=fract(dot(floor(uv),vec2(.4137,.2693)));"
    "   vec2 p=fract(uv)-.21-.58*fract(vec2(3.71,7.57)*h);"
    "   p.y+=p.x*(h-.42)+.16*abs(p.x+.022);"
    "   p.x*=.14+.13*h;"
    "   float ink=1.-smoothstep(.000043,.00041,dot(p,p));"
    "   grey-=.078*ink*smoothstep(.07,.185,gl_FragCoord.w)*smoothstep(.16,.32,h);"
    "   gl_FragColor.rgb=grey;"
    "  }else if(!violet){"
    "   float light=dot(cpri.rgb,vec3(.35,.48,.17));"
    "   vec3 asphalt=mix(vec3(.111,.102,.191),vec3(.272,.277,.425),smoothstep(.1,.96,light));"
    "   asphalt+=vec3(.122,.019,-.026)*clamp(cpri.r-cpri.b,0.,1.);"
    "   gl_FragColor.rgb=asphalt+.139*clamp(raw.g-cpMean.g,-.12,.12);"
    "  }"
    "  vec3 stripe=yellow>white?vec3(1.0,.81,.065):vec3(.96,.956,.916);"
    "  if(!violet)stripe*=.48+.52*clamp(cpri.r,0.,1.);"
    "  color=mix(gl_FragColor.rgb,stripe,smoothstep(.10,.79,coverage));}"
    // The white pickets already include their own silhouette. Never replace
    // their alpha mask. The high opaque fence uses the grain in the B channel.
    " else if(id<10.5){"
    "  float sun=smoothstep(.09,.72,cpri.r);"
    "  bool cedar=id<9.5;"
    "  float u=fract(tc.x)*(cedar?8.:5.);"
    "  float board=step(.55,fract(floor(u)*.375));"
    "  float join=smoothstep(.452,.499,abs(fract(u)-.5));"
    "  vec3 wood=mix(vec3(.661,.445,.188),vec3(.569,.364,.135),board);"
    "  if(!cedar && cpMean.r>.5)wood=mix(vec3(.852,.858,.913),vec3(.814,.826,.881),board);"
    "  float ink=cedar && cpMean.r>0.?raw.b:join;"
    "  color=wood*mix(vec3(.53,.55,.651),vec3(1.),sun)*(1.-.65*ink);"
    " }else if(id<13.5){"
    // Grey foundation textures have four courses and two staggered blocks.
    // Preserve their UV layout while dropping blotchy bevels and highlights.
    "  vec2 q=tc*vec2(2.,4.);"
    "  q.x+=.5*mod(floor(q.y),2.);"
    "  vec2 joint=abs(fract(q)-.5);"
    "  float line=max(smoothstep(.449,.498,joint.x),smoothstep(.414,.496,joint.y));"
    "  float day=smoothstep(.05,.74,dot(cpri.rgb,vec3(.50,.35,.15)));"
    "  float pale=step(12.5,id);"
    "  color=mix(vec3(.177,.184,.285),vec3(.423,.451,.55),day);"
    "  color+=pale*(.041+.112*day);"
    "  if(cel)color=mix(vec3(.253,.252,.367),vec3(.433,.465,.556),day)*inkLight(day)+pale*(.05+.09*day);"
    "  color*=1.-.47*line;"
    " }else if(id<14.5){"
    // Shared L3/L6 pavers already have high red-minus-blue. Require both
    // bright paint and a larger blue deficit than the ochre stone itself.
    "  float yellow=smoothstep(.255,.386,raw.r-raw.b)*smoothstep(.556,.708,min(raw.r,raw.g));"
    "  float white=smoothstep(.513,.694,min(raw.r,min(raw.g,raw.b)));"
    // The two halves mirror at x=0. Other textures carry the crossing, STOP and parking.
    "  if(mod(cpMean.r,2.)>.5){"
    "   vec2 q=fract(tc)*128.;"
    "   yellow=1.-smoothstep(2.12,3.16,q.x);"
    "   white=(1.-smoothstep(1.35,2.36,abs(q.x-66.)))*(1.-smoothstep(13.,14.5,abs(mod(q.y,64.)-32.)));"
    "  }"
    "  float light=dot(cpri.rgb,vec3(.35,.48,.17));"
    "  vec3 road=mix(vec3(.158,.14,.224),vec3(.297,.274,.398),smoothstep(.12,.84,light));"
    "  road+=vec3(.074,.003,.012)*clamp(cpri.r-cpri.b,0.,1.);"
    "  if(cpMean.r>1.5 && cel)road=mix(vec3(.137,.180,.267),vec3(.189,.222,.312),smoothstep(.55,.70,light));"
    "  vec3 stripe=mix(vec3(.94,.931,.864),vec3(.98,.763,.116),yellow);"
    "  if(cpMean.r>1.5 && cel)stripe=mix(vec3(.77,.818,.921),vec3(.928,.791,.355),yellow);"
    "  color=mix(road,stripe*(.61+.39*clamp(cpri.r,0.,1.)),max(white,yellow));"
    " }else if(id<16.5){"
    // Four slabs per repeat. Preserve the stagger and curb without bevels.
    "  float day=smoothstep(.09,.86,dot(cpri.rgb,vec3(.37,.47,.16)));"
    "  vec3 slab=mix(vec3(.284,.263,.337),vec3(.822,.676,.501),.64*day+.36*smoothstep(.45,.57,day));"
    "  float line;"
    "  if(id<15.5){"
    "   vec2 q=fract(tc)*vec2(4.,2.);"
    "   q.y+=.5*mod(floor(q.x),2.);"
    "   vec2 seam=abs(fract(q)-.5);"
    "   vec2 aa=vec2(.014,.008);"
    "\n#ifdef GL_OES_standard_derivatives\n"
    "   aa=clamp(fwidth(tc)*vec2(2.,1.),aa,vec2(.088,.044));"
    "\n#endif\n"
    "   vec2 d=.5-seam;"
    "   vec2 w=vec2(.021,.0105);"
    "   vec2 joint=(1.-smoothstep(w-aa,w+aa,d))*min(vec2(1.),w/aa);"
    "   line=max(joint.x,joint.y);"
    "   if(cel){"
    "    float curb=1.-smoothstep(.21,.24,q.x);"
    "    line=max(line,(1.-smoothstep(.012,.035,abs(q.x-.225))));"
    "    line=max(line,curb*.42);"
    "   }else line=max(line,.63*(1.-smoothstep(.21,.265,q.x)));"
    "  }else{"
    "   float metal=1.-smoothstep(.276,.35,dot(raw,vec3(.299,.587,.114)));"
    "   line=metal*1.32;"
    "  }"
    // Keep large continuous gradients off the sidewalk. Only soften the shadow edge.
    // Sampled daylight #bbbdcc, muted #9c9090, moonlight #4670ad.
    "  if(cel){"
    "   vec3 cement=cpMean.r<.5?vec3(.733,.741,.800):cpMean.r<1.5?vec3(.278,.443,.679):vec3(.631,.59,.598);"
    "   slab=cement*(.882+.118*smoothstep(.393,.476,day));"
    "  }"
    "  color=slab*(1.-line*(cel?.39:.265));"
    " }else if(id<18.5){"
    // Two matching clapboard sets in the harbour. Retain the arched door
    // and window frames. Only recolour siding within these textures.
    "  float day=smoothstep(.04,.76,dot(cpri.rgb,vec3(.48,.36,.16)));"
    "  float siding=smoothstep(.23,.34,raw.g-raw.b)*smoothstep(-.01,.03,raw.g-raw.r);"
    "  vec3 pigment=id<17.5?vec3(.607,.672,.421):vec3(.961,.787,.374);"
    "  vec3 frame=mix(raw,vec3(.968,.893,.71),smoothstep(.48,.68,raw.b));"
    "  color=mix(frame,pigment,siding)*(.51+.49*day);"
    "  if(cel){color=mix(frame,pigment,siding);face=min(face,.785+.215*smoothstep(.42,.458,day+.25*cpMean.r));color*=1.-.15*cpMean.r;}"
    " }else if(id<21.5){"
    // L3 sunset. Original painted contours underneath the moving clouds.
    "  float cool=1.-smoothstep(.018,.116,raw.r-raw.g);"
    "  vec3 glow=mix(vec3(.79,.296,.421),vec3(.975,.475,.215),smoothstep(.60,1.,raw.r));"
    "  vec3 violet=mix(vec3(.46,.28,.699),vec3(.66,.309,.659),smoothstep(.38,.59,raw.g));"
    "  color=mix(glow,violet,cool);"
    "  color=mix(raw,color,smoothstep(.22,.35,raw.r));"
    // The shop atlases contain four panels, rotated on the facades.
    // Use the existing UVs for the doors and arched windows. The baked
    // specular highlights share the wall hue, so avoid sampling them.
    " }else if(id<26.5){"
    "  float day=smoothstep(.06,.90,dot(cpri.rgb,vec3(.47,.39,.14)));"
    "  vec3 wall=id<22.5?vec3(.622,.743,.548):id<23.5?vec3(.95,.544,.303):"
    "      id<24.5?vec3(.988,.823,.521):id<25.5?vec3(.397,.61,.78):vec3(.758,.474,.607);"
    "  vec3 frame=vec3(.221,.127,.155);"
    "  vec3 glass=vec3(.196,.317,.49);"
    "  float u=fract(tc.x)*4.;"
    "  float t=fract(u)*64.;"
    "  float x=abs(fract(tc.y)-.5)*64.;"
    "  float border=min(32.-x,min(t,64.-t));"
    "  color=wall*(.83+.17*smoothstep(1.8,2.9,border));"
    "  if(u<1.){color=raw;}"
    "  else if(u>=2.){"
    "   bool twin=id>25.5 && u<3.;"
    "   bool door=u>=3.;"
    "   float dx=twin?abs(x-14.):x;"
    "   float w=door?12.:twin?10.:18.;"
    "   float top=door?18.:14.+(twin?.047:.014)*dx*dx;"
    "   float side=min(w-dx,t-top);"
    "   float edge=door?side:min(side,(twin?65.:58.)-t);"
    "   float lit=min(edge-1.6,abs(t-(door?26.:34.))-1.15);"
    "   if(door)lit=min(lit,49.-t);"
    "   if(twin)lit=min(min(lit,47.-t),min(dx-.78,abs(t-24.)-.69));"
    "   vec3 fill=mix(frame,glass,smoothstep(-.45,.45,lit));"
    "   if(door && t>51.)fill=mix(frame,wall*.66,smoothstep(.5,1.5,min(10.-dx,dx-1.)));"
    "   color=mix(color,fill,smoothstep(-.46,.46,edge));"
    "  }"
    "  if(cel){face=min(face,.785+.215*smoothstep(.432,.462,day+.24*cpMean.r));color*=1.-.154*cpMean.r;}"
    "  else color*=.61+.23*day+.16*smoothstep(.43,.53,day);"
    // The cafe has two separate 64-pixel tile sets with baked gradients.
    // Keep frames, sills and cladding. Only the glass loses the bright streaks.
    " }else if(id<28.5){"
    "  bool plum=id<27.5;"
    "  float sun=smoothstep(.05,.88,dot(cpri.rgb,vec3(.47,.39,.14)));"
    "  float pane=smoothstep(plum?.515:.61,plum?.587:.74,raw.r);"
    "  vec3 wall=plum?vec3(.676,.348,.399):vec3(.423,.653,.629);"
    "  float trim=plum?smoothstep(.272,.34,raw.g):smoothstep(.558,.597,raw.g);"
    "  wall=mix(wall,vec3(.871,.599,.384),trim*(plum?.98:.36));"
    "  float coat=plum?smoothstep(.19,.306,raw.r):smoothstep(.337,.504,raw.g);"
    "  color=mix(vec3(.184,.103,.139),wall,coat);"
    "  color=mix(color,vec3(.204,.307,.481),pane);"
    "  if(cel){face=min(face,.785+.215*smoothstep(.432,.462,sun+.24*cpMean.r));color*=1.-.154*cpMean.r;}"
    "  else color*=.60+.27*sun+.13*smoothstep(.45,.54,sun);"
    " }else if(id<29.5){"
    // Night sky only. Keep the original star positions and source alpha.
    "  float band=smoothstep(.25,.545,raw.r);"
    "  vec3 sky=mix(vec3(.198,.129,.449),vec3(.345,.205,.492),band);"
    "  color=cel?mix(sky,raw,smoothstep(.305,.525,raw.g)):gl_FragColor.rgb;"
    " }else if(id<31.5){"
    // metalbarriera: recover the filtered diagonal pattern from the pigment.
    // Ignore the luminance, which carries the baked metal ridges.
    "  float stripe=smoothstep(.101,.39,raw.r-raw.b);"
    "  float sun=smoothstep(.27,.44,dot(cpri.rgb,vec3(.47,.39,.14)));"
    "  vec3 steel=mix(vec3(.293,.315,.438),vec3(.609,.657,.754),sun);"
    "  vec3 paint=mix(vec3(.849,.502,.092),vec3(1.,.787,.113),sun);"
    "  color=mix(steel,paint,stripe);"
    " }else if(id<32.5){"
    // The comic shop has four coloured panels. Keep the source stripe layout.
    "  float sun=dot(cpri.rgb,vec3(.47,.39,.14));"
    "  float red=smoothstep(.08,.24,raw.r-raw.g);"
    "  vec3 canvas=mix(vec3(.97,.83,.606),vec3(.84,.153,.229),red);"
    "  color=cel?canvas*(1.-.15*cpMean.r)*(.785+.215*smoothstep(.414,.447,sun+.16*cpMean.r)):gl_FragColor.rgb;"
    " }else if(id<35.5){"
    // opt_grass_path and driveway contain grey concrete with a thin grass edge.
    // Leave dirt driveways, public sidewalks and painted crossings separate.
    "  float sun=dot(cpri.rgb,vec3(.47,.39,.14));"
    "  float grass=smoothstep(.103,.189,raw.g-raw.b);"
    "  float shade=smoothstep(.245,.43,sun);"
    "  vec3 path=mix(vec3(.374,.382,.464),vec3(.686,.686,.701),shade);"
    "  vec3 turf=mix(vec3(.049,.272,.174),vec3(.211,.578,.354),shade);"
    "  color=mix(path,turf,grass);"
    " }else if(id>48.5){"
    // Krusty Burger. Separate lit canvas from terracotta roof with
    // the existing ribs, leaving door, signs and swatches untouched.
    "  float sun=dot(cpri.rgb,vec3(.47,.39,.14));"
    "  color=id<49.5?vec3(.977,.763,.571):vec3(.813,.302,.137);"
    "  face=min(face,.785+.215*smoothstep(.385,.412,sun+.18*cpMean.r));"
    "  color*=1.-.175*cpMean.r;"
    // Evergreen Terrace. Preserve the ink in the original atlases. Take
    // daylight from a broad ambient band, not the baked corner gradients.
    " }else{"
    "  float sun=dot(cpri.rgb,vec3(.47,.39,.14));"
    "  if(id<38.5){"
    "   float brick=1.-smoothstep(.610,.681,raw.g);"
    "   color=id<37.5?mix(vec3(.847,.633,.482),vec3(.588,.321,.243),brick):vec3(.747,.514,.509);"
    "  }else if(id<40.5){"
    "   float line=1.-smoothstep(id<39.5?.456:.247,id<39.5?.523:.293,raw.g);"
    "   color=(id<39.5?vec3(.749,.516,.358):vec3(.665,.312,.325))*(1.-.29*line);"
    "   if(raw.r<.441)color=vec3(.243,.125,.105);"
    "  }else if(id<42.5){"
    // Break the shingle grid into small staggered clusters.
    "   vec2 uv=fract(tc)*vec2(4.,8.);"
    "   float row=floor(uv.y);"
    "   float tile=floor(uv.x+.5*mod(row,2.));"
    "   float show=step(.67,fract(.41*tile+.73*row+.15));"
    "   float ink=1.-smoothstep(id<41.5?.289:.371,id<41.5?.313:.432,raw.g);"
    "   color=(id<41.5?vec3(.484,.301,.166):vec3(.563,.409,.627))*(1.-.41*ink*show);"
    "  }else if(id<43.5){"
    "   color=mix(vec3(.219,.118,.093),vec3(.355,.204,.139),smoothstep(.155,.184,raw.g));"
    "  }else if(id<44.5){"
    "   color=mix(vec3(.454,.721,.685),vec3(.702,.864,.826),smoothstep(.738,.795,raw.r));"
    "  }else{"
    // Limit the paint mask to clapboards on the four known sets. Door
    // panels, knobs, lamp housings and trim share some of these sheets.
    "   vec3 paint;float wall;"
    "   if(id<45.5){paint=vec3(.671,.666,.797);wall=step(.02,raw.b-raw.g)*step(0.,raw.g-raw.r)*step(raw.g-raw.r,.075);}"
    "   else if(id<46.5){paint=vec3(.486,.709,.739);wall=step(.109,raw.g-raw.r)*step(raw.b-raw.g,.087);}"
    "   else if(id<47.5){paint=vec3(.889,.772,.503);wall=step(.098,raw.g-raw.b)*step(abs(raw.g-raw.r),.066);}"
    "   else{paint=vec3(.837,.622,.591);wall=step(.026,raw.r-raw.g)*step(abs(raw.g-raw.b),.057)*step(.60,raw.g);}"
    "   color=mix(raw,paint,wall);"
    "  }"
    "  face=min(face,.785+.215*smoothstep(.237,.265,sun));color*=mix(vec3(.672,.701,.882),vec3(1.),smoothstep(.074,.119,sun));"
    " }"
    // Tiny pairs of graphite flecks. Fade subpixel marks before they alias.
    " if(cpMean.g==.5 && ((id>14.5 && id<16.5) || id>34.5)){"
    "  vec2 q=tc*(id>34.5?vec2(2.,3.):vec2(4.,4.));"
    "  float h=fract(dot(floor(q),vec2(.381,.627))+.23);"
    "  vec2 p=fract(q)-(.16+.68*fract(vec2(h*2.11,h*4.81)));"
    "  float fade=1.;"
    "\n#ifdef GL_OES_standard_derivatives\n"
    "  fade=1.-smoothstep(.024,.072,max(fwidth(q.x),fwidth(q.y)));"
    "\n#endif\n"
    "  vec2 b=p-vec2(.092,.058);"
    "  float d=min(dot(p,p*vec2(.54,1.)),dot(b,b)*2.3+(h>.38?1.:0.));"
    "  color*=1.-.37*fade*(1.-smoothstep(.000083,.00084,d));"
    " }"
    " color*=face;"
    " gl_FragColor.rgb=color;"
    " if(cpClass>0.5)gl_FragColor.a=0.62;"
    "}\n";
