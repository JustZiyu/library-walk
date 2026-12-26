#version 330 core
in vec3 position, normal, tint, shadowCoord;
in vec2 texCoord;
flat in int kind;
out vec4 color;

uniform vec3 eye, sun, lamps[3], lampDirections[3];
uniform sampler2D oak, linen, stone, leaves, printed, pages, behindGlass;
uniform sampler2D computerUI,studyPages,signs;
uniform vec3 sunColor,windowFill,roomFill,horizon;
uniform int period;
uniform bool lampOn;
uniform float lampIntensity;
uniform float fixtures;
// Transforms for the twelve ground-floor desks.
uniform vec4 sampleTop,layoutPods;
uniform vec3 bar;
uniform vec4 bookPose[12],padPose[12],computerCup[12],mousePen[12],chairPose[12];
uniform vec2 legSpacing;
uniform bool displayOn;
uniform sampler2DShadow sunDepth, movingDepth;
uniform vec3 weather; // Cloud cover, rainfall and elapsed time.

const int Oak=1, Linen=2, Metal=3, Floor=4, Leaves=5, Glow=6, Glass=7, Label=8, Turf=9, Veneer=10, Spine=11, Reeded=12, Print=13, Monitor=14, Desktop=15, LaptopScreen=16, KeyLegend=17, StudyPaper=18, StudyScreen=19, Wayfinding=20, Contact=21;
const vec3 amber = vec3(1.0,0.79,0.55);

// Average nearby depth comparisons to soften the sun shadows.
float visibility(float cosine) {
    if (any(lessThan(shadowCoord,vec3(0.0))) || any(greaterThan(shadowCoord,vec3(1.0))))
        return 1.0;
    // A slope-dependent bias reduces self-shadowing on shallow surfaces.
    float bias = 0.00006 + 0.00014*(1.0-cosine);
    vec2 stepUV = 1.84 / vec2(textureSize(sunDepth,0));
    float result = 0.0;
    for (int i=-1; i<=1; ++i)
        for (int j=-1; j<=1; ++j)
            result += texture(sunDepth,vec3(shadowCoord.xy+vec2(i,j)*stepUV,shadowCoord.z-bias));
    // Dynamic occluders use their own shadow map.
    if(position.x< -6. && weather.y<1.){
        float moving=texture(movingDepth,vec3(shadowCoord.xy,shadowCoord.z-bias*1.8));
        result*=.16+.84*moving;
    }
    // Fade out near the map boundary to avoid a hard seam on the lawn.
    if(position.x< -8.65){
        vec3 border=min(shadowCoord,1.-shadowCoord);
        return mix(1.,result/9.,smoothstep(.0,.105,min(border.x,min(border.y,border.z))));
    }
    if(kind!=Floor) return result/9.;
    for(int k=0;k<16;k++){
        float a=float(k)*2.39996;
        vec2 st=shadowCoord.xy+stepUV*vec2(cos(a),sin(a))*(1.72+float(k)*.187);
        result+=texture(sunDepth,vec3(st,shadowCoord.z-bias));
    }
    return result/25.;
}

