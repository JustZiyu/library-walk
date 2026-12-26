#include "Library.h"
#include "Furnishings.h"
#include <random>

using namespace Plan;
namespace {
// Vertical veneer and flat panels use different grain directions.
constexpr Surface walnut{0x634638,Oak}, deep{0x3e3029,Oak}, trim{0x936a50,Oak};
constexpr Surface column{0x514037,Veneer}, edge{0x45352e,Veneer};
constexpr Surface wall{0xede9df}, plaster{0xdcd6cc}, floorFinish{0xb9b8b4,Floor};
constexpr Surface black{0x262525,Metal}, steel{0x484441,Metal}, brass{0xb3996b,Metal};
constexpr Surface grey{0x656361,Linen}, soft{0x938e88,Linen}, seat{0x424346,Linen};
constexpr Surface lampWhite{0xffe6c1,Glow}, white{0xeae3d5}, pane{0xa3b6bc,Glass};
constexpr float lowerLength=.295f, upperLength=.331f;

void beam(Mesh& m, Vec3 a, Vec3 b,float w,Surface s) {
    m.rod(a,b,w,w,s,10);
}
// Vary spine depth against a dark backing inside each shelving bay.
void shelf(Mesh& m,float left,float right,float bottom,float top,float face,int levels,int seed) {
    std::mt19937 gen(seed);
    constexpr unsigned ink[]={0xd7cdb5,0xa37b62,0x684644,0x45535e,0x555751,0x85705e,
        0x7b3930,0xcebca8,0x577073,0x455264,0xb5a98e,0x908679,0xa8a399,0x454349,
        0x997961,0x45525b,0xada387,0x355266,0xb89977,0x804632,0x8c8d89,0xe3dbc9};
    float span=right-left, pitch=(top-bottom)/levels, mid=(left+right)*.5f;
    m.box({mid,(bottom+top)*.5f,face-.31f},{span,top-bottom,.04f},deep);
    for(int k=0;k<2;k++)
        m.box({k?right:left,(top+bottom)*.5f,face-.152f},{.025f,top-bottom,.34f},edge);
    for(int j=0;j<=levels;j++) {
        float y=bottom+j*pitch;
        m.box({mid,y,face-.145f},{span,.032f,.362f},deep);
        m.box({mid,y+.002f,face+.038f},{span,.023f,.009f},walnut);
        if(j>0 && (j%3==1 || j==levels))
            m.box({mid,y-.02f,face+.012f},{span-.054f,.006f,.009f},lampWhite);
        if (j==levels) break;
        unsigned col=ink[gen()%std::size(ink)];
        float x=left+.023f;
        // Mix upright books, horizontal journals and leaning volumes.
        if(gen()%9==0){
            int copies=2+gen()%4;
            for(int i=0;i<copies;i++){
                float w=.214f+.004f*(gen()%8),z=face-.125f-.004f*(gen()%8);
                float midX=x+.131f+.002f*(gen()%7),base=y+.016f+.034f*i;
                Surface cover=ink[gen()%std::size(ink)];
                m.box({midX,base+.017f,z},{w-.004f,.027f,.18f},0xd2c6af);
                for(float a:{.00175f,.03225f})m.box({midX,base+a,z},{w,.0035f,.19f},cover);
                m.box({midX,base+.017f,z+.093f},{w,.034f,.006f},cover);
            }
            x+=.27f;
        }
        while(x<right-.052f) {
            if(gen()%4) col=ink[gen()%std::size(ink)];
            float width=std::min(.022f+.001f*(gen()%35),right-x-.015f);
            float h=std::min(pitch-.047f,.199f+.001f*(gen()%99));
            float z=face-.012f-.001f*(gen()%44);
            bool lean=(gen()%25==0 && right-x>.172f);
            float xc=x+width*.5f;
            auto bookStart=m.vertices.size();
            // The spine atlas has 32 label variants.
            m.box({xc,y+.016f+h*.5f,z-.102f},{width,h,.204f},col);
            float u=(1.f+(gen()%32)/32.f)/3.f;
            float a=y+.016f, b=x+width, f=z+.001f;
            m.quad({x,a,f},{b,a,f},{b,a+h,f},{x,a+h,f},{col,Spine},
                   {u+.00024f,.0009f},{u+.01018f,.3323f});
            float yy=a+h+.00035f;
            m.quad({x+.002f,yy,z-.003f},{b-.002f,yy,z-.003f},{b-.002f,yy,z-.201f},{x+.002f,yy,z-.201f},0xcec4b2);
            if(lean){
                Vec3 pivot{x,a,z};
                m.transform(bookStart,translate(pivot)*rotateZ(-12.f)*translate(pivot*(-1.f)));
                // Rotate around the lower right corner to keep the book on the shelf.
                m.transform(bookStart,translate({0,width*std::sin(radians(12)),0}));
                x+=h*std::sin(radians(12));
            }
            x+=width+.0018f;
            if(gen()%48==0) x+=.062f;
        }
    }
}

void railing(Mesh& m,Vec3 a,Vec3 b) {
    Vec3 d=b-a;
    int count=int(std::ceil(std::sqrt(d.x*d.x+d.z*d.z)/.119f));
    for(int i=0;i<=count;i++){
        Vec3 p=a+d*(float(i)/count);
        beam(m,p,p+up*1.065f,i%9==0?.019f:.009f,black);
    }
    beam(m,a+up*1.06f,b+up*1.06f,.025f,black);
    beam(m,a+up*1.083f,b+up*1.083f,.028f,walnut);
    beam(m,a+up*.09f,b+up*.09f,.012f,black);
}

void notebook(Mesh& m,Vec3 p,unsigned c) {
    m.box(p+up*.017f,{.169f,.032f,.236f},c);
    m.box(p+Vec3{.002f,.017f,.001f},{.168f,.025f,.233f},0xd8cebc);
}
}

