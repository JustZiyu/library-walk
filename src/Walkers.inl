// Pedestrians walk along local +Z. All body dimensions are in meters.
namespace CampusWalk {
struct Style {
    float z, direction, size, stride;
    unsigned coat, trousers, bag, canopy;
    int hair, lastPeriod;
};
constexpr Style styles[Walkers::count]={
    {  3.74f, 1, .951f,1.31f,0xbd503f,0x354352,0xe5cc9d,0xc24432,1,2},
    {  9.16f,-1,1.023f,1.35f,0x477387,0x353942,0x28394a,0x305b83,0,2},
    { -6.82f, 1,1.006f,1.34f,0xe3c187,0x394659,0x446156,0xd19332,2,1},
    { -2.72f,-1, .934f,1.30f,0x5d8672,0x3c4041,0x844738,0x597c68,3,0},
    { 18.20f, 1, .968f,1.33f,0xe6dfcd,0x476483,0x744337,0xeed5a0,1,0},
    { 18.87f,-1,1.038f,1.36f,0x79668c,0x393e4c,0x272d34,0x6d568b,4,1},
    {-19.27f, 1, .983f,1.32f,0x394a6c,0x947d61,0xb3814d,0x437694,0,2},
    {-14.70f,-1, .935f,1.30f,0xd28a40,0x433e45,0x353d4c,0xe2974d,3,2},
    {  1.12f, 1, .974f,1.34f,0x60988f,0x333733,0x56352f,0x477979,2,1},
    { -5.21f,-1,1.021f,1.35f,0xa36b51,0x2d3f51,0xd0b997,0xb85a43,4,0}
};

Mat4 scale(float s) {
    Mat4 m;
    m.m[0]=m.m[5]=m.m[10]=s;
    return m;
}
float ease(float x) {
    x=std::clamp(x,0.f,1.f);
    return x*x*(3.f-2.f*x);
}

// Each cross section stores two radii and a height. Neighboring slopes define the normals.
void form(Mesh& m,Vec3 center,Surface s,std::initializer_list<Vec3> rings,int n=12) {
    Vertex prev[17],now[17];
    for(auto p=rings.begin();p!=rings.end();++p){
        Vec3 slope=*(p+1==rings.end()?p:p+1)-*(p==rings.begin()?p:p-1);
        for(int i=0;i<=n;++i){
            float a=2*pi*i/n,c=std::cos(a),b=std::sin(a);
            float nx=c/p->x,nz=b/p->z;
            Vec3 normal=unit({nx,-(c*nx*slope.x+b*nz*slope.z)/slope.y,nz});
            Vec3 q{p->x*c,p->y,p->z*b};
            now[i]={center+q,normal,s.color,{a*p->x,p->y},float(s.kind)};
            if(!i)continue;
            if(p==rings.begin()){
                m.triangle(center+up*p->y,now[i-1].position,now[i].position,s);
            } else {
                auto& v=m.vertices;
                v.push_back(prev[i-1]);v.push_back(now[i-1]);v.push_back(now[i]);
                v.push_back(prev[i-1]);v.push_back(now[i]);v.push_back(prev[i]);
            }
            if(p+1==rings.end())m.triangle(center+up*p->y,now[i].position,now[i-1].position,s);
        }
        std::copy(now,now+n+1,prev);
    }
}
void oval(Mesh& m,Vec3 c,Vec3 r,Surface s,int n=8) {
    form(m,c,s,{{.23f*r.x,-.974f*r.y,.23f*r.z},{.80f*r.x,-.60f*r.y,.80f*r.z},
                {r.x,0,r.z},{.80f*r.x,.60f*r.y,.80f*r.z},{.23f*r.x,.974f*r.y,.23f*r.z}},n);
}

void faceAndHair(Mesh& m,const Style& a,Surface skin) {
    Surface hair=a.hair==1?0x422b24U:(a.hair==3?0x55382eU:0x26232aU);
    form(m,{},skin,{{.033f,-.114f,.057f},{.068f,-.079f,.088f},{.085f,-.013f,.101f},
                    {.083f,.054f,.096f},{.058f,.094f,.074f},{.025f,.110f,.037f}},16);
    oval(m,{0,-.038f,.098f},{.014f,.022f,.015f},skin);
    oval(m,{0,-.069f,.090f},{.021f,.003f,.004f},0x9c5d52);
    for(float side:{-1.f,1.f}){
        float x=.034f*side;
        oval(m,{x,-.015f,.093f},{.008f,.005f,.004f},0x33231e);
        m.rod({x*.67f,-.002f,.098f},{x*1.39f,.001f,.085f},.003f,.003f,hair,5);
        oval(m,{.084f*side,-.032f,-.002f},{.014f,.023f,.015f},skin);
        oval(m,{.076f*side,.024f,-.010f},{.016f,.047f,.066f},hair);
    }
    oval(m,{0,.056f,-.013f},{.096f,.078f,.119f},hair,14);
    oval(m,{0,.011f,-.069f},{.085f,.097f,.058f},hair,12);
    oval(m,{-.022f,.045f,.069f},{.069f,.031f,.044f},hair,10);
    if(a.hair==1){
        oval(m,{0,.058f,-.126f},{.049f,.045f,.056f},hair);
        m.rod({0,.047f,-.151f},{0,-.170f,-.197f},.040f,.023f,hair,10);
        m.rod({0,.039f,-.151f},{0,.023f,-.155f},.044f,.044f,0xb57d49,10);
    }else if(a.hair==2){
        oval(m,{0,.077f,-.006f},{.103f,.072f,.128f},{a.bag,Linen},14);
        oval(m,{0,.043f,.108f},{.085f,.009f,.073f},a.bag,12);
    }else if(a.hair==3){
        oval(m,{0,-.033f,-.064f},{.100f,.138f,.077f},hair,12);
        for(float side:{-1.f,1.f})oval(m,{.082f*side,-.042f,.004f},{.023f,.117f,.073f},hair);
    }else if(a.hair==4){
        for(float side:{-1.f,1.f}){
            m.rod({.094f*side,-.026f,0},{.083f*side,.095f,0},.011f,.010f,0x242630,7);
            oval(m,{.102f*side,-.026f,0},{.024f,.043f,.041f},0xe7d9be);
        }
    }
}

void jacket(Mesh& m,const Style& a,Surface skin) {
    Surface cloth{a.coat,Linen},bag{a.bag,Linen};
    form(m,{},{a.trousers,Linen},{{.132f,-.088f,.084f},{.165f,-.026f,.113f},{.158f,.09f,.108f}});
    form(m,{},cloth,{{.173f,.002f,.119f},{.178f,.044f,.123f},{.151f,.192f,.108f},
                     {.181f,.354f,.126f},{.196f,.463f,.111f},{.158f,.500f,.093f},
                     {.079f,.533f,.079f}},16);
    m.rod({0,.497f,.009f},{0,.630f,.022f},.062f,.054f,skin,12);
    oval(m,{0,.509f,-.030f},{.121f,.044f,.135f},cloth,12);
    if(a.hair==1 || a.hair==3){
        oval(m,{0,.532f,.023f},{.110f,.046f,.109f},{0xe8cda3,Linen},12);
        m.rod({-.052f,.495f,.106f},{-.084f,.309f,.123f},.024f,.030f,{0xe8cda3,Linen},8);
    }else{
        m.rod({0,.479f,.106f},{0,.356f,.127f},.004f,.004f,0xe3dbc9,6);
        m.rod({0,.356f,.127f},{0,.181f,.110f},.004f,.004f,0xe3dbc9,6);
        m.rod({0,.181f,.110f},{0,.014f,.122f},.004f,.004f,0xe3dbc9,6);
    }
    // Attach backpack details to the moving torso.
    m.rounded({0,.267f,-.167f},{.307f,.415f,.185f},.077f,bag);
    m.rounded({0,.195f,-.266f},{.250f,.175f,.060f},.027f,bag);
    m.rod({-.105f,.239f,-.297f},{.105f,.239f,-.297f},.005f,.005f,0x494447,6);
    m.box({.078f,.223f,-.301f},{.009f,.032f,.005f},0xc9bb95);
    m.box({0,.328f,-.260f},{.067f,.032f,.008f},0xd8b482);
    for(float side:{-1.f,1.f}){
        float x=.115f*side;
        Vec3 points[]={{x,.371f,-.160f},{x,.509f,-.072f},{x,.525f,.028f},
                       {x,.438f,.094f},{x,.281f,.089f},{x*1.37f,.155f,-.033f},{x,.140f,-.162f}};
        for(int k=0;k<6;k++)m.rod(points[k],points[k+1],.017f,.017f,bag,7);
    }
}

void arm(Mesh& upper,Mesh& lower,Surface coat,Surface skin) {
    form(upper,{},coat,{{.056f,-.322f,.056f},{.068f,-.237f,.071f},{.077f,-.052f,.078f},
                       {.069f,.016f,.068f},{.032f,.054f,.034f}},10);
    form(lower,{},coat,{{.042f,-.276f,.045f},{.047f,-.228f,.048f},{.065f,-.119f,.065f},
                       {.061f,-.004f,.064f},{.041f,.039f,.044f}},10);
    lower.rod({0,-.276f,0},{0,-.255f,0},.043f,.044f,{0xe1d7c6,Linen},10);
    oval(lower,{0,-.314f,0},{.033f,.072f,.044f},skin);
    oval(lower,{0,-.310f,.033f},{.021f,.037f,.021f},skin);
}
void leg(Mesh& thigh,Mesh& shin,Mesh& shoe,const Style& a) {
    Surface pants{a.trousers,Linen};
    form(thigh,{},pants,{{.046f,-.486f,.049f},{.064f,-.444f,.069f},{.075f,-.250f,.081f},
                          {.087f,-.096f,.099f},{.085f,.040f,.094f}},10);
    form(shin,{},pants,{{.054f,-.422f,.062f},{.052f,-.395f,.057f},{.065f,-.170f,.076f},
                         {.063f,-.033f,.069f},{.057f,.031f,.062f}},10);
    constexpr Surface sole{0xe4ded3};
    shoe.rod({0,.057f,0},{0,.157f,0},.042f,.044f,sole,10);
    shoe.rounded({0,.017f,.050f},{.111f,.034f,.260f},.016f,sole);
    form(shoe,{0,0,.048f},a.hair%2?0xe2d6c6U:0x333944U,
        {{.054f,.031f,.128f},{.052f,.066f,.123f},{.035f,.086f,.061f}},12);
    oval(shoe,{0,.076f,-.002f},{.050f,.045f,.074f},a.bag);
    for(int k=0;k<3;k++){
        Vec3 p{0,.098f-.009f*k,.053f+.018f*k};
        shoe.rod(p-Vec3{.031f,0,0},p+Vec3{.031f,0,0},.003f,.003f,sole,5);
    }
}

// Let the canopy sag slightly between the ribs.
void parasol(Mesh& m,unsigned color) {
    constexpr Surface frame{0x3f3c3b,Metal};
    m.rod({0,-.082f,0},{0,.889f,0},.006f,.006f,frame,8);
    m.rod({0,-.098f,0},{0,.038f,0},.014f,.014f,0x44332b,8);
    auto point=[](int i,int j){
        constexpr float radius[]={.011f,.276f,.464f,.552f};
        constexpr float y[]={.855f,.816f,.746f,.655f};
        float a=2*pi*i/24;
        float r=radius[j]-(i%3 && j==3?.020f:0.f);
        return Vec3{r*std::cos(a),y[j]-(i%3 && j==3?.015f:0.f),r*std::sin(a)};
    };
    for(int i=0;i<24;i++){
        Surface cloth{color};
        if((i/3)%2)cloth.color=cloth.color*.85f;
        for(int j=0;j<3;j++){
            Vec3 a=point(i,j),b=point(i+1,j),c=point(i+1,j+1),d=point(i,j+1);
            m.quad(a,b,c,d,cloth);
            if(i%3==0)m.rod(a,d,.004f,.003f,frame,5);
            if(j==2)m.rod(c,d,.004f,.004f,0xe6d7bd,5);
        }
        if(i%3==0)m.rod({0,.597f,0},point(i,2),.003f,.003f,frame,5);
    }
}

void footShade(Mesh& m) {
    constexpr float x=.151f,z=.258f;
    m.quad({-x,0,z},{x,0,z},{x,0,-z},{-x,0,-z},{0,Contact},{-x,-z},{x,z});
    for(auto& v:m.vertices)v.color={x,z,2.f};
}

// Join the two straight lanes with semicircles to preserve position and heading.
Mat4 route(const Style& a,float x,double distance,float& z) {
    constexpr float end=23.f,r=.662f,straight=2*end,half=straight+pi*r;
    double start=a.direction>0?end+a.z:half+end-a.z;
    float s=float(std::fmod(start+distance,2*half));
    float side=s<half?1.f:-1.f;
    if(side<0)s-=half;
    float angle=std::max(0.f,s-straight)/r;
    z=side*(s<straight?s-end:end+r*std::sin(angle));
    float yaw=side<0?180.f:0.f;
    return translate({x+side*r*std::cos(angle),-.0377f,z})*rotateY(yaw-angle*180.f/pi)*scale(a.size);
}
}