// The material index selects a texture and the UVs select the sample.
vec3 surfaceColor(out float coverage) {
    coverage = 1.0;
    vec3 base=tint;
    if(kind==Oak || kind==Veneer || kind==Desktop) {
        vec2 st=(kind==Veneer ? texCoord.yx : texCoord)/vec2(1.86,1.32);
        // Offset the wood grain per row and column.
        if(kind==Desktop) {
            st+=vec2(.31,.24);
            if(position.y<1. && abs(position.x)<3.29) {
                float row=clamp(round((layoutPods.y-position.z)/layoutPods.z),0.,layoutPods.w);
                st+=vec2(.189,.283)*row+(position.x>0.?vec2(.437,.352):vec2(0));
            }
        }
        vec3 grain=texture(oak,st).rgb/vec3(.449,.432,.413);
        base*=mix(vec3(1),grain,kind==Desktop?1.52:1.04);
    } else if(kind==Wayfinding) {
        base*=texture(signs,texCoord,-.25).rgb;
    } else if (kind==Linen) {
        // Fabric uses the green channel as a luminance mask for the base color.
        float yarn=texture(linen,texCoord*3.1).g/.671;
        base*=mix(1.,yarn,1.45);
        base*=.98+.039*(texture(linen,texCoord*.79).g/.671-.5);
    } else if(kind==KeyLegend) {
        base=mix(vec3(.128,.143,.165),vec3(.923),texture(computerUI,texCoord).r);
    } else if(kind==StudyPaper) {
        base*=texture(studyPages,texCoord,-.36).rgb;
    } else if(kind==Print) {
        base*=texture(pages,texCoord).rgb;
    } else if(kind==Spine) {
        // Narrow the printed area on wider spines to keep the lettering proportional.
        float cell=(texCoord.x*3.-1.)*32.;
        float center=(floor(cell)+.5)/96.+1./3.;
        float offset=fract(cell)-.5;
        float u=center+clamp(2.*offset,-.466,.466)/96.;
        float y=texCoord.y*3.;
        float v=(1.-(1.-y)*.66)/3.;
        float ink=texture(pages,vec2(u,v),-.65).g;
        float mark=(1.-smoothstep(.26,.9,ink))*(1.-smoothstep(.21,.247,abs(offset)));
        vec3 printColor=dot(tint,vec3(.30,.59,.11))>.58?vec3(.105,.078,.059):vec3(.84,.775,.62);
        base=mix(tint*.94,printColor,.79*mark);
        if(y>.065 && y<.148){
            vec2 st=vec2(texCoord.x,mix(.054,.096,(y-.065)/.083));
            base=mix(base,texture(pages,st).rgb*.92,.84);
        }
    } else if (kind==Floor) {
        // Two frequencies of aggregate give the floor a fine concrete finish.
        vec2 st=position.xz;
        base*=1.+(texture(stone,st*.28).r-.88)*1.26+(texture(stone,st*1.63).r-.88)*.62;
    } else if (kind==Turf) {
        base *= .56+.48*texture(stone,texCoord*.6).r;
    } else if (kind==Label || kind==Leaves) {
        vec4 paint=kind==Leaves ? texture(leaves,texCoord) : texture(printed,texCoord);
        coverage = smoothstep(.015,.87,paint.a);
        if (coverage < 0.01) discard;
        base *= paint.rgb;
    }
    return base;
}