int Library::addNode(Mat4 local,int parent){
    // Inserting parents first makes a single forward transform pass possible.
    nodes.push_back({parent,local,{},{}}); return int(nodes.size()-1);
}

#include "Walkers.inl"

// Clouds and rain have separate transition rates.
void Library::changeWeather(){
    weather=weather==Weather::Clear ? Weather::Overcast :
            weather==Weather::Overcast ? Weather::Rain : Weather::Clear;
}
void Library::resetWeather(){
    weather=Weather::Clear;
    cloud=rain=weatherTime=0.f;
    walkers.elapsed=0;
}
void Library::updateWeather(float dt){
    weatherTime+=dt;
    float cloudTarget=weather==Weather::Clear ? 0.f : 1.f;
    float rainTarget=weather==Weather::Rain ? 1.f : 0.f;
    cloud+=std::clamp(cloudTarget-cloud,-dt*.56f,dt*.80f);
    rain+=std::clamp(rainTarget-rain,-dt*1.04f,dt*.73f);
    // Keep rainfall below cloud cover even on rapid weather changes.
    rain=std::min(rain,cloud);
}

Library::Library(){
    // Resolve all world transforms before the first frame.
    architecture(); stacks(); circulation(); hall(); discussion(); study(); landscape(); buildWalkers(); update(0,0);
}