void Library::buildWalkers() {
    walkers.firstNode=int(nodes.size());
    for(int i=0;i<Walkers::count;i++){
        auto& student=walkers.students[i];
        const auto& a=CampusWalk::styles[i];
        constexpr unsigned complexion[]={0xe9b38e,0xd39872,0xc08660,0xe6ae8a};
        Surface skin{complexion[i%4]};
        student.root=addNode();
        student.body=addNode({},student.root);
        student.head=addNode({},student.body);
        student.umbrella=addNode({},student.body);
        CampusWalk::jacket(nodes[student.body].solid,a,skin);
        CampusWalk::faceAndHair(nodes[student.head].solid,a,skin);
        CampusWalk::parasol(nodes[student.umbrella].solid,a.canopy);
        for(auto& limb:student.limbs){
            limb.thigh=addNode({},student.root);
            limb.shin=addNode({},limb.thigh);
            limb.shoe=addNode({},student.root);
            limb.shade=addNode({},student.root);
            limb.sleeve=addNode({},student.body);
            limb.forearm=addNode({},limb.sleeve);
            CampusWalk::arm(nodes[limb.sleeve].solid,nodes[limb.forearm].solid,{a.coat,Linen},skin);
            CampusWalk::leg(nodes[limb.thigh].solid,nodes[limb.shin].solid,nodes[limb.shoe].solid,a);
            CampusWalk::footShade(nodes[limb.shade].glass);
        }
    }
}