// Evaluate adjustable spotlights in world space and strip lights in desk coordinates.
float nearestRow(vec3 p){
    return clamp(round((layoutPods.y-p.z)/layoutPods.z),0.,layoutPods.w);
}
int deskID(vec3 p){
    return int(nearestRow(p))*2+(p.x>0.?1:0);
}
vec2 nearestPod(vec3 p){
    return vec2(p.x-sign(p.x)*layoutPods.x,p.z-layoutPods.y+nearestRow(p)*layoutPods.z);
}
vec3 indoorLights(vec3 n) {
    vec3 light=vec3(0);
    if(position.y>4.1 && position.x>7.){
        for(int i=0;i<3;i++) {
            if(i==1 && !lampOn)continue;
            vec3 ray=lamps[i]-position;
            float d2=max(dot(ray,ray),.0001);
            vec3 l=ray*inversesqrt(d2);
            // A brighter spot forms near the axis of the lamp shade.
            float spot=smoothstep(.45,.94,dot(-l,lampDirections[i]));
            // Only the second lamp has adjustable intensity.
            float intensity=i==1?lampIntensity:1.;
            light+=vec3(1.,.87,.71)*.355*intensity*spot*max(0.,dot(n,l))/(.042+d2);
        }
    }
    if(abs(position.x)<3.28 && position.y<1.6){
        vec2 d=nearestPod(position);
        vec3 ray=vec3(clamp(d.x,-bar.z,bar.z)-d.x,bar.x-position.y,bar.y-d.y);
        float len2=max(dot(ray,ray),.0001);
        vec3 l=ray*inversesqrt(len2);
        float beam=smoothstep(.04,.74,-l.y-.36*l.z);
        // Restrict each light to the area below its diffuser.
        int id=deskID(position);
        bool hasBooks=computerCup[id].x<2. || bookPose[id].x<2. || padPose[id].x<2.;
        float strength=hasBooks?(period==2?.48:.322):0.;
        light+=vec3(1.,.78,.53)*(strength*beam*max(dot(l,n),0.)/(.078+len2))
              *smoothstep(.46,.736,position.y)*smoothstep(bar.y-.128,bar.y-.058,d.y);
        light+=vec3(1.,.67,.36)*strength*1.15*exp(-9.8*sqrt(len2))*smoothstep(.95,1.15,position.y)*smoothstep(bar.y-.128,bar.y-.058,d.y);
    }
    if(position.x>5.01 && position.z>3.46 && position.z<7.64 && position.y<3.31) {
        float d=distance(position,vec3(8,3.25,5.55));
        light+=vec3(1.,.917,.82)*(.194+1.42/(.94+d*d));
        float dx=abs(position.x-8.13), dz=abs(position.z-5.55);
        light+=vec3(1.,.702,.435)*.22*exp(-2.2*abs(dz-1.942)-1.5*abs(position.y-2.57));
        light+=vec3(1.,.72,.47)*.44*exp(-4.2*abs(dz-1.92)-3.*abs(position.y-3.08));
        if(displayOn) light+=vec3(.15,.20,.25)/(1.2+pow(max(0.,10.12-position.x),2.)+dz*dz);
        light+=vec3(.9,.712,.466)*.45*exp(-5.*abs(position.x-10.16)-4.*abs(position.y-.76))
               *(1.-smoothstep(1.04,1.29,dz));
    }
    if(position.z< -7.65 && position.y<8.19){
        float y=mod(max(position.y,0.),4.14);
        light+=amber*(.07+.36*exp(-2.8*abs(3.66-y)))*smoothstep(7.65,9.78,-position.z);
    }
    if(position.y>4.14 && position.x>6.70){
        float h=position.y-4.14;
        float dist=length(vec2(10.16-position.x,2.77-h));
        light+=amber*.24/(.22+dist*dist);
        light+=vec3(.30,.297,.28)*smoothstep(6.7,8.34,position.x);
        if(position.z>-.13 && h<1.6){
            float d=length(vec2(10.06-position.x,1.31-h));
            light+=amber*.100/(d*d+.097);
        }
    }
    // At night the recessed fixtures cast broad strips of light.
    if(period!=0) {
        float evening=period==1?.34:1.;
        float y=position.y;
        float z=position.z;
        float x=position.x;
        vec2 d=vec2(x-3.1*round(x/3.1),z-3.*round((z-.4)/3.)-.4);
        float pool=1./(1.+.41*dot(d,d));
        float aisle=exp(-.30*x*x);
        float upper=smoothstep(4.,7.9,y);
        vec3 artificial=vec3(1.,.817,.614);
        light+=evening*artificial*(.044+.236*pool+.109*aisle)*(.61+.39*n.y)*(1.-upper*.65);
        light+=evening*vec3(1.,.84,.68)*upper*(.055+.138*exp(-2.2*abs(d.x))*(1.-smoothstep(.42,1.7,abs(d.y))));
        light+=evening*artificial*(.32*exp(-1.28*abs(z+9.36))+.15*exp(-1.6*abs(x-6.64)));
    }
    return light;
}