void Library::architecture(){
    auto& shell=nodes[addNode()];
    auto& m=shell.solid;
    constexpr float midX=(west+east)/2, midZ=(back+front)/2;
    constexpr float width=east-west, depth=front-back;
    // The slab ends at ground level (y = 0).
    m.box({midX,-.12f,midZ},{width,.24f,depth},floorFinish);
    m.box({midX,roof+.1f,midZ},{width+.24f,.2f,depth+.2f},wall);
    m.box({east+.10f,roof/2,midZ},{.2f,roof,depth},wall);
    m.box({midX,roof/2,back-.10f},{width,roof,.2f},wall);
    m.box({midX,roof/2,front+.10f},{width,roof,.2f},wall);
    for(float x:{-6.1f,-3.15f,0.f,3.15f,6.1f,9.1f}){
        m.box({x,roof-.005f,midZ},{.083f,.015f,depth-.5f},black);
        for(int j=0;j<7;j++){
            float z=-8.6f+j*3.f;
            m.box({x,roof-.016f,z},{.038f,.01f,1.03f},lampWhite);
            for(float q:{-.72f,.72f}) m.rod({x,roof-.017f,z+q},{x,roof-.037f,z+q},.025f,.022f,black,12);
        }
    }
    for(float z:{-9.48f,10.48f})
        for(int i=0;i<4;i++) m.box({.16f,roof-.004f,z+.043f*i},{16.6f,.011f,.019f},steel);
    // Ceiling details follow the clear height on each floor.
    for(float x:{-7.66f,4.78f,8.94f}){
        for(float z:{-5.4f,1.58f,8.56f}){
            m.box({x,roof-.005f,z},{.144f,.014f,1.02f},steel);
            for(int i=-3;i<=3;i++)
                m.box({x+.02f*i,roof-.013f,z},{.012f,.012f,1.01f},plaster);
        }
    }
    for(float x:{-4.45f,1.74f})for(float z:{-6.49f,-.89f,4.71f,10.03f}){
        m.rod({x,roof,z},{x,roof-.019f,z},.038f,.032f,plaster);
        m.rod({x,roof-.019f,z},{x,roof-.048f,z},.009f,.009f,brass);
        m.rod({x,roof-.048f,z},{x,roof-.054f,z},.021f,.021f,steel);
    }
    // Separate the glass from the mullions so only the frames cast solid shadows.
    for(int i=0;i<=10;i++){
        float z=back+depth*i/10;
        m.box({west,roof/2,z},{.156f,roof,.06f},black);
        m.box({west+.08f,roof/2,z},{.018f,roof,.037f},steel);
    }
    for(float y:{.06f,4.11f,8.19f}) m.box({west,y,midZ},{.142f,.076f,depth},black);
    m.box({west,.055f,midZ},{.24f,.11f,depth},steel);
    shell.glass.quad({west,.06f,front},{west,.06f,back},{west,roof,back},{west,roof,front},pane);
    // The lobby faces the stacks.
    for(float sign:{-1.f,1.f}){
        float x=sign*.812f;
        m.box({x,1.455f,front-.069f},{1.61f,2.91f,.103f},column);
        m.box({sign*.169f,1.17f,front-.163f},{.035f,.785f,.047f},brass);
        m.box({sign*1.692f,1.49f,front-.094f},{.137f,2.98f,.15f},deep);
        for(int j=0;j<22;j++)m.box({sign*(1.85f+.11f*j),1.49f,front-.07f},{.075f,2.98f,.098f},edge);
    }
    m.box({0,3.02f,front-.09f},{8.5f,.085f,.168f},deep);
    m.label({0,3.79f,front-.011f},{-3.85f,0,0},{0,.9625f,0},0,0x44332b);
    m.box({midX,.064f,front-.02f},{width,.128f,.04f},steel);
    m.box({east-.021f,.066f,midZ},{.042f,.132f,depth},steel);
    for(float z:{-4.30f,9.28f}){
        auto first=m.vertices.size();
        m.rounded({0,.74f,0},{.609f,1.213f,.074f},.018f,steel);
        m.box({0,.74f,.042f},{.564f,1.16f,.018f},plaster);
        m.box({.226f,.732f,.059f},{.014f,.186f,.021f},black);
        m.box({0,.942f,.054f},{.179f,.179f,.007f},0x963c32);
        m.rounded({0,.92f,.061f},{.05f,.093f,.007f},.003f,white);
        m.box({0,.981f,.06f},{.022f,.033f,.006f},white);
        m.box({.013f,.994f,.06f},{.069f,.013f,.006f},white);
        beam(m,{0,.983f,.061f},{-.048f,.97f,.061f},.005f,white);
        beam(m,{-.048f,.97f,.061f},{-.051f,.911f,.061f},.006f,white);
        m.transform(first,translate({east-.043f,0,z})*rotateY(-90));
    }
}

void Library::stacks(){
    auto& m=nodes[addNode()].solid;
    // Five groups of full-height shelves frame the gallery.
    for(int i=0;i<6;i++) {
        float x=(i-2.5f)*3.31f;
        m.box({x,roof*.5f,-9.903f},{.655f,roof,.985f},column);
        for(float y:{2.05f,4.14f,6.195f})m.box({x,y,-9.408f},{.634f,.007f,.007f},deep);
        for(float k:{-.295f,.295f}) m.box({x+k,roof*.5f,-9.403f},{.016f,roof,.018f},edge);
        m.box({x,.065f,-9.395f},{.655f,.13f,.043f},deep);
    }
    for(int bay=0;bay<5;bay++){
        float x=(bay-2)*3.31f;
        for(int i=0;i<2;i++){
            float y=i*level;
            for(int j=0;j<3;j++)
                shelf(m,x-1.335f+.89f*j,x-.445f+.89f*j,y+.14f,y+3.664f,-9.87f,10,101*bay+i*17+j+231);
            m.box({x,y+.065f,-10.04f},{2.68f,.13f,.39f},deep);
            m.box({x,y+3.832f,-10.03f},{2.67f,.298f,.412f},edge);
            m.box({x,y+3.686f,-9.806f},{2.55f,.009f,.019f},lampWhite);
            // Inset atlas UVs by two pixels to prevent bleed between signs.
            float u=i*.375f, v=1.f-(1152+176*bay)/2048.f;
            Vec3 center{x,y+3.837f,-9.810f},a{.579f,0,0},b{0,.132f,0};
            m.box(center-Vec3{0,0,.009f},{1.173f,.273f,.016f},black);
            m.quad(center-a-b,center+a-b,center+a+b,center-a+b,{0xffffff,Wayfinding},
                   {u+.001f,v-174.f/2048.f},{u+766.f/2048.f,v-.001f});
        }
    }
}

