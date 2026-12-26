#include "Geometry.h"

namespace {
Vertex vertex(Vec3 p, Vec3 n, Surface s, Vec2 uv) {
    return {p,n,s.color,uv,float(s.kind)};
}

void face(Mesh& mesh, Vertex a, Vertex b, Vertex c, Vertex d) {
    // Split the quad along AC, preserving the winding of both triangles.
    auto& out = mesh.vertices;
    out.push_back(a);
    out.push_back(b);
    out.push_back(c);
    out.push_back(a);
    out.push_back(c);
    out.push_back(d);
}
}

void Mesh::triangle(Vec3 a, Vec3 b, Vec3 c, Surface s) {
    // Winding determines the face normal.
    Vec3 n = unit(cross(b-a,c-a));
    vertices.push_back(vertex(a,n,s,{0,0}));
    vertices.push_back(vertex(b,n,s,{1,0}));
    vertices.push_back(vertex(c,n,s,{.5f,1}));
}

void Mesh::quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Surface s, Vec2 uv0, Vec2 uv1) {
    Vec3 n = unit(cross(b-a,d-a));
    face(*this,vertex(a,n,s,uv0),vertex(b,n,s,{uv1.x,uv0.y}),
         vertex(c,n,s,uv1),vertex(d,n,s,{uv0.x,uv1.y}));
}

void Mesh::label(Vec3 center, Vec3 across, Vec3 vertical, int index, unsigned rgb) {
    Vec3 x = across*.5f, y = vertical*.5f;
    // The two-column label atlas is numbered top to bottom and flipped during loading.
    float u = (index%2)*.5f;
    float v = 1.f-(index/2)*.125f;
    float width = index>=12 ? 184.f/2048.f : .5f;
    quad(center-x-y, center+x-y, center+x+y, center-x+y, {rgb,Label},
         {u+.0015f,v-.1235f}, {u+width-.0015f,v-.0015f});
}

void Mesh::contact(Vec3 p,float w,float d,float yaw,bool round) {
    // Use the transparent pass for feathered contact shadows.
    constexpr float fade=.016f;
    float x=w*.5f+fade,z=d*.5f+fade;
    auto first=vertices.size();
    quad({-x,0,z},{x,0,z},{x,0,-z},{-x,0,-z},{0,Contact},{-x,-z},{x,z});
    for(auto i=first;i<vertices.size();i++) vertices[i].color={x,z,round?1.f:0.f};
    transform(first,translate(p+up*.00065f)*rotateY(yaw));
}

void Mesh::box(Vec3 center, Vec3 size, Surface s) {
    Vec3 x{size.x*.5f,0,0}, y{0,size.y*.5f,0}, z{0,0,size.z*.5f};
    auto sides = [&](Vec3 offset, Vec3 a, Vec3 b) {
        // Measure UVs in world units so scaling a panel preserves the grain density.
        for (float sign : {-1.f,1.f}) {
            Vec3 p = center + offset*sign;
            Vec3 h = a*sign;
            quad(p-h-b,p+h-b,p+h+b,p-h+b,s,{0,0},{2*length(h),2*length(b)});
        }
    };
    sides(z,x,y);
    sides(x,z*(-1),y);
    sides(y,x,z*(-1));
}

void Mesh::rounded(Vec3 center, Vec3 size, float radius, Surface s) {
    // Offset the inset box by a constant radius for continuous normals across rounded edges.
    const float r = std::min({radius,size.x*.495f,size.y*.495f,size.z*.495f});
    Vec3 half = size*.5f;
    Vec3 core = half - Vec3{r,r,r};
    auto side = [&](Vec3 offset, Vec3 a, Vec3 b) {
        float w=length(a), h=length(b);
        float xs[] = {-w,-w+.5f*r,-w+r,w-r,w-.5f*r,w};
        float ys[] = {-h,-h+.5f*r,-h+r,h-r,h-.5f*r,h};
        Vertex grid[6][6];
        for (int j=0; j<6; ++j) {
            for (int i=0; i<6; ++i) {
                Vec3 p = offset + a*(xs[i]/w) + b*(ys[j]/h);
                Vec3 q{std::clamp(p.x,-core.x,core.x),std::clamp(p.y,-core.y,core.y),
                       std::clamp(p.z,-core.z,core.z)};
                Vec3 n = unit(p-q);
                grid[j][i] = vertex(center+q+n*r,n,s,{xs[i],ys[j]});
                if (i && j)
                    face(*this,grid[j-1][i-1],grid[j-1][i],grid[j][i],grid[j][i-1]);
            }
        }
    };
    Vec3 x{half.x,0,0}, y{0,half.y,0}, z{0,0,half.z};
    for (float k : {-1.f,1.f}) {
        side(z*k,x*k,y);
        side(x*k,z*(-k),y);
        side(y*k,x*k,z*(-1));
    }
}

void Mesh::rod(Vec3 bottom, Vec3 top, float r0, float r1, Surface s, int segments) {
    Vec3 axis = unit(top-bottom);
    Vec3 a = unit(cross(axis,std::abs(axis.y)>.9f ? Vec3{1,0,0} : up));
    Vec3 b = cross(axis,a);
    float h = length(top-bottom);
    auto radial = [&](int i) {
        float angle = 2*pi*i/segments;
        return a*std::cos(angle) + b*std::sin(angle);
    };
    for (int i=0; i<segments; ++i) {
        Vec3 u=radial(i), v=radial(i+1);
        Vec3 n0=unit(u*h+axis*(r0-r1)), n1=unit(v*h+axis*(r0-r1));
        Vec3 p=bottom+u*r0, q=bottom+v*r0, t=top+v*r1, w=top+u*r1;
        float ds=2*pi*r0/segments;
        face(*this,vertex(p,n0,s,{i*ds,0}),vertex(q,n1,s,{(i+1)*ds,0}),
              vertex(t,n1,s,{(i+1)*ds,h}),vertex(w,n0,s,{i*ds,h}));
        triangle(bottom,q,p,s);
        triangle(top,w,t,s);
    }
}