// Distort the resolved scene behind the glass according to view angle.
vec3 fluted(vec3 viewDir, float rim, float refl){
    vec2 px=1./vec2(textureSize(behindGlass,0));
    vec2 uv=gl_FragCoord.xy*px;
    float phase=position.z*6.2831853/.028;
    float amplitude=1.-smoothstep(2.,6.5,fwidth(phase));
    float wave=sin(phase)*amplitude;
    float dist=length(eye-position);
    vec2 spread=vec2(.035,.008)/max(1.3,dist*.62);
    float side=sign(viewDir.x);
    vec2 tc=uv+vec2(spread.x*wave*side,0.);
    vec3 behind=texture(behindGlass,tc).rgb*.2;
    for(int k=0;k<8;k++){
        float f=float(k)*2.39996;
        behind+=texture(behindGlass,tc+spread*vec2(cos(f),sin(f))*(.36+.19*float(k))).rgb*.10;
    }
    float valley=.5+.5*wave;
    vec3 c=mix(behind,vec3(.746,.747,.732)*(period==2?.59:1.),.18+.16*valley);
    c=mix(c,vec3(.84,.86,.873),.058*refl+.22*rim);
    c*=.93+.092*wave;
    return c+(.095+.102*refl)*pow(max(0.,cos(phase-.58)),6.)*amplitude;
}

// Transform into prop space and feather the contact shadow at the edges.
vec2 localXZ(vec2 p,vec4 pose){
    vec2 d=p-pose.xy;
    return mat2(pose.z,pose.w,-pose.w,pose.z)*d;
}
float edgeShade(vec2 p,vec2 size,float fade){
    return 1.-smoothstep(0.,fade,length(max(abs(p)-size,0.)));
}
float deskContact(vec2 p){
    int id=deskID(position);
    float shade=.39*edgeShade(p-computerCup[id].xy,vec2(.183,.120),.025);
    shade+=.34*edgeShade(localXZ(p,bookPose[id]),vec2(.220,.147),.018);
    shade+=.30*edgeShade(localXZ(p,padPose[id]),vec2(.109,.154),.010);
    shade+=.35*(1.-smoothstep(.050,.069,distance(p,computerCup[id].zw)));
    shade+=.36*(1.-smoothstep(.83,1.35,length((p-mousePen[id].xy)/vec2(.033,.055))));
    vec2 pen=mat2(.974,.225,-.225,.974)*(p-mousePen[id].zw);
    shade+=.29*edgeShade(pen,vec2(.004,.064),.008);
    return 1.-min(shade,.61);
}

