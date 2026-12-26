#include "Library.h"
#include "Furnishings.h"
#include <array>
using namespace Plan;

namespace {
constexpr Surface dark{0x27272a,Metal}, gold{0xa88d62,Metal}, paper{0xeee9dd};
constexpr Surface edging{0x382d27,Oak}, panel{0x47372e,Veneer}, deskWood{0x795842,Desktop};
constexpr Surface light{0xffe6c6,Glow}, cloth{0xc6bbae,Linen}, charcoal{0x505054,Linen};

// Sweep both sides of the cloth along the same centerline and close the rolled top.
struct Rail { Vec3 p; float bottom,top,lean; };
template<class Curve>
void cushionShell(Mesh& m,Curve curve,int count,float radius,Surface fabric) {
    constexpr int steps=8;
    using Line=std::array<Vertex,steps+3>;
    Line last{};
    Vec3 previous{};
    float along=0;
    for(int i=0;i<=count;i++) {
        float t=2.f*i/count-1;
        Rail q=curve(t),a=curve(std::max(-1.f,t-.001f)),b=curve(std::min(1.f,t+.001f));
        Vec3 tangent=unit(b.p-a.p);
        Vec3 outside=unit(cross(up,tangent));
        // The backrest and the desk partition face opposite directions.
        if(q.lean>0)outside=outside*(-1);
        Vec3 slope=unit(b.p-a.p+up*(b.top-a.top));
        Vec3 top=unit(up-slope*dot(up,slope));
        if(i)along+=length(q.p-previous);
        previous=q.p;
        Line line{};
        for(int j=0;j<=steps+2;j++){
            float angle=pi*std::clamp((j-1)/float(steps),0.f,1.f);
            float y=(j==0||j==steps+2)?q.bottom:q.top-radius+radius*std::sin(angle);
            float fraction=(y-q.bottom)/(q.top-q.bottom);
            Vec3 pos=q.p+up*y+outside*(fraction*q.lean+radius*std::cos(angle));
            Vec3 side=unit(outside-up*(q.lean/(q.top-q.bottom)));
            Vec3 normal=unit(side*std::cos(angle)+top*std::sin(angle));
            // Map horizontal texture coordinates to arc length to keep the weave continuous.
            line[j]={pos,normal,fabric.color,{along,y},float(fabric.kind)};
            if(i && j) {
                for(auto v:{last[j-1],line[j-1],line[j],last[j-1],line[j],last[j]})
                    m.vertices.push_back(v);
            }
        }
        if(i){
            const auto& u=last.back().position;
            const auto& v=line.back().position;
            m.quad(u,v,line[0].position,last[0].position,fabric);
            Surface thread=fabric;
            thread.color=thread.color*.79f;
            m.rod(last[3].position,line[3].position,.00175f,.00175f,thread,5);
        }
        if(i==0 || i==count){
            // Close the end with a half-turn of the same cross section.
            Vec3 lower=q.p+up*q.bottom, upper=q.p+up*(q.top-radius)+outside*q.lean;
            Vec3 axis=tangent*(i?1.f:-1.f);
            for (int k=0;k<12;k++) {
                auto radial=[&](int j){float r=pi*j/12.f;return outside*std::cos(r)+axis*std::sin(r);};
                auto cap=[&](int s,int band) {
                    float angle=std::max(0,band)*pi/8.f;
                    Vec3 n=radial(s)*std::cos(angle)+up*std::sin(angle);
                    Vec3 p=(band<0?lower:upper)+n*radius;
                    if(band>=0)p=p+outside*(q.lean*radius*(std::sin(angle)-1)/(q.top-q.bottom));
                    return Vertex{p,n,fabric.color,{along+radius*s*pi/12,p.y},float(fabric.kind)};
                };
                for(int j=0;j<=4;j++){
                    Vertex u=cap(k,j-1),v=cap(k+1,j-1),w=cap(k+1,j),x=cap(k,j);
                    for(auto vert:{u,v,w,u,w,x})m.vertices.push_back(vert);
                }
                m.triangle(lower,lower+radial(k)*radius,lower+radial(k+1)*radius,fabric);
            }
        }
        last=line;
    }
}

// The front edge curves inward by 42 mm between the rounded corners.
std::vector<Vec3> sampleOutline() {
    using namespace Sample;
    std::vector<Vec3> rim;
    constexpr float endRound=.093f, outer=Sample::front+.042f;
    auto arc=[&](float x,float z,float r,float a) {
        for(int i=0;i<=20;i++){
            float angle=radians(a+4.5f*i);
            rim.push_back({x+r*std::cos(angle),0,z+r*std::sin(angle)});
        }
    };
    arc(-half+corner,rear+corner,corner,180);
    arc( half-corner,rear+corner,corner,270);
    arc( half-endRound,outer-endRound,endRound,0);
    for(int i=1;i<40;i++){
        float t=1-i*.05f;
        rim.push_back({(half-endRound)*t,0,Sample::front+.021f*(1-std::cos(t*pi))});
    }
    arc(-half+endRound,outer-endRound,endRound,90);
    return rim;
}

Vec3 edgeNormal(const std::vector<Vec3>& rim,size_t i) {
    size_t n=rim.size();
    return unit(cross(up,unit(rim[i]-rim[(i+n-1)%n])+unit(rim[(i+1)%n]-rim[i])));
}
// Triangulate the top as a fan and unwrap the rim by arc length.
void writingTop(Mesh& m,int id) {
    const auto rim=sampleOutline();
    const int size=int(rim.size());
    const float r=.005f,thick=Sample::thick;
    constexpr Surface wood{0x70503a,Desktop};
    // Vary the starting point of the grain between desks.
    const float u0=.137f*((id*7)%13),v0=.089f*((id*5)%11);
    std::array<Vertex,8> prev{};
    float along=0;
    for(int i=0;i<=size;i++){
        Vec3 p=rim[i%size],last=rim[(i+size-1)%size];
        if(i)along+=length(p-last);
        Vec3 normal=edgeNormal(rim,i%size);
        std::array<Vertex,8> line;
        for(int j=0;j<8;j++){
            float a=(j<4?j-3:j-4)*pi/6;
            float y=deskY+(j<4?r-thick:-r)+r*std::sin(a);
            Vec3 pt=p+up*y+normal*(r*(std::cos(a)-1.f));
            // The sides use arc length and height. The top uses planar coordinates.
            line[j]={pt,normal*std::cos(a)+up*std::sin(a),wood.color,{along+u0,y+v0},Desktop};
            if(!i)continue;
            if(j)for(auto v:{prev[j-1],line[j-1],line[j],prev[j-1],line[j],prev[j]})
                m.vertices.push_back(v);
            if(j==0 || j==7){
                Vec3 no=up*(j==7?1.f:-1.f);
                for(auto v:{up*y,prev[j].position,pt})
                    m.vertices.push_back({v,no,wood.color,{v.x+u0,-v.z+v0},Desktop});
            }
        }
        prev=line;
    }
}

void sockets(Mesh& m,Vec3 p){
    m.rounded(p,{.18f,.064f,.021f},.009f,dark);
    for(float a:{-.058f,-.004f}){
        m.rod(p+Vec3{a,0,.010f},p+Vec3{a,0,.012f},.021f,.021f,{0x494848,Metal},20);
        for(float dx:{-.008f,.008f})m.box(p+Vec3{a+dx,0,.013f},{.003f,.012f,.002f},0x100f10);
    }
    for(float q:{-.01f,.01f})m.rounded(p+Vec3{.055f,q,.011f},{.021f,.008f,.003f},.001f,0x897d72);
}

}
#include "Reading.inl"