// Batch small details in the same mesh while retaining their relative placement.
void Mesh::transform(size_t start,const Mat4& pose) {
    for (size_t i=start; i<vertices.size(); ++i) {
        auto& v=vertices[i];
        v.position=pose.point(v.position);
        v.normal=unit(pose.direction(v.normal));
    }
}

// Sweep the outline through the thickness, keeping the corner and bevel radii independent.
void Mesh::slab(Vec3 p,Vec3 size,float corner,float bevel,Surface s) {
    float x=size.x*.5f,y=size.y*.5f,z=size.z*.5f;
    float r=std::min({x,z,corner}),b=std::min({bevel,y*.99f,r*.96f});
    constexpr int n=36;
    Vec3 out[n+1],axis[n+1];
    float dist[n+1]={};
    for (int j=0;j<=n;++j) {
        int c=(j%36)/9;
        float a=(c+(j%9)/8.f)*pi*.5f;
        out[j]={std::cos(a),0,std::sin(a)};
        axis[j]=p+Vec3{(c==1||c==2? -1:1)*(x-r),0,(c>1?-1:1)*(z-r)};
        if (j) dist[j]=dist[j-1]+length(axis[j]-axis[j-1]+(out[j]-out[j-1])*r);
    }
    Vertex last[n+1];
    for (int k=0;k<8;++k) {
        float a=(k<4?k-3:k-4)*pi/6;
        float h=(k<4?-1:1)*(y-b)+std::sin(a)*b;
        Vertex line[n+1];
        for(int j=0;j<=n;++j){
            Vec3 q=axis[j]+out[j]*(r-b+b*std::cos(a))+up*h;
            line[j]=vertex(q,up*std::sin(a)+out[j]*std::cos(a),s,{dist[j],h});
            if (j && k) face(*this,last[j],last[j-1],line[j-1],line[j]);
            if (j && (k==0||k==7)) {
                Vec3 normal=k==0?up*(-1):up;
                auto top=[&](Vec3 pos) {vertices.push_back(vertex(pos,normal,s,{pos.x-p.x,p.z-pos.z}));};
                top(p+up*h);
                top(line[k==0?j-1:j].position);
                top(line[k==0?j:j-1].position);
            }
        }
        std::copy(line,line+n+1,last);
    }
}

// A pair of superellipses controls the cushion silhouette and bulge.
void Mesh::pad(Vec3 p, Vec3 size, float radius, Surface s, bool piping) {
    float x=size.x*.5f,z=size.z*.5f,y=size.y*.5f;
    float e=std::clamp(radius/std::min(x,z)*1.072f,.21f,.54f);
    float h=.472f;
    constexpr int n=48;
    auto power=[](float v,float e){return std::abs(v)<.00001f?0.f:std::copysign(std::pow(std::abs(v),e),v);};
    Vertex prev[n+1],row[n+1];
    Surface seam=s;
    seam.color=seam.color*.657f;
    for(int j=0;j<=16;++j){
        float a=(j-8)*pi/16;
        float r=power(std::cos(a),h),dy=power(std::sin(a),h);
        float nr=power(std::cos(a),2-h),ny=power(std::sin(a),2-h)/y;
        for(int i=0;i<=n;++i){
            float b=i*2*pi/n,c=std::cos(b),sn=std::sin(b);
            Vec3 q{x*r*power(c,e),y*dy,z*r*power(sn,e)};
            Vec3 normal=unit({nr*power(c,2-e)/x,ny,nr*power(sn,2-e)/z});
            // Include height in the side UVs to keep both halves of the edge distinct.
            row[i]=vertex(p+q,normal,s,{q.x+.39f*q.y,-q.z+.41f*q.y});
            if(i && j)face(*this,prev[i],prev[i-1],row[i-1],row[i]);
            if(piping&&i&&j==8)
                rod(row[i-1].position,row[i].position,.00293f,.00293f,seam,5);
        }
        std::copy(row,row+n+1,prev);
    }
}

void Mesh::lathe(Vec3 base,std::initializer_list<Vec2> profile,Surface s,int n) {
    auto u=*profile.begin();
    // Smooth shallow transitions and preserve sharp edges at metal rims.
    auto slope=[](Vec2 a,Vec2 b){return unit(Vec3{b.y-a.y,a.x-b.x,0});};
    auto blend=[](Vec3 a,Vec3 b){return dot(a,b)>.69f?unit(a+b):a;};
    for(auto it=profile.begin()+1;it!=profile.end();++it) {
        auto v=*it;
        Vec3 mid=slope(u,v);
        Vec3 from=it==profile.begin()+1?mid:blend(mid,slope(*(it-2),u));
        Vec3 to=it+1==profile.end()?mid:blend(mid,slope(v,*(it+1)));
        for(int i=0;i<n;++i){
            auto make=[&](int j,Vec2 q) {
                float a=j*(2*pi/n);
                Vec3 radial{std::cos(a),0,std::sin(a)};
                Vec3 t=(q.x==u.x&&q.y==u.y)?from:to;
                return vertex(base+radial*q.x+up*q.y,radial*t.x+up*t.y,s,{a*q.x,q.y});
            };
            face(*this,make(i+1,u),make(i,u),make(i,v),make(i+1,v));
        }
        u=v;
    }
}