void Library::circulation(){
    auto& m=nodes[addNode()].solid;
    // Three floor sections leave an open atrium and stairwell.
    auto slab=[&](float a,float b,float z0,float z1){
        float x=(a+b)*.5f,z=(z0+z1)*.5f;
        m.box({x,level-.18f,z},{b-a,.324f,z1-z0},plaster);
        m.box({x,level-.009f,z},{b-a,.018f,z1-z0},floorFinish);
    };
    slab(west,east,back,gallery);
    slab(side,east,gallery,front);
    slab(stairX,side,end,front);
    m.box({(west+side)*.5f,level-.168f,gallery+.01f},{side-west,.34f,.038f},deep);
    m.box({side-.016f,level-.168f,(gallery+end)/2},{.035f,.34f,end-gallery},deep);
    m.box({stairX-.016f,level-.168f,(end+front)/2},{.035f,.34f,front-end},deep);
    railing(m,{west+.07f,level,gallery-.044f},{side+.036f,level,gallery-.044f});
    railing(m,{side+.036f,level,gallery-.044f},{side+.036f,level,end});
    railing(m,{stairX+.028f,level,end},{stairX+.028f,level,front});
    for(float z:{gallery-.21f,-2.16f,2.77f,7.86f,10.95f}){
        m.box({side+.187f,(level-.34f)/2,z},{.355f,level-.34f,.36f},column);
        m.box({8.57f,level-.399f,z},{3.66f,.118f,.36f},wall);
    }
    for(float x:{-6.64f,-3.31f,0.f,3.31f,6.64f})
        m.rod({x,level-.358f,-8.60f},{x,level-.34f,-8.60f},.046f,.046f,lampWhite,16);
    for(float y:{level-.369f,roof-.031f})
        m.box({7.93f,y,1.66f},{.04f,.035f,17.1f},lampWhite);
    // Each flight has twelve steps. Collision uses the same rise and tread.
    float mid=(stairX+side)/2, width=side-stairX-.045f;
    for(int f=0;f<2;f++){
        float z0=start+f*(flight+landing),y0=f*level/2;
        for(int i=0;i<12;i++){
            float z=z0+tread*(i+.5f),y=y0+(i+1)*rise;
            m.box({mid,y-.035f,z-.012f},{width,.07f,tread+.026f},walnut);
            m.box({mid,y-rise/2,z},{width-.02f,rise,tread-.002f},deep);
            m.box({mid,y+.001f,z-.128f},{width-.068f,.003f,.012f},steel);
            m.box({mid,y-.02f,z-tread*.5f-.026f},{width-.05f,.012f,.005f},trim);
            // Recess the support to leave room for the bench.
            float inset=z>0.f && z<2.2f ? .25f:0.f;
            m.box({mid+.16f+inset*.5f,(y-.07f)*.5f,z},{width-.37f-inset,y-.07f,tread},edge);
        }
        for(float x:{stairX+.057f,side-.09f}){
            Vec3 a{x,y0+rise,z0},b{x,y0+level*.5f,z0+flight};
            railing(m,a,b);
            for(float dh:{.04f,.112f,.184f})beam(m,a-up*dh,b-up*dh,.057f,deep);
            if(!f) {
                Vec3 c=b+Vec3{0,0,landing-.26f};
                railing(m,b,c);
                railing(m,c,b+Vec3{0,0,landing}+up*rise);
            }
        }
    }
    m.box({mid,level/2-.055f,start+flight+landing/2},{width,.11f,landing},walnut);
    m.box({mid+.16f,level/4-.055f,start+flight+landing/2},{width-.37f,level/2-.11f,landing},edge);
    // The shelves under the stairs run along world Z.
    auto& low=nodes[addNode(translate({stairX,0,0})*rotateY(-90))].solid;
    auto underShelf=[&](float lo,float hi,int n,int seed){
        shelf(low,lo,hi,.108f,.108f+n*.347f,.004f,n,seed);
        low.box({(lo+hi)/2,.048f,-.15f},{hi-lo,.096f,.316f},deep);
    };
    for(int i=0;i<5;i++){
        float left=start+1.15f+i*.79f;
        underShelf(left,left+.79f,std::min(i+1,5),883+i);
    }
    underShelf(-.85f,-.045f,5,44);
    underShelf(2.18f,end-.035f,8,212);
    low.box({1.07f,.196f,-.162f},{2.18f,.392f,.74f},deep);
    low.pad({1.07f,.441f,-.12f},{2.13f,.106f,.665f},.063f,soft);
    for (int i=0;i<3;i++) {
        auto first=low.vertices.size();
        low.pad({},{.702f,.137f,.584f},.065f,{0x8c8580,Linen});
        low.transform(first,translate({.36f+.71f*i,.771f,-.334f})*rotateX(97));
    }
    low.box({1.07f,1.646f,-.462f},{2.20f,.828f,.118f},column);
    low.box({1.07f,2.07f,-.144f},{2.22f,.066f,.43f},walnut);
    low.box({1.07f,2.026f,-.024f},{2.05f,.015f,.018f},lampWhite);
    shelf(low,1.11f,2.165f,2.125f,2.47f,.004f,1,39);
}