// Rain follows window coordinates as the camera moves.
float randomCell(vec2 a){
    vec3 p=fract(a.xyx*vec3(.1031,.1030,.0973));
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
// Return the refraction offset, blend weight and highlight strength.
vec4 beads(vec2 uv, float t, float speed){
    float col=floor(uv.x);
    float seed=randomCell(vec2(col,13.3));
    uv.y+=seed*39.+t*speed*(.36+1.3*seed);
    vec2 grid=floor(uv), f=fract(uv);
    float h=randomCell(grid);
    float x=f.x-.19-.61*h-.043*sin(uv.y*3.+t*.42+h*6.28);
    float y=f.y-(.17+.29*randomCell(grid+3.43));
    float r=.036+.068*randomCell(grid+91.68);
    vec2 p=vec2(x,y*1.48)/r;
    float d=length(p);
    float drop=1.-smoothstep(.76,1.04,d);
    float trail=(1.-smoothstep(.04,.31,abs(p.x)))*smoothstep(0.,.09,y)*(1.-smoothstep(.12,.49,y));
    float light=exp(-19.*dot(p-vec2(-.27,.49),p-vec2(-.27,.49)))-.43*smoothstep(.35,.91,d);
    return vec4(p*drop,drop+.25*trail,light*drop+.055*trail);
}
float ripple(vec2 uv,float t){
    vec2 cell=floor(uv), v=fract(uv)-.5;
    float h=randomCell(cell);
    float age=fract(t*1.43+h*15.);
    float ring=abs(length(v)-age*.43);
    return (1.-smoothstep(.005,.040,ring))*(1.-age)*step(.56,h);
}
void main(){
    // Normalize interpolated normals per fragment to retain small specular highlights.
    vec3 n=normalize(normal),v=normalize(eye-position);
    if(kind==Contact){
        // Fade contact patches at a distance to reduce z-fighting.
        vec2 dims=tint.xy;
        if(tint.z>1.5){
            float a=1.-smoothstep(0.,1.,length(texCoord/dims));
            color=vec4(.055,.041,.034,a*.40);
            return;
        }
        float edge=min(dims.x-abs(texCoord.x),dims.y-abs(texCoord.y));
        if(tint.z>.5)edge=(1.-length(texCoord/dims))*dims.x;
        float opacity=smoothstep(.0,.024,edge)*.45*(1.-smoothstep(3.,6.,length(eye-position)));
        color=vec4(.055,.037,.023,opacity);
        return;
    }
    if(kind==LaptopScreen || kind==StudyScreen) {
        float facing=max(dot(n,v),0.);
        vec3 content=kind==StudyScreen?texture(studyPages,texCoord,-.35).rgb:texture(computerUI,texCoord).rgb;
        float reflection=pow(1.-facing,3.);
        color=vec4(mix(content*.932+.022,vec3(.54,.56,.58),.31*reflection),1.);
        return;
    }
    if(kind==Monitor) {
        vec3 slide=texture(signs,vec2(.001+.998*texCoord.x,.4385+.5605*texCoord.y),-.25).rgb;
        color=vec4(displayOn?slide*.913+.026:vec3(.063,.071,.085)+.088*pow(1.-abs(dot(v,n)),2.),1);
        return;
    }
    if(kind==Glass || kind==Reeded) {
        if(position.x>0. && !gl_FrontFacing)discard;
        float rim=pow(1.-abs(dot(v,n)),3.);
        vec3 r=reflect(-v,n);
        float k=(-8.65-position.x)/min(r.x,-.0001);
        vec3 hit=position+r*k;
        float frame=abs(fract((hit.z+10.4)/2.28+.5)-.5);
        float refl=step(-10.4,hit.z)*step(hit.z,12.4)*step(0.,hit.y)*step(hit.y,8.25)
              *smoothstep(.012,.034,frame)*smoothstep(.03,.085,abs(hit.y-4.11))*step(.0,k);
        refl*=period==2?.08:(period==1?.61:1.);
        if(kind==Reeded)color=vec4(fluted(v,rim,refl),1.);
        else if(position.x< -8.){
            // Add grazing reflections without hiding the outdoor scene.
            float kTop=(8.215-position.y)/max(r.y,.0001);
            vec3 top=position+r*kTop;
            float line=abs(top.x-3.1*round(top.x/3.1));
            float run=abs(top.z-.4-3.*round((top.z-.4)/3.));
            float strip=(1.-smoothstep(.02,.067,line))*(1.-smoothstep(.5,.55,run))*
                  step(.01,r.y)*step(abs(top.z-1.),11.4)*step(abs(top.x),7.);
            float dark=period==2?1.:(period==1?.35:0.);
            vec3 sheen=mix(vec3(.72,.79,.84),vec3(.36,.385,.41),dark);
            color=vec4(mix(sheen,vec3(.99,.88,.69),strip),.018+.12*rim+(.025+.18*dark)*strip);
            if(weather.y>0.){
                vec2 pane=position.zy;
                vec4 d=beads(pane*vec2(5.4,1.95),weather.z,.41);
                d+=beads(pane*vec2(11.,5.2)+2.35,weather.z,.14)*.72;
                d+=beads(pane*vec2(23.,10.4),weather.z,.005)*.53;
                float alpha=weather.y*clamp(d.z,0.,1.)*(1.-smoothstep(6.,16.,length(eye-position)));
                vec2 st=gl_FragCoord.xy/vec2(textureSize(behindGlass,0));
                vec3 wet=texture(behindGlass,st-d.xy*.014).rgb;
                wet=mix(wet,vec3(.67,.75,.80),.11)+vec3(.77,.87,.96)*d.w*.78;
                color.rgb=mix(color.rgb,wet,alpha/max(.0001,alpha+(1.-alpha)*color.a));
                color.a=alpha+color.a*(1.-alpha);
            }
        }
        else color=vec4(mix(vec3(.39,.46,.49),vec3(.92,.943,.96),refl),.047+.205*rim+.058*refl);
        return;
    }
    if(kind==Glow){
        vec3 lamp=min(1.08*tint,vec3(1));
        if(position.x< -8.7){
            vec3 off=position.x< -20.?vec3(.32,.405,.424)*tint.r:vec3(.75);
            lamp=mix(off,tint,period==0?0.:(period==1?.56:.87));
        } else if(abs(position.x)<3.3 && position.y<1.36){
            int id=deskID(position);
            if(computerCup[id].x>2. && bookPose[id].x>2. && padPose[id].x>2.)lamp=vec3(.43,.438,.433);
        } else if(position.x>8. && position.y>4.14 && distance(position,lamps[1])<.17){
            lamp=mix(vec3(.31),lamp,lampOn?min(1.,lampIntensity):0.);
        } else if(position.y>8.15 && period==0 && abs(position.x)<5.5)lamp*=.58;
        color=vec4(lamp,1);
        return;
    }
    float coverage;
    vec3 base=surfaceColor(coverage);
    bool outside=position.x< -8.7;
    // Shadow visibility affects direct sunlight. Ambient and indoor lighting remain independent.
    float ndl=max(dot(n,sun),0.);
    float lit=(ndl>0. && period!=2)?visibility(ndl):0.;
    float direct=lit*ndl;
    float x=position.x, y=position.y, z=position.z;
    float sky=clamp(.48+.48*n.y-.19*n.x,0.,1.);
    float window=exp(-max(x+8.65,0.)*.132);
    float openSide=1.-smoothstep(4.4,7.16,x);
    float skyFill=.55+.45*openSide;
    if(y<4.1)skyFill*=1.-.33*smoothstep(7.,8.77,-z);
    vec3 ambient=mix(vec3(.369,.317,.272),vec3(.554,.553,.546),sky);
    ambient*=roomFill;
    ambient+=windowFill*window*(.33+sky)*(.91-.38*n.x);
    ambient*=skyFill*(.90-.26*n.x+.054*n.z);
    ambient+=roomFill*vec3(.087,.074,.054)*smoothstep(5.,8.15,y);
    if(!outside)ambient+=indoorLights(n)*(.58+.48*fixtures);
    // Approximate sky occlusion from nearby desks, feet and slabs beyond the screen.
    if(kind==Floor && !outside && y<.09){
        vec2 q=nearestPod(position);
        q.x=abs(q.x);
        vec2 dt=max(abs(q-vec2(0,-.116))-vec2(.908,.465),vec2(0));
        float block=.69*exp(-6.2*dot(dt,dt));
        vec2 leg=vec2(q.x-sampleTop.w,min(abs(q.y+.383),abs(q.y-.292)));
        block+=.38*exp(-154.*dot(leg,leg));
        vec2 dc=localXZ(position.xz,chairPose[deskID(position)]);
        block+=.41*exp(-8.*dot(dc,dc));
        vec2 foot=abs(dc)-legSpacing;
        block+=.39*exp(-112.*dot(foot,foot));
        block+=.41*smoothstep(7.8,9.83,-z)+.24*smoothstep(4.05,5.75,x);
        ambient*=1.-min(.84,block);
    }
    if(x>5.06 && z>3.49 && z<7.59 && y<3.29) {
        float dz=abs(z-5.55);
        float dx=abs(x-8.13);
        float under=(1.-smoothstep(1.01,1.41,dx))*(1.-smoothstep(1.10,1.5,dz));
        if(y<.3) {
            ambient*=1.-.62*under;
            ambient*=1.-.59*exp(-18.*abs(dx-1.10))*(1.-smoothstep(1.27,1.36,dz));
        }
        if(kind==Linen && dz>1.82) {
            ambient*=1.-.31*exp(-5.*abs(10.16-x));
            ambient*=.57+.43*smoothstep(.04,1.60,y);
        }
        if(kind==Linen && x>10.) {
            vec2 frame=max(vec2(dz-1.09,abs(y-1.866)-.632),vec2(0));
            ambient*=1.-.43*exp(-13.*length(frame));
        }
        if(kind==Linen && dz<1.38 && dx<1.14) {
            ambient*=.72+.35*smoothstep(.37,1.12,y);
            ambient*=1.-.19*exp(-13.*abs(dz-.93)-9.*abs(y-.483));
        }
    }
    if(y>4.14 && x>7.72 && z> -6.4 && z<10.4){
        // Reduce ambient light behind supports and along the partition.
        float bayZ=abs(mod(z+6.4,2.1)-1.05);
        if(kind==Desktop || kind==Linen){
            float edge=min(abs(10.27-x),1.05-bayZ);
            if(kind==Desktop)ambient*=.59+.41*smoothstep(.0,.21,edge);
            if(kind==Linen && x>9.20)ambient*=1.-.41*exp(-11.*abs(y-4.891));
        }
        if(kind==Floor){
            vec2 under=vec2(max(9.27-x,0.),max(bayZ-.95,0.));
            ambient*=1.-.64*exp(-3.4*dot(under,under));
            ambient*=1.-.52*exp(-5.4*((x-8.912)*(x-8.912)+bayZ*bayZ));
            ambient*=1.-.61*exp(-13.*abs(1.05-bayZ))*smoothstep(8.15,8.48,x);
        }
    }
    if(!outside && y>8.19){
        ambient*=1.-.28*smoothstep(7.5,10.,abs(z));
    }
    if(abs(abs(x)-layoutPods.x)<1.07 && y<1.48 && abs(nearestPod(position).y)<1.25){
        // Evaluate edge distance on both straight and curved desk sections.
        vec2 q=nearestPod(position);
        vec2 corner=max(vec2(abs(q.x)-sampleTop.x,sampleTop.y-q.y)+sampleTop.z,vec2(0));
        float distanceToWall=sampleTop.z-length(corner);
        if(kind==Desktop) {
            ambient*=.68+.32*smoothstep(0.,.20,distanceToWall);
            if(n.y>.9)ambient*=deskContact(q);
        }
        if(kind==Linen) {
            ambient*=1.-.49*(1.-smoothstep(.48,.82,y))*(1.-smoothstep(.31,.91,q.y));
            ambient*=1.-.30*exp(-16.*abs(y-.751))*(1.-smoothstep(.33,.51,q.y));
        }
    }
    if(kind==Wayfinding)ambient+=vec3(.39,.358,.299);
    if(kind==Spine && z< -9.32){
        float shelf=mod(max(0.,y-(y>4.14?4.14:0.)-.14),.3524);
        ambient*=.42+.59*smoothstep(.01,.21,shelf);
        float led=mod(max(0.,y-(y>4.14?4.14:0.)-.14)+.705,1.0572);
        ambient+=vec3(.61,.395,.204)*fixtures*exp(-4.4*(1.0572-led));
    }
    if (outside){
        ambient=windowFill*(.73+.24*n.y);
        if(period!=0 && x> -20.) {
            const float bollards[6]=float[6](-25.,-13.,-3.93,2.86,10.96,23.5);
            float dz=80.;
            for(int j=0;j<6;j++)dz=min(dz,abs(z-bollards[j]));
            ambient+=vec3(.13,.092,.043)*exp(-.23*((x+13.)*(x+13.)+dz*dz)-.7*y);
        }
    }
    if (kind==Leaves) {
        float crown=smoothstep(1.,8.8,y);
        base=mix(vec3(dot(base,vec3(.30,.58,.12))),base,.74);
        ambient=(vec3(.21,.238,.21)+vec3(1.17,1.14,.95)*crown)*windowFill;
        direct=.22*abs(dot(n,sun));
    }
    // Use the Blinn-Phong half vector for material-dependent highlights.
    float gloss=kind==Metal?88.:(kind==Floor?18.:(kind==Linen?9.:38.));
    float specular=kind==Metal?.52:(kind==Linen?.007:.057);
    float highlight=pow(max(dot(n,normalize(v+sun)),0.),gloss);
    if(kind==Linen){direct*=.56;ambient*=.84;}
    vec3 energy=pow(max(base,vec3(0)),vec3(2.2))*(ambient+sunColor*direct);
    energy+=specular*highlight*lit*sunColor*.466;
    if(kind==Metal){
        energy+=roomFill*vec3(.089,.092,.102)*pow(1.-abs(dot(n,v)),2.);
        vec3 refl=reflect(-v,n);
        energy+=vec3(.107,.099,.085)*pow(max(0.,refl.y),9.)*(outside?windowFill:roomFill);
    }
    if(kind==Linen)energy+=roomFill*vec3(.045)*pow(1.-abs(dot(n,v)),3.);
    if(kind==Floor || kind==Oak || kind==Veneer || kind==Desktop) {
        vec3 r=reflect(-v,n);
        float k=(-8.65-x)/min(-.0001,r.x);
        vec3 hit=position+k*r;
        float sheen=smoothstep(-12.,-8.,hit.z)*(1.-smoothstep(8.,13.,hit.z))*
                    smoothstep(-1.,1.,hit.y)*(1.-smoothstep(7.,10.,hit.y));
        float f=pow(1.-abs(dot(n,v)),3.);
        energy+=windowFill*(.018+.115*f)*sheen*skyFill;
    }
    // Compress illumination before applying the paper albedo to protect fine strokes.
    if(kind==StudyPaper){
        vec3 paperLight=ambient+sunColor*.78*direct;
        vec3 white=.35+.67*paperLight/(.75+paperLight);
        vec3 ink=clamp(base*1.14-.14,vec3(.012),vec3(1));
        color=vec4(pow(white,vec3(1./2.2))*ink,1.);
        return;
    }
    vec3 high=max(energy-.54,vec3(0));
    energy=min(energy,vec3(.54))+high/(1.+high*2.18);
    vec3 rgb=pow(max(energy,vec3(0)),vec3(1./2.2));
    if(outside){
        if(kind==Floor && n.y>.95 && y<.03 && weather.y>0.){
            // Ripples grow and fade across wet paving.
            float skyReflect=pow(1.-clamp(dot(n,v),0.,1.),3.);
            float variation=texture(stone,position.xz*.19).r;
            vec3 wet=mix(rgb*.63,horizon,.11+skyReflect*.46*variation);
            float rings=ripple(position.xz*3.2,weather.z)+ripple(position.xz*4.7+7.,weather.z*.74);
            rgb=mix(rgb,wet+vec3(.12,.15,.18)*rings,weather.y);
        }
        float dist=length(eye-position);
        float mist=.42*smoothstep(12.,60.,dist)+(.13*weather.x+.31*weather.y)*smoothstep(4.,38.,-x);
        rgb=mix(rgb,horizon,mist);
    }
    if(!outside) rgb=(rgb-.42)*1.054+.406;
    color=vec4(rgb,coverage);
}
