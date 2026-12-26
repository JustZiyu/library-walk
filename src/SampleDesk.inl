// Desk props and contact shadows share the same local coordinates.
const DeskLayout& deskLayout(int id) {
    using namespace Plan::Sample;
    constexpr Vec3 none{9,0,9};
    constexpr auto at=[](int x,int z){return Vec3{x*.001f,deskY,z*.001f};};
    static constexpr DeskLayout seats[2*rows]={
        // Laptop, book, notes, bottle, mouse, pen, two angles and three image indices.
        {computer,      textbook,      notes,         bottle,        mousePos,      pencil,         bookYaw,notesYaw, 3, 0, 0}, // 01
        {none,          at(-212,82),   at(222,100),   at(512,-186),  none,          at(399,143),    -10, 7, -1, 2, 1}, // 02
        {none,          none,          none,          none,          none,          none,           0, 0, -1, -1, -1}, // 03
        {at(-91,28),    none,          at(313,98),    at(-440,-76),  none,          at(500,105),    0, -11, 0, -1, 2}, // 04
        {at(6,52),      at(-460,17),   none,          none,          at(275,114),   none,           -3, 0, 1, 1, -1}, // 05
        {none,          at(-62,115),   none,          at(-507,-75),  none,          at(249,106),    2, 0, -1, 0, -1}, // 06
        {none,          at(297,55),    at(-140,92),   none,          none,          at(-325,129),   12, -5, -1, 1, 3}, // 07
        {at(-63,28),    none,          at(390,82),    at(599,-128),  at(199,99),    at(580,102),    0, -13, 2, -1, 4}, // 08
        {none,          none,          none,          none,          none,          none,           0, 0, -1, -1, -1}, // 09
        {at(-112,14),   at(376,43),    none,          at(-566,-165), none,          at(-370,149),   7, 0, 3, 0, -1}, // 10
        {at(12,45),     none,          at(418,77),    none,          at(248,113),   at(589,124),    0, -3, 0, -1, 2}, // 11
        {none,          at(-305,26),   at(126,134),   at(-615,-108), none,          at(303,135),    -6, -10, -1, 2, 1}, // 12
    };
    return seats[id];
}

// The seat labels occupy a five by four grid of 384 by 128 pixel cells.
void studyNumber(Mesh& m,Vec3 center,Vec3 across,Vec3 vertical,int id) {
    Vec3 a=across*.5f,b=vertical*.5f;
    float u=.5f+(id%5)*384.f/4096.f, v=.5f-(id/5)*128.f/4096.f;
    m.quad(center-a-b,center+a-b,center+a+b,center-a+b,{0xffffff,StudyPaper},
           {u+2.f/4096.f,v-126.f/4096.f},{u+382.f/4096.f,v-2.f/4096.f});
}

void studyNote(Mesh& m,Vec3 center,float yaw,int page){
    auto start=m.vertices.size();
    // The writing pad fits a sheet of A4 paper.
    constexpr unsigned backing[]={0x395454,0x684338,0x3c4656,0x44332f,0x474945};
    m.slab({0,.0021f,0},{.220f,.0042f,.310f},.007f,.0009f,{backing[page]});
    m.box({0,.0056f,0},{.210f,.0028f,.297f},0xd8d0bb);
    m.box({.104f,.0062f,-.097f},{.021f,.0007f,.042f},0xbf824d);
    Vec3 a{.105f,0,0},b{0,0,-.1485f},p{0,.0073f,0};
    // The first notepad and the four alternatives occupy separate atlas regions.
    Vec2 lo{.5005f,.5005f},hi{.9995f,.9995f};
    if(page>0){
        float u=(page-1)*.125f;
        lo={u+.0005f,.0005f};
        hi={u+.1245f,.187f};
    }
    m.quad(p-a-b,p+a-b,p+a+b,p-a+b,{0xffffff,StudyPaper},lo,hi);
    m.transform(start,translate(center)*rotateY(yaw));
}