#include "UpperDetails.inl"

void Library::lamp(int index, Vec3 base) {
    // A lamp has a base, swivel, lower arm, upper arm and shade, each parented to the last.

    int foot=addNode(translate(base)*rotateY(90));
    nodes[foot].solid.rod({},{0,.028f,0},.115f,.112f,black,32);
    int swivel=addNode(translate({0,.028f,0})*rotateY(8),foot);
    nodes[swivel].solid.rod({},{0,.066f,0},.032f,.026f,brass);
    int lower=addNode(translate({0,.066f,0})*rotateZ(13),swivel);
    // Only the second lamp responds to J and K.
    if (index==1) lowerArm=lower;
    int upper=addNode(translate({0,lowerLength,0})*rotateZ(-75),lower);
    for (int part : {lower,upper}) {
        auto& m=nodes[part].solid;
        m.rod({0,0,-.031f},{0,0,.031f},.028f,.028f,brass,20);
        for (float z : {-.016f,.016f})
            m.rod({0,0,z},{0,part==lower ? lowerLength : upperLength,z},.011f,.011f,black);
    }
    // Derive the light position and direction from the shade transform.
    int head=addNode(translate({0,upperLength,0})*rotateZ(49),upper);
    shades[index]=head;
    auto& m=nodes[head].solid;
    m.rod({0,.018f,0},{0,-.039f,0},.024f,.024f,brass);
    m.rod({0,-.037f,0},{0,-.133f,0},.048f,.118f,black);
    m.rod({0,-.133f,0},{0,-.144f,0},.118f,.118f,brass);
    m.rod({0,-.144f,0},{0,-.149f,0},.109f,.109f,lampWhite);
}

#include "CampusView.inl"

void Library::update(float seconds, float armInput) {
    updateWeather(seconds);
    moveWalkers(seconds);
    reading.update(seconds);
    float target=doorOpen ? 90.f : 0.f;
    // Clamp the last step so the hinge lands exactly on its target.
    float step=seconds*105.f;
    doorAngle+=std::clamp(target-doorAngle,-step,step);
    // Rotate around the local hinge, then move it into the door frame.
    nodes[door].local=translate({roomX,0,hinge})*rotateY(doorAngle);

    // Limit the lower arm to its mechanical range.
    armAngle=std::clamp(armAngle+armInput*seconds*44.f,-9.f,44.f);
    nodes[lowerArm].local=translate({0,.066f,0})*rotateZ(armAngle);

    // The parent transform is ready by the time each child is visited.
    for (Node& node : nodes)
        node.world=node.parent<0 ? node.local : nodes[node.parent].world*node.local;

    // Translate the light position but only rotate its direction.
    for (int i=0; i<3; ++i) {
        lights[i]=nodes[shades[i]].world.point({0,-.17f,0});
        lightDirections[i]=nodes[shades[i]].world.direction({0,-1,0});
    }
}