// Interactive books keep their covers in the static mesh. The paper moves separately.
void studyBook(Mesh& m,Vec3 p,int edition,bool interactive) {
    if(!interactive){
        auto first=m.vertices.size();
        for(int side:{-1,1})boundSheet(m,edition,side);
        m.transform(first,translate(p));
    }
    m.box(p+up*.005f,{.002f,.002f,.284f},0xb8a991);
    m.slab(p+up*.002f,{.442f,.004f,.297f},.005f,.001f,0x3e3a34);
    for(int k=0;k<2;k++){
        float side=k?1.f:-1.f;
        for(int j=0;j<pageSegments;j++){
            float a=float(j)/pageSegments,b=float(j+1)/pageSegments;
            Vec3 v{0,0,.142f};
            Vec3 l=p+Vec3{side*(.001f+.214f*a),boundHeight(a),0};
            Vec3 r=p+Vec3{side*(.001f+.214f*b),boundHeight(b),0};
            for (float e:{-1.f,1.f}) {
                Vec3 x=l+v*e,y=r+v*e;
                m.quad({x.x,p.y+.004f,x.z},{y.x,p.y+.004f,y.z},y,x,paper);
                for(float h:{.003f,.006f,.009f}) if(j>1)
                    m.quad(x-up*h,y-up*h,y-up*(h+.00055f),x-up*(h+.00055f),0xc9bdab);
            }
            if(j==pageSegments-1) m.box(r-up*.008f,{.0008f,.016f,.284f},paper);
        }
    }
    m.box(p+Vec3{.015f,.006f,.148f},{.012f,.001f,.032f},0x9d3e2b);
}

