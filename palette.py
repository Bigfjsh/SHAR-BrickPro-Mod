import numpy as np
def ramp(a,b,x): return np.clip((x-a)/(b-a),0,1)
def s(a,b,x):
    u=ramp(a,b,x)
    return u*u*(3-2*u)
def mix(x,y,t): return np.asarray(x)+(np.asarray(y)-x)*t
def byte(x): return np.rint(np.clip(x,0,1)*255).astype('u1')

def actor(x):
    r,g,b=np.split(x,3,-1)
    y=x@np.array([.299,.587,.114])[:,None]
    tx=g/np.maximum(.08,r)
    ty=b/np.maximum(.08,r)
    yellow=(1-s(.035,.12,abs(tx-.833)))*(1-s(.12,.38,ty))*s(.09,.21,r)
    beard=(1-s(.035,.11,abs(tx-.87)))*(1-s(.035,.115,abs(ty-.65)))*s(.105,.21,r)
    value=x.max(-1,keepdims=True)
    chroma=value-x.min(-1,keepdims=True)
    shirt=s(.40,.52,y)*(1-s(.045,.135,chroma))
    cel=mix(np.floor(value*5+.6)*.195,.39+.235*ramp(.45,.51,value)+.242*ramp(.705,.765,value),ramp(.115,.285,chroma))
    v=x*mix(1,cel/np.maximum(.08,value),.85+.11*ramp(.115,.285,chroma))
    v=mix(v,np.array([1,.335,.79])*(.67+.28*ramp(.51,.58,r)),.96*s(.19,.33,r-g)*s(.08,.21,b-g))
    v=mix(v,np.array([.985,.307,.611])*(.76+.24*ramp(.41,.48,y)),.95*ramp(.115,.235,r-g)*ramp(.045,.137,b-g)*ramp(.05,.145,r-b))
    denim=s(.10,.21,b-r)*s(.055,.14,g-r)*ramp(0,.055,b-g)*(1-s(.19,.29,b-g))
    v=mix(v,np.array([.38,.58,.796])*(.88+.12*s(.24,.265,y)),denim*.95)
    v=mix(v,[.81,.82,.92]+np.array([.19,.18,.08])*s(.605,.625,y),shirt)
    v=mix(v,mix([.828,.651,.168],[.993,.855,.161],s(.786,.833,r)),yellow)
    orange=(1-s(.025,.066,abs(tx-.535)))*(1-s(.02,.13,ty))*s(.47,.606,r)
    v=mix(v,mix([.789,.224,.153],[.957,.415,.245],s(.706,.771,r)),orange)
    v=mix(v,mix([.805,.805,.852],[1,1,1],s(.775,.84,y)),s(.64,.71,y)*shirt)
    # Store the coefficient of the neighbourhood-dependent mouth crease in A.
    v=mix(v,np.array([190,174,125])/255,beard)
    green=.87*ramp(.08,.22,g-r)*ramp(.02,.105,g-b)
    v=mix(v,mix([.012,.405,.255],[.015,.585,.352],s(.482,.554,g)),green)
    amber=.82*(1-s(.025,.079,abs(tx-.64)))*(1-s(.04,.16,ty))*ramp(.12,.32,r)
    v=mix(v,mix([.619,.316,.061],[.815,.474,.094],s(.647,.72,r)),amber)
    pane=ramp(.11,.18,g-r)*ramp(.01,.076,b-g)*(1-ramp(.24,.335,r))*(1-ramp(.632,.744,b))
    v=mix(v,[.089,.171,.273]+(x-[.18,.41,.585])*[1.2,.94,.87],pane)
    shorts=(1-s(.026,.082,abs(g/np.maximum(.1,b)-.745)))*(1-s(.01,.045,r))*s(.418,.472,b)
    v=mix(v,mix([.145,.398,.639],[.332,.598,.818],s(.503,.548,b)),shorts)
    return np.concatenate([v,beard*(1-green)*(1-amber)*(1-pane)*(1-shorts)],-1)

def cube():
    b,g,r=np.mgrid[:64,:64,:64]/63.
    return byte(actor(np.stack([r,g,b],-1))).tobytes()