// Walk a continuous ramp on each flight, keeping the central landing flat.
float Library::floorAt(float x,float z){
    if (z<=gallery || x>=side || (x>=stairX && z>=end))return level;
    if (x<stairX || z<start) return 0;
    float run=z-start;
    return (std::min(run,flight)+std::max(0.f,run-flight-landing))*rise/tread;
}

bool Library::walk(Vec3& p, Vec3 offset) const {
    Vec3 next=p+offset;
    float y=floorAt(next.x,next.z)+eye;
    // The gallery and ground floor overlap in plan. Use the previous height to disambiguate.
    if(y>=level+eye-.001f && p.y<eye+1.f)y=eye;
    if(next.z>start && next.z<end && next.x>=stairX && next.x<=side &&
       (next.x<stairX+.17f || next.x>side-.17f))return false;
    if(p.y>level+eye-.22f && next.z>gallery-.16f && next.x<side+.17f &&
       (next.z<gallery+.16f || (next.z<end && next.x>side-.17f)))return false;
    if(p.y>level+eye-.22f && next.z>=end && next.x<stairX+.16f)return false;
    if(std::abs(y-p.y)>.195f)return false;   // Reject sudden drops at the stair edges.
    next.y=y;
    if(!canMove(next)) return false;
    p=next;
    return true;
}

bool Library::canMove(Vec3 p) const {
    // Use simple bounds for fixed geometry and a rotating segment for the door.
    float x=p.x,y=p.y,z=p.z;
    if(x<west+.22f || x>east-.22f || z< -9.19f || z>front-.24f || y<.19f || y>roof-.19f) return false;
    if(y>level-.42f && y<level+.14f && (z<gallery || x>side || (x>stairX && z>end))) return false;
    if(y>level+.05f && y<level+2.06f){
        if(x>9.11f && z>-6.51f && z<10.54f)return false;
        if(x>8.46f && z>-6.4f && z<10.4f && std::abs(std::remainder(z+5.35f,2.1f))<.43f)return false;
        if(x>8.22f && z>-6.55f && z<10.57f && std::abs(std::remainder(z+6.40f,2.10f))<.145f)return false;
    }
    if(x>stairX && x<side && z>start && z<end && y<floorAt(x,z)+.1f)return false;
    if(x>stairX-.27f && x<stairX+.15f && z>-.06f && z<2.22f && y<2.18f)return false;
    if(y<level-.30f){
        if(x>roomX-.145f && (std::abs(z-roomBack)<.22f || std::abs(z-roomFront)<.22f))return false;
        if(std::abs(x-roomX)<.149f && z>roomBack && z<roomFront &&
           (z<hinge+.17f || z>hinge+leaf-.17f || y>2.68f))return false;
        // Measure the distance to the closest point on the moving door.
        Vec3 line{std::sin(radians(doorAngle)),0,std::cos(radians(doorAngle))};
        Vec3 v{x-roomX,0,z-hinge};
        if(y<2.80f && length(v-line*std::clamp(dot(v,line),0.f,leaf))<.134f) return false;
        if(y<2.2f && std::abs(x-boothX)<boothHalf+.16f && std::abs(z-boothZ)<boothDepth+.16f)return false;
        if(x>9.87f && std::abs(z-boothZ)<1.36f)return false;
        if(y<1.92f){
            int row=std::clamp(int(std::round((firstZ-z)/spacing)),0,rows-1);
            int sideSign=x<0?-1:1;
            Vec3 center=pod(sideSign,row);
            float dz=z-center.z;
            // Use world-space chair centers and expand desk bounds by the body radius.
            if(std::abs(x-center.x)<Sample::extent+.144f &&
               dz>Sample::rear-Sample::gap-2*Sample::padding-.152f &&
               dz<Sample::tip+Sample::padding+.166f) return false;
            Vec3 chairCenter=nodes[readingChairs[2*row+(sideSign>0)]].world.point({});
            if(std::abs(x-chairCenter.x)<.489f && dz>.25f && z<chairCenter.z+.541f)return false;
        }
        if(x>side && x<side+.561f)
            for(float q:{gallery-.21f,-2.16f,2.77f,7.86f,10.95f})
                if(std::abs(z-q)<.315f)return false;
    }
    return true;
}