void Library::moveWalkers(float dt) {
    using CampusWalk::ease;
    const bool reset=walkers.elapsed==0;
    walkers.elapsed+=dt;
    double t=walkers.elapsed;
    for(int i=0;i<Walkers::count;i++){
        auto& student=walkers.students[i];
        const auto& a=CampusWalk::styles[i];
        bool nearPath=i<8;
        double distance=t*(nearPath?1.236:1.101)+.34*(std::sin(t*.54+i)-std::sin(double(i)));
        float z;
        Mat4 root=CampusWalk::route(a,nearPath?-11.28f:-27.38f,distance,z);
        // Change pedestrian density only near the ends of the path.
        if(reset || std::abs(z)>21)student.present=period<=a.lastPeriod;
        nodes[student.root].local=student.present?root:translate({0,-140,0});
        if(!student.present)continue;
        float phase=float(std::fmod(distance/(a.stride*a.size)+.178*i+.06,1.));
        float angle=2*pi*phase,sway=std::sin(angle);
        float hip=.941f-.034f*std::cos(2*angle-.10f);
        float water=rain-.022f*(i%4);
        float lift=ease(water/.48f);
        float stem=ease((water-.27f)/.26f);
        float spread=ease((water-.52f)/.39f);
        nodes[student.body].local=translate({-.011f*sway,hip,0})*
            rotateY(-4.3f*std::cos(angle))*rotateZ(1.05f*sway)*rotateX(3.2f);
        nodes[student.head].local=translate({0,.665f,.026f})*
            rotateY(8.f*float(std::sin(.78*t+i)))*rotateX(-1.f+1.4f*std::sin(2*angle));
        for(int k=0;k<2;k++){
            const auto& limb=student.limbs[k];
            float side=k?1.f:-1.f;
            float p=std::fmod(phase+.5f*k,1.f);
            // Cancel root motion during stance, then swing the foot along a smooth arc.
            float swing=std::max(0.f,(p-.54f)/.46f);
            float forward=a.stride*(.27f-p+ease(swing));
            float arc=std::sin(pi*swing);
            float roll=-7.f*(1-ease(p/.11f))+19.f*ease((p-.425f)/.115f)+
                       10.f*arc-26.f*ease((swing-.16f)/.65f);
            float pivot=roll<0?-.080f:.180f;
            float offset=side*.091f;
            Mat4 shoe=translate({offset,.100f*arc*arc,forward+pivot})*
                rotateX(roll)*translate({0,0,-pivot});
            nodes[limb.shoe].local=shoe;
            nodes[limb.shade].local=translate({offset,.0023f,forward+.048f})*
                CampusWalk::scale(1.f-.53f*arc);
            // Solve the knee bend from the hip-to-ankle distance.
            Vec3 ankle=shoe.point({0,.085f,0});
            float h=hip-ankle.y;
            constexpr float len=.452f;
            float axis=std::atan2(ankle.z,h)*180.f/pi;
            float bend=std::acos(std::clamp(std::hypot(h,ankle.z)/(2*len),0.f,1.f))*180.f/pi;
            nodes[limb.thigh].local=translate({offset,hip,0})*rotateX(-axis-bend);
            nodes[limb.shin].local=translate({0,-len,0})*rotateX(2*bend);
            // Swing the arms opposite the legs and anchor the umbrella to the raised hand.
            float wave=std::cos(2*pi*p-.18f);
            float grip=k?lift:0.f;
            float upper=(5.f+19.f*wave)*(1-grip)-10.f*grip;
            float elbow=(-15.f+6.f*wave)*(1-grip)-103.f*grip;
            Mat4 arm=translate({.192f*side,.460f,0})*rotateZ(side*5.f)*rotateX(upper);
            Mat4 forearm=translate({0,-.302f,0})*rotateX(elbow);
            nodes[limb.sleeve].local=arm;
            nodes[limb.forearm].local=forearm;
            if(k){
                Vec3 hand=(arm*forearm).point({0,-.316f,0});
                // Extend the shaft before opening the canopy to keep it clear of the head.
                Mat4 opening=CampusWalk::scale(.028f+.972f*spread);
                opening.m[5]=stem;
                nodes[student.umbrella].local=stem<.001f?translate({0,-150,0}):
                    translate(hand)*rotateZ(10.f)*rotateX(-19.f)*opening;
            }
        }
    }
}
