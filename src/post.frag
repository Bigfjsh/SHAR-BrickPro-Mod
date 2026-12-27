#version 300 es
precision mediump float;
in highp vec2 uv;
uniform sampler2D scene;
uniform highp sampler2D palette;
uniform highp float size;
uniform int variant;
uniform highp sampler3D actorMap;
uniform bool useActor;
uniform bool l10Original;
out vec4 pixel;

vec3 tone(vec3 rgb) {
    // Flatten the 32 cubed table into 32 adjacent slices.
    vec3 p = clamp(rgb,0.,1.) * 31.;
    highp vec2 xy = (p.xy + vec2(floor(p.z)*32.,0.) + .5) / vec2(1024.,32.);
    return mix(texture(palette,xy).rgb, texture(palette,xy+vec2(1./32.,0.)).rgb, fract(p.z));
}
float luma(vec3 c){return dot(c,vec3(.299,.587,.114));}
float peak(vec3 c){return max(c.r,max(c.g,c.b));}

float ramp01(float a,float b,float x){return clamp((x-a)/(b-a),0.,1.);}
vec3 paintWorld(vec3 c) {
    // Keep local contrast on painted walls, doors and roof tiles.
    float wall=ramp01(.05,.16,peak(c)-min(c.r,min(c.g,c.b)));
    // Keep the source hue for low-chroma stone and atmospheric haze.
    // A small green bias from level lighting must not turn into saturated teal.
    float chroma=peak(c)-min(c.r,min(c.g,c.b));
    float tintWeight=ramp01(.075,.205,chroma);
    vec3 mapped=mix(c,tone(c),(.68-.23*wall)*tintWeight);
    float y=luma(c);
    float amberPaint=ramp01(.115,.23,min(c.r,c.g)-c.b)
                *(1.-ramp01(.015,.096,c.g-c.r))*ramp01(.29,.41,y);
    vec3 ochre=vec3(1.02,.795,.285)*clamp(y*1.44,.48,1.);
    mapped=mix(mapped,ochre,amberPaint*.92);
    float sand=(1.-amberPaint)*ramp01(.03,.12,c.g-c.b)*(1.-ramp01(.035,.10,abs(c.r-c.g)))
               *ramp01(.32,.52,y);
    vec3 path=vec3(.855,.674,.39)*clamp(.52+.80*y,.63,1.15);
    mapped=mix(mapped,path,.97*sand);
    float greyPurple=ramp01(.001,.018,min(c.b-c.g,c.r-c.g))
                      *(1.-ramp01(.063,.114,abs(c.b-c.r)))
                      *ramp01(.113,.21,y)*(1.-ramp01(.358,.486,y));
    // Smooth the road response across mip levels while retaining surface texture.
    vec3 asphalt=vec3(.205,.095,.615)+(y-.308)*vec3(.69,.54,.92);
    // Lilac tiles have more red than the street surface.
    float lilac=ramp01(.033,.078,c.r-c.g)*ramp01(.016,.069,c.b-c.g)
                *ramp01(.355,.435,y);

    mapped=mix(mapped,vec3(.735,.49,.739)*(.42+1.30*y),.82*lilac);
    // Preserve lighting differences even where the PSP palette saturates.
    mapped+=.27*clamp(y-luma(mapped),-.14,.14);
    // Indirectly lit props have flat pigment with a wide range of light values.
    // Compress that variation without touching the sidewalk or lettering.
    vec2 pigment=c.gb/max(c.r,.08);
    float biscuit=1.-ramp01(.035,.118,max(abs(pigment.x-.895),abs(pigment.y-.584)));
    float rust=1.-ramp01(.044,.143,max(abs(pigment.x-.408),abs(pigment.y-.193)));
    vec3 pastry=mix(vec3(.68,.429,.205),vec3(.89,.65,.327),ramp01(.425,.465,c.r));
    mapped=mix(mapped,pastry,biscuit*.84*ramp01(.13,.27,c.r));
    mapped=mix(mapped,vec3(.895,.222,.087),rust*.82*ramp01(.15,.34,c.r));
    return mix(mapped,asphalt,greyPurple*(1.-lilac));
}
// One tile per blue slice. The lookup is built once per shader version.
// The same lookup supplies flat colours and a mask for small line details.
// Only dark, olive browns map to bark. Leave brighter walls and roof tiles alone.
vec4 worldSample(vec3 c) {
    float y=luma(c);
    float bark=(1.-ramp01(.009,.026,abs(c.g-.845*c.r)))*
               (1.-ramp01(.013,.039,abs(c.b-.46*c.r)))*
               ramp01(.064,.102,c.r)*(1.-ramp01(.245,.329,c.r))*ramp01(.005,.021,c.r-c.g);
    vec3 wood=vec3(.258,.101,.059)+vec3(.029,.017,.009)*ramp01(.155,.235,y);
    vec3 ink=mix(paintWorld(c),wood,.98*bark);
    // Warm grey boards must not cross from green to brown between adjacent texels.
    float boards=(1.-ramp01(.029,.067,abs(c.r-c.g-.014)))*
        ramp01(.031,.066,c.g-c.b)*(1.-ramp01(.123,.164,c.g-c.b))*
        ramp01(.281,.330,y)*(1.-ramp01(.491,.594,y))*ramp01(-.019,-.001,c.r-c.g);
    vec3 plank=mix(vec3(.329,.163,.083),vec3(.656,.378,.172),ramp01(.293,.335,y));
    plank+=vec3(.109,.105,.061)*ramp01(.399,.442,y);
    ink=mix(ink,plank,boards);
    float desat=1.-ramp01(.043,.159,peak(c)-min(c.r,min(c.g,c.b)));
    float cool=ramp01(-.035,.024,c.g-c.r);
    vec3 cloudy=mix(c,vec3(y*.953,y*.989,y*1.106),cool*.82);
    ink=mix(ink,cloudy*(1.+.14*ramp01(.05,.31,y)),desat);
    return vec4(ink,max(boards,bark));
}
vec4 atlasColor(vec3 c) {
    highp vec3 pos = clamp(c,0.,1.)*63.;
    highp vec2 slices = min(vec2(63.),floor(pos.zz)+vec2(0.,1.));
    highp vec2 row = floor(slices*.125);
    highp vec2 col = slices-row*8.;
    highp vec2 base = (pos.xy+.5)/512.;
    vec4 lo = texture(palette,base+vec2(col.x,row.x)*.125);
    vec4 hi = texture(palette,base+vec2(col.y,row.y)*.125);
    return mix(lo,hi,fract(pos.z));
}
vec3 paintActor(vec3 c,vec3 nearColor) {
    float y=luma(c);
    // The base materials have very different blue/red ratios even in shadow.
    // Fit the tint, independent of diffuse lighting. Never brighten ink.
    vec2 tint=c.gb/max(.08,c.r);
    float yellow=(1.-smoothstep(.035,.12,abs(tint.x-.833)))*
                 (1.-smoothstep(.12,.38,tint.y))*smoothstep(.09,.21,c.r);
    float beard=(1.-smoothstep(.035,.11,abs(tint.x-.87)))*
                (1.-smoothstep(.035,.115,abs(tint.y-.65)))*smoothstep(.105,.21,c.r);
    float shirt=smoothstep(.40,.52,y)*(1.-smoothstep(.045,.135,peak(c)-min(c.r,min(c.g,c.b))));
    // Discrete value bands with a small transition for moving edges.
    float value=peak(c);
    float cel=floor(value*5.+.6)*.195;
    // Compress bright paint between stable levels, preserving neutral materials.
    float paint=ramp01(.115,.285,value-min(c.r,min(c.g,c.b)));
    cel=mix(cel,.39+.235*ramp01(.45,.51,value)+.242*ramp01(.705,.765,value),paint);
    vec3 v=c*mix(1.,cel/max(.08,value),.85+.11*paint);
    float pink=smoothstep(.19,.33,c.r-c.g)*smoothstep(.08,.21,c.b-c.g);
    v=mix(v,vec3(1.,.335,.79)*(.67+.28*ramp01(.51,.58,c.r)),pink*.96);
    // Two pink paint values and a thin ink line on warm magenta panels.
    float body=ramp01(.115,.235,c.r-c.g)*ramp01(.045,.137,c.b-c.g)*ramp01(.05,.145,c.r-c.b);
    v=mix(v,vec3(.985,.307,.611)*(.76+.24*ramp01(.41,.48,y)),body*.95);
    float denim=smoothstep(.10,.21,c.b-c.r)*smoothstep(.055,.14,c.g-c.r)
               *ramp01(.00,.055,c.b-c.g)*(1.-smoothstep(.19,.29,c.b-c.g));
    v=mix(v,vec3(.38,.58,.796)*(.88+.12*smoothstep(.24,.265,y)),denim*.95);
    v=mix(v,vec3(.81,.82,.92)+vec3(.19,.18,.08)*smoothstep(.605,.625,y),shirt);
    // Two bands evaluated after interpolation. Colour follows diffuse
    // brightness, including the blended character path where alpha is in use.
    vec3 skin=mix(vec3(.828,.651,.168),vec3(.993,.855,.161),smoothstep(.786,.833,c.r));
    v=mix(v,skin,yellow);
    float orange=(1.-smoothstep(.025,.066,abs(tint.x-.535)))*(1.-smoothstep(.02,.13,tint.y))
                *smoothstep(.47,.606,c.r);
    v=mix(v,mix(vec3(.789,.224,.153),vec3(.957,.415,.245),smoothstep(.706,.771,c.r)),orange);
    float cotton=smoothstep(.64,.71,y)*shirt;
    v=mix(v,mix(vec3(.805,.805,.852),vec3(1.),smoothstep(.775,.84,y)),cotton);
    float crease=smoothstep(.024,.064,nearColor.r-c.r);
    vec3 tanColor=mix(vec3(190.,174.,125.)/255.,vec3(.047,.027,.022),crease);
    v=mix(v,tanColor,beard);
    // Keep emerald fabric distinct from blue denim, even under cool lights.
    float green=ramp01(.08,.22,c.g-c.r)*ramp01(.02,.105,c.g-c.b);
    // Keep the two diffuse bands on emerald fabric and warm brown skin.
    // The old single-colour overrides erased the shading of these swatches.
    vec3 jacket=mix(vec3(.012,.405,.255),vec3(.015,.585,.352),smoothstep(.482,.554,c.g));
    v=mix(v,jacket,green*.87);
    float amber=(1.-ramp01(.025,.079,abs(tint.x-.64)))*(1.-ramp01(.04,.16,tint.y));
    vec3 warm=mix(vec3(.619,.316,.061),vec3(.815,.474,.094),smoothstep(.647,.72,c.r));
    v=mix(v,warm,amber*ramp01(.12,.32,c.r));
    // The windshield is a transparent blue layer. Do not pass its darker
    // transmission values through the denim lift. Preserve passengers behind it.
    float pane=ramp01(.11,.18,c.g-c.r)*ramp01(.01,.076,c.b-c.g)
             *(1.-ramp01(.24,.335,c.r))*(1.-ramp01(.632,.744,c.b));
    vec3 midnight=vec3(.089,.171,.273)+(c-vec3(.18,.41,.585))*vec3(1.2,.94,.87);
    v=mix(v,midnight,pane);
    float shorts=(1.-smoothstep(.026,.082,abs(c.g/max(.1,c.b)-.745)))
      *(1.-smoothstep(.01,.045,c.r))*smoothstep(.418,.472,c.b);
    v=mix(v,mix(vec3(.145,.398,.639),vec3(.332,.598,.818),smoothstep(.503,.548,c.b)),shorts);
    return v;
}
void main(){
    if(variant==5){
        highp vec2 samplePos=floor(gl_FragCoord.xy);
        highp vec2 tile=floor(samplePos/64.);
        highp vec3 color=vec3(samplePos-64.*tile,tile.x+8.*tile.y)/63.;
        pixel=worldSample(color);
        return;
    }

    highp vec2 d=1./vec2(1024.,768.);
    // Keep the paper grain and vignette in display space, outside the DRS pass.
    if(variant==7){
        highp vec2 u=clamp(uv*size,d*.5,vec2(size)-d*.5);
        vec2 q=uv*2.-1.;
        vec3 c=texture(scene,u).rgb;
        c*=1.-.18*smoothstep(.56,1.85,dot(q,q));
        c+=.024*(fract((gl_FragCoord.x+gl_FragCoord.y)*.5)-.25);
        pixel=vec4(c,1.);
        return;
    }
    highp vec2 p=clamp(uv*size,d*1.15,vec2(size)-d*1.15);
    vec4 v=texture(scene,p);
    if(variant==0){pixel=vec4(v.rgb,1.);return;}
    highp vec2 h=(.97*size+.095)*d, k=vec2(h.x,-h.y);
    vec4 a=texture(scene,p-h),b=texture(scene,p+h);
    vec4 c=texture(scene,p-k),e=texture(scene,p+k);
// Full-resolution contours. Flat painted pixels already have their final colour.
    if(variant==3){pixel=vec4(vec3(1.-ramp01(.26,.73,v.a)),1.);return;}
    {
        vec3 rgb=v.rgb;
        float ink=0.;
        float edge=max(abs(a.a-b.a),abs(c.a-e.a));
        float diff=peak(max(abs(a.rgb-b.rgb),abs(c.rgb-e.rgb)));
        bool tag=abs(v.a-.6195)<.0255;
        if(!tag || edge>.13 || diff>.125){
            vec3 avg=(a.rgb+b.rgb+c.rgb+e.rgb)*.25;
            float turf=(1.-ramp01(.019,.045,abs(v.g-v.r-.077)))*ramp01(.112,.194,v.g-v.b)*(1.-ramp01(.51,.64,v.g));
            float shadow=turf*(1.-ramp01(.010,.035,abs((avg.g-avg.r)-(v.g-v.r))))*(1.-ramp01(.226,.345,diff));
            edge*=1.-shadow;
            diff*=1.-shadow;
            ink=ramp01(.13,.63,edge);
            if(tag){
                ink=max(ink,.9*ramp01(.125,.345,diff))*(1.-.79*ramp01(.66,.809,min(v.r,v.g)));
            }else if(v.a<.5 && turf<.5){
                if(useActor){
                    vec4 q=textureLod(actorMap,(v.rgb*63.+.5)/64.,0.);
                    rgb=q.rgb+(vec3(.047,.027,.022)-vec3(190.,174.,125.)/255.)*q.a*smoothstep(.024,.064,avg.r-v.r);
                }else rgb=paintActor(v.rgb,avg);
                ink=max(ink,.94*ramp01(.15,.42,diff));
                float m=max(max(a.a,b.a),max(c.a,e.a));
                float sclera=ramp01(.052,.110,v.a)*(1.-ramp01(.132,.163,v.a))*ramp01(.082,.115,m)*(1.-ramp01(.139,.24,m))*ramp01(.23,.53,min(v.r,min(v.g,v.b)));
                float rim=ramp01(.055,.112,m)*(1.-ramp01(.134,.176,m))*ramp01(.44,.73,v.r)*ramp01(.25,.54,v.g);
                ink*=1.-max(.88*sclera,.47*rim);
            }else{
                vec4 w=variant==4?worldSample(v.rgb):atlasColor(v.rgb);
                rgb=w.rgb;
                ink=max(ink,max(.36*ramp01(.070,.145,diff)*w.a,ramp01(.13,.42,diff)*(.68-.63*w.a*(1.-ramp01(.28,.58,diff)))));
            }
        }
        if(variant==1)ink*=1.-.135*clamp(fwidth(ink),0.,1.);
        // L10. Grade the scene before ink and the native HUD. Taper the
        // chroma lift near either gamut boundary to avoid clipping skin and signs.
        if(variant==1 && !l10Original){
            float y10=luma(rgb);
            float room10=min(1.-peak(rgb),min(rgb.r,min(rgb.g,rgb.b)));
            float lift10=.06*clamp(12.*room10,0.,1.);
            rgb+=(rgb-vec3(y10))*lift10;
            rgb*=1.-.04*smoothstep(.60,1.,y10);
        }
        vec2 q=uv*2.-1.;
        rgb=mix(rgb,vec3(.044,.024,.074),.97*ink);
        if(variant!=2 && variant!=6){
            rgb*=1.-.18*smoothstep(.56,1.85,dot(q,q));
            rgb+=.024*(fract((gl_FragCoord.x+gl_FragCoord.y)*.5)-.25);
        }
        pixel=vec4(rgb,1.);
        return;
    }

}
