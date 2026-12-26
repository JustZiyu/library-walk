// The desk owns the cover. This file builds the bound pages and the moving sheet.
namespace {
constexpr int pageSegments=28;
constexpr int pageRows=16;
float boundHeight(float u) {
    return .006f+.014f*(1.f-std::exp(-u*16.f))+.013f*std::sin(u*pi);
}

// Horizontal UV runs from spine to outer edge and reverses on the verso.
Vertex paperPoint(int spread,int side,float u,float v,Vec3 p,Vec3 normal,float shade) {
    float x=(side>0?1.004f:.004f)+.992f*(side>0?u:1.f-u);
    Vec2 uv{x*.25f,.999f-.498f*v};
    if(spread==1)uv={x/3.f,.999f-.331f*v};
    if(spread==2)uv={.50f+x*.25f,.374f-.373f*v};
    return {p,normal,{shade,shade,shade},uv,float(spread==1?Print:StudyPaper)};
}

void paperQuad(Mesh& dst,Vertex a,Vertex b,Vertex c,Vertex d,int side) {
    if(side<0)std::swap(b,d);
    for(const auto& q:{a,b,c,a,c,d})dst.vertices.push_back(q);
}

using PaperGrid=std::array<std::array<Vec3,pageSegments+1>,pageRows+1>;

// Accumulate equal-length segments along the changing tangent to preserve page width.
// Lift the corner closest to the reader first.
void curl(PaperGrid& points,int side,float t) {
    float lift=std::sin(t*pi);
    for(int row=0;row<=pageRows;++row){
        float v=2.f*row/pageRows-1.f;
        Vec3 p{side*.001f*std::cos(pi*t),.0064f+.0018f*lift,.142f*v};
        points[row][0]=p;
        for(int j=1;j<=pageSegments;++j){
            float s=(j-.5f)/pageSegments, u=float(j)/pageSegments;
            float angle=pi*t+lift*(.97f*(s-.48f)+.55f*v*(.4f+.6f*s)+.37f*s*s);
            p.x+=side*(.214f/pageSegments)*std::cos(angle);
            p.y+=(.214f/pageSegments)*std::sin(angle);
            points[row][j]=p+up*((boundHeight(u)-.006f)*(1.f-.60f*lift));
        }
    }
}

// Estimate normals by finite differences and give each side its own winding and UVs.
void turningSheet(Mesh& dst,const PaperGrid& points,int side,int before,int after){
    for(int face:{1,-1}){
        std::array<Vertex,pageSegments+1> previous{};
        for(int row=0;row<=pageRows;++row){
            Vertex left{};
            for(int j=0;j<=pageSegments;++j){
                Vec3 along=points[row][std::min(j+1,pageSegments)]-points[row][std::max(j-1,0)];
                Vec3 down=points[std::min(row+1,pageRows)][j]-points[std::max(row-1,0)][j];
                Vec3 normal=unit(cross(down,along))*float(side*face);
                Vertex q=paperPoint(face>0?before:after,side*face,float(j)/pageSegments,
                                    float(row)/pageRows,points[row][j],normal,1.f);
                if(row && j)paperQuad(dst,left,q,previous[j],previous[j-1],side*face);
                if(j)previous[j-1]=left;
                left=q;
            }
            previous[pageSegments]=left;
        }
    }
}

void boundSheet(Mesh& dst,int spread,int side,const PaperGrid* lifted=nullptr) {
    // The lifted sheet casts a softer shadow as it rises.
    const int rows=lifted?pageRows:1;
    std::array<Vertex,pageSegments+1> previous{};
    for(int row=0;row<=rows;++row){
        float v=float(row)/rows;
        float reach=0,softness=.008f;
        if(lifted){
            for(const auto& pos:(*lifted)[row]){
                float projection=side*(pos.x+.44f*pos.y);
                if(projection>reach){
                    reach=projection;
                    softness=.006f+.26f*pos.y;
                }
            }
        }
        Vertex left{};
        for(int j=0;j<=pageSegments;++j){
            float u=float(j)/pageSegments, radius=.001f+.214f*u;
            float slope=(boundHeight(u+.001f)-boundHeight(u-.001f))/.000428f;
            Vec3 p{side*radius,boundHeight(u),.284f*v-.142f};
            float shade=1.f;
            if(lifted){
                float penumbra=std::clamp(.5f+(reach-radius)/(2.f*softness),0.f,1.f);
                shade-=.30f*penumbra*std::min(1.f,reach/.05f);
            }
            Vertex q=paperPoint(spread,side,u,v,p,unit({-side*slope,1,0}),shade);
            if(row && j)paperQuad(dst,left,q,previous[j],previous[j-1],side);
            if(j)previous[j-1]=left;
            left=q;
        }
        previous[pageSegments]=left;
    }
}
}

bool Reading::open(int chair) {
    for(int i=0;i<int(books.size());++i){
        if(books[i].chair==chair){ active=i; return true; }
    }
    return false;
}

void Reading::close() {
    // Finish a turn before leaving the seat to preserve the bookmark.
    if(direction)update(duration);
    active=-1;
}

void Reading::turn(int step) {
    if(active<0 || direction || step==0)return;
    direction=step>0?1:-1;
    elapsed=0;
}

void Reading::update(float seconds) {
    if(direction){
        elapsed+=seconds;
        if(elapsed>=duration){
            auto& page=books[active].page;
            page=(page+direction+3)%3;
            direction=0;
            elapsed=0;
        }
        rebuild();
    }else if(!revision)rebuild();
}

void Reading::reset() {
    active=-1;
    direction=0;
    elapsed=0;
    for(auto& book:books)book.page=book.initial;
    rebuild();
}

void Reading::rebuild() {
    pages.vertices.clear();
    for(int i=0;i<int(books.size());++i){
        const auto& book=books[i];
        auto first=pages.vertices.size();
        if(i==active && direction){
            int next=(book.page+direction+3)%3;
            float t=elapsed/duration;
            PaperGrid points;
            curl(points,direction,t*t*(3.f-2.f*t));
            boundSheet(pages,book.page,-direction,&points);
            boundSheet(pages,next,direction,&points);
            turningSheet(pages,points,direction,book.page,next);
        }else{
            for(int side:{-1,1})boundSheet(pages,book.page,side);
        }
        pages.transform(first,book.pose);
    }
    ++revision;
}