void pen(Mesh& m,Vec3 p,float degrees) {
    size_t i=m.vertices.size();
    m.rod({0,.005f,-.062f},{0,.005f,.061f},.0052f,.0052f,dark,14);
    m.rod({0,.005f,.061f},{0,.005f,.073f},.0052f,.0007f,gold);
    m.rod({0,.005f,-.069f},{0,.005f,-.062f},.003f,.003f,gold);
    m.rod({0,.010f,-.059f},{0,.012f,-.026f},.0015f,.0015f,gold,8);
    m.transform(i,translate(p)*rotateY(degrees));
}

void tumbler(Mesh& m,Vec3 p,unsigned color) {
    m.lathe(p,{{.034f,0},{.037f,.002f},{.038f,.005f},{.038f,.166f},{.036f,.171f},{.031f,.173f}}, {color,Paint});
    m.lathe(p,{{.031f,.172f},{.032f,.181f},{.039f,.181f},{.039f,.184f}},gold);
    m.lathe(p,{{.039f,.184f},{.039f,.215f},{.037f,.218f},{.034f,.22f},{0,.22f}},{color,Paint});
    m.rod(p+up*.008f,p+up*.012f,.0389f,.0389f,dark);
}

void chair(Mesh& m,Surface fabric) {
    // The cushion surface is about 47 cm above the floor.
    for(float side:{-1.f,1.f})for(float depth:{-1.f,1.f}){
        Vec3 foot{side*footX,.012f,depth*footZ};
        m.rod(foot,foot+Vec3{-.051f*side,.379f,-.067f*depth},.012f,.02f,dark,12);
        m.rod(foot-up*.012f,foot+up*.012f,.013f,.013f,0x1e1d1b,12);
    }
    m.slab({0,.369f,0},{.502f,.033f,.433f},.094f,.009f,dark);
    // Both upholstery pieces use the same fabric with different UV projections.
    m.pad({0,.414f,-.044f},{.56f,.112f,.50f},.125f,fabric);
    auto back=[](float t){
        float a=t*1.536f;
        float c=std::cos(a);
        return Rail{{.288f*std::sin(a),0,.018f+.218f*c},.378f+.014f*c,.542f+.396f*std::pow(c,.71f),.059f};
    };
    cushionShell(m,back,48,.039f,fabric);
}

#include "SampleDesk.inl"

void Library::hall(){
    // Compensate for the desk offset to keep the seated viewer facing the work surface.
    for(int s:{-1,1})for(int row=0;row<rows;row++){
        int id=row*2+(s>0?1:0);
        int root=addNode(translate(pod(s,row)));
        makeStudyDesk(nodes[root].solid,id);
        float offset=chairZ+.018f*((id*5)%4);
        float chairX=.013f*((id*7)%5-2)-s*Sample::inset;
        int seat=addNode(translate({chairX,0,offset})*rotateY(float((id*5+4)%13-6)),root);
        readingChairs[id]=seat;
        const auto& layout=deskLayout(id);
        if(layout.bookPage>=0)
            reading.add(seat,nodes[root].local*translate(layout.textbook)*rotateY(layout.bookYaw),layout.bookPage);
        chair(nodes[seat].solid,charcoal);
    }
}

#include "RoomDetails.inl"