namespace {
using namespace Plan::Sample;
constexpr Surface felt{0xbcb2a2,Linen}, iron{0x333333,Metal}, bronze{0xad8a53,Metal};

// Parameterize the screen path by distance around the curved sides.
Rail screenPath(float t) {
    constexpr float straight=half-corner, r=corner+gap+padding;
    constexpr float joinZ=rear+corner, bend=straight+r*pi*.5f;
    float d=std::abs(t)*(bend+tip-joinZ);
    float a=std::clamp((d-straight)/r,0.f,pi*.5f);
    float x=std::min(d,straight)+r*std::sin(a);
    float z=joinZ-r*std::cos(a)+std::max(0.f,d-bend);
    float u=std::clamp((d-.69f)/(bend+tip-joinZ-.69f),0.f,1.f);
    float h=1.420f-.51f*u*u*(3.f-2.f*u);
    return {{std::copysign(x,t),0,z},.038f,h,0};
}

// Round the tube cross section while leaving the straight spans unsubdivided.
void legTube(Mesh& m,float x,float z) {
    Vec3 low{x,.018f,z},high{x,.686f,z};
    constexpr float r=.005f;
    Vec3 last{},normal{};
    for(int k=0;k<=16;k++){
        int cornerIndex=(k%16)/4;
        float a=(cornerIndex+(k%4)/3.f)*pi*.5f;
        Vec3 n{std::cos(a),0,std::sin(a)};
        Vec3 p=Vec3{(cornerIndex==1 || cornerIndex==2)?-.0135f:.0135f,0,
                    cornerIndex<2?.014f:-.014f}+n*r;
        if(k){
            Vertex l{low+last,normal,iron.color,{},Metal},h{high+last,normal,iron.color,{},Metal};
            Vertex nextL{low+p,n,iron.color,{},Metal},nextH{high+p,n,iron.color,{},Metal};
            for(auto v:{l,h,nextH,l,nextH,nextL})m.vertices.push_back(v);
        }
        last=p;
        normal=n;
    }
}

void deskStructure(Mesh& m,int id) {
    // The fabric screen follows the same corners as the desktop.
    cushionShell(m,screenPath,112,padding,felt);
    writingTop(m,id);
    constexpr float underside=deskY-thick;
    for(float side:{-1.f,1.f}){
        float x=foot*side;
        for(float z:{-.383f,.292f}) {
            legTube(m,x,z);
            m.box({x,.009f,z},{.044f,.018f,.045f},dark);
            m.box({x,.033f,z},{.038f,.007f,.039f},bronze);
        }
        m.rounded({x,underside-.019f,-.049f},{.048f,.038f,.792f},.004f,iron);
        m.box({x,.104f,-.045f},{.027f,.033f,.673f},iron);
        for(float z:{-.205f,.234f})
            m.box({side*.94f,.686f,z},{.132f,.02f,.052f},iron);
        for(float z:{-.286f,.389f}){
            Vec3 p{side*(half+gap+padding),0,z};
            m.rod(p,p+up*.04f,.022f,.022f,dark,16);
        }
        Vec3 seam{side*.637f,.067f,rear-gap+.0003f};
        m.rod(seam,{seam.x,1.397f,seam.z},.0015f,.0015f,0x897d6d,8);
        Vec3 leg{side*.47f,0,rear-gap-padding};
        m.rod(leg,leg+up*.04f,.022f,.022f,dark,16);
    }
    for(float z:{-.374f,.193f})
        m.box({0,underside-.017f,z},{2*foot,.034f,.028f},iron);
    m.box({0,.642f,-.498f},{1.37f,.017f,.136f},iron);
    for(float side:{-.6f,.6f})m.box({side,.678f,-.50f},{.016f,.075f,.125f},iron);

    // The light and the diffuser share placement constants.
    for(float s:{-1.f,1.f}){
        m.rounded({s*.327f,barY+.016f,rear+.022f},{.022f,.023f,.069f},.004f,dark);
        m.rounded({s*(barHalf+.004f),barY+.016f,barZ},{.008f,.034f,.061f},.003f,bronze);
    }
    m.rounded({0,barY+.017f,barZ},{2*barHalf,.032f,.06f},.006f,dark);
    m.rounded({0,barY,barZ+.006f},{2*barHalf-.017f,.009f,.048f},.003f,light);
    m.box({0,barY+.003f,barZ+.0304f},{2*barHalf-.022f,.004f,.001f},light);
    sockets(m,{-.439f,.847f,rear+.005f});
    Vec3 g={-.562f,deskY,-.528f};
    m.rod(g,g+up*.002f,.031f,.031f,iron,32);
    m.rod(g+up*.002f,g+up*.003f,.029f,.029f,{0x7d7267,Metal},32);
    m.box(g+Vec3{0,.0036f,0},{.03f,.0015f,.009f},0x221f1c);
    Vec3 c{.531f,1.069f,rear};
    m.rounded(c,{.171f,.050f,.009f},.004f,iron);
    c.z+=.0048f;
    studyNumber(m,c,{.1428f,0,0},{0,.0476f,0},id);
    for(float x:{-.079f,.079f})m.rod(c+Vec3{x,0,-.001f},c+Vec3{x,0,.001f},.002f,.002f,bronze,10);
}

// Lay the middle of the slack cable one radius above the desk.
void chargingLead(Mesh& m) {
    Vec3 plug=computer+Vec3{-.196f,.011f,-.067f};
    m.rounded(plug,{.019f,.007f,.010f},.002f,iron);
    Vec3 p=plug+Vec3{-.009f,0,0};
    auto curve=[&](Vec3 b,Vec3 c,Vec3 end){
        Vec3 start=p;
        for(int i=1;i<=18;i++){
            float t=float(i)/18.f,s=1-t;
            Vec3 next=start*(s*s*s)+b*(3*s*s*t)+c*(3*s*t*t)+end*(t*t*t);
            m.rod(p,next,.0022f,.0022f,dark,8);
            p=next;
        }
    };
    float h=deskY+.0023f;
    curve({-.254f,deskY+.009f,-.062f},{-.234f,h,-.14f},{-.324f,h,-.199f});
    curve({-.472f,h,-.337f},{-.349f,h,-.398f},{-.367f,h,-.481f});
    curve({-.386f,h,-.553f},{-.384f,.837f,-.535f},{-.384f,.837f,-.586f});
    m.rounded({-.384f,.837f,-.596f},{.016f,.008f,.022f},.002f,iron);
}

void deskMouse(Mesh& m,Vec3 position) {
    // Join elliptical cross sections to shape the mouse.
    auto start=m.vertices.size();
    m.slab({0,.003f,0},{.062f,.006f,.109f},.029f,.001f,dark);
    auto point=[](float a,float b){
        float w=std::cos(b),x=.033f*std::sin(a)*w,z=.056f*std::cos(a)*w;
        float y=.005f+.031f*std::sin(b)*(1+z*4.9f);
        return Vertex{{x,y,z},unit({x/.00109f,(y-.005f)/.00096f,z/.00314f-.146f}),
                      {.23f,.235f,.24f},{0,0},Paint};
    };
    for(int i=0;i<32;i++)for(int j=0;j<12;j++){
        float a=i*pi/16,b=j*pi/24;
        auto v=point(a,b),w=point(a+pi/16,b),x=point(a+pi/16,b+pi/24),y=point(a,b+pi/24);
        for(auto q:{v,w,x,v,x,y})m.vertices.push_back(q);
    }
    m.rod({-.0035f,.024f,-.022f},{.0035f,.024f,-.022f},.009f,.009f,0x181919,18);
    for(int j=0;j<10;j++){
        auto top=[&](int k){
            float t=pi*(.07f+.041f*k);
            float z=-.056f*std::cos(t);
            return Vec3{0,.005f+.031f*std::sin(t)*(1+z*4.9f),z};
        };
        m.rod(top(j),top(j+1),.00045f,.00045f,0x111111,6);
    }
    m.transform(start,translate(position)*rotateY(-6.f));
}

void makeStudyDesk(Mesh& m,int id) {
    // All twelve desks share a mesh design and a distinct set of props.
    const auto& setup=deskLayout(id);
    m.vertices.reserve(60000 + (setup.screen>=0?32000:0));
    deskStructure(m,id);
    if(setup.screen>=0){
        laptop(m,setup.computer,0,setup.screen,id==3 || id==7 || id==9);
        if(id==0)chargingLead(m);
    }
    if(setup.bookPage>=0){
        auto first=m.vertices.size();
        studyBook(m,{},setup.bookPage,true);
        m.transform(first,translate(setup.textbook)*rotateY(setup.bookYaw));
    }
    if(setup.notePage>=0)studyNote(m,setup.notes,setup.notesYaw,setup.notePage);
    if(setup.pencil.y>0)pen(m,setup.pencil,13.f);
    if(setup.mousePos.y>0)deskMouse(m,setup.mousePos);
    if(setup.bottle.y>0){
        constexpr unsigned colors[]={0x51575a,0x604e42,0x464142,0xb6ab98,0x424e56,0x516366};
        Vec3 cup=setup.bottle;
        m.rod(cup,cup+up*.004f,.054f,.054f,{0x624738,Oak},28);
        tumbler(m,cup+up*.004f,colors[id%6]);
    }
}
}
