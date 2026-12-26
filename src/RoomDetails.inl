namespace {
void bench(Mesh& m){
    // The bench faces local -Z, with the back tilted by eight degrees.
    m.slab({0,.035f,0},{2.183f,.070f,.632f},.046f,.005f,dark);
    m.slab({0,.193f,0},{2.324f,.246f,.718f},.038f,.006f,panel);
    m.slab({0,.323f,0},{2.298f,.014f,.702f},.042f,.003f,edging);
    m.slab({0,.692f,.317f},{2.324f,.752f,.092f},.036f,.009f,panel);
    m.box({0,.308f,-.359f},{2.241f,.005f,.002f},gold);
    for(float s:{-1.f,1.f}) {
        m.pad({s*.578f,.395f,-.057f},{1.142f,.132f,.640f},.071f,{0x555453,Linen});
        auto begin=m.vertices.size();
        m.pad({},{1.142f,.163f,.608f},.075f,{0x9c9488,Linen});
        m.transform(begin,translate({s*.578f,.762f,.158f})*rotateX(98.f));
        auto port=m.vertices.size();
        sockets(m,{});
        m.transform(port,translate({s*1.170f,.216f,-.082f})*rotateY(s*90.f));
    }
}

void seminarTable(Mesh& m){
    // The meeting table seats two people on each side.
    constexpr float surface=.759f;
    for(float s:{-1.f,1.f}){
        float x=s*.631f;
        m.slab({x,.030f,0},{.406f,.024f,.626f},.072f,.005f,dark);
        m.rod({x,.042f,0},{x,.707f,0},.056f,.050f,dark,24);
        m.rod({x,.042f,0},{x,.059f,0},.061f,.061f,{0x6a645c,Metal},24);
        m.slab({x,.703f,0},{.434f,.022f,.524f},.031f,.004f,dark);
    }
    m.box({0,.688f,0},{1.20f,.046f,.125f},dark);
    m.slab({0,.720f,0},{2.206f,.012f,1.193f},.122f,.003f,edging);
    m.slab({0,.7425f,0},{2.252f,.033f,1.240f},.139f,.006f,{0x785943,Desktop});

    // The cable tray sits between the writing areas.
    m.slab({0,surface+.001f,0},{.318f,.002f,.134f},.014f,.0007f,dark);
    m.slab({0,surface+.0025f,0},{.306f,.001f,.108f},.007f,.0003f,{0x665f58,Metal});
    for(float s:{-1.f,1.f}){
        m.box({s*.136f,surface+.0032f,0},{.004f,.0006f,.054f},0x332d25);
        m.box({0,surface+.0023f,.059f*s},{.258f,.001f,.005f},0x161719);
    }
    auto first=m.vertices.size();
    studyBook(m,{},1);
    m.transform(first,translate({-.544f,surface,.298f})*rotateY(9.f));
    pen(m,{-.218f,surface,.311f},-7.f);
    laptop(m,{-.515f,surface,-.312f},173.f,1,true);
    studyNote(m,{.50f,surface,-.326f},170.f,3);
    pen(m,{.286f,surface,-.326f},188.f);
    m.rod({.645f,surface,.226f},{.645f,surface+.004f,.226f},.052f,.052f,edging,20);
    tumbler(m,{.645f,surface+.004f,.226f},0x5a5a58);
}

void mediaWall(Mesh& m){
    // The display faces -X, with +Z to the right of the image.
    constexpr float zc=boothZ;
    for(int j=-3;j<=3;j++)
        m.box({east-.061f,1.653f,zc+j*.552f},{.114f,3.257f,.547f},{0xbab5af,Linen});
    for(float s:{-1.f,1.f}){
        m.box({east-.125f,1.653f,zc+s*1.623f},{.015f,3.256f,.688f},{0x383230,Linen});
        for(int j=0;j<8;j++)
            m.box({east-.155f,1.653f,zc+s*(1.316f+.085f*j)},{.052f,3.257f,.056f},panel);
        m.box({east-.141f,1.653f,zc+s*1.266f},{.045f,3.257f,.007f},gold);
    }
    m.rounded({east-.137f,1.858f,zc},{.038f,1.752f,2.377f},.018f,{0x77746f,Linen});
    m.box({east-.181f,1.82f,zc},{.128f,.96f,.414f},dark);
    m.rounded({east-.247f,1.866f,zc},{.087f,1.245f,2.184f},.013f,dark);
    Vec3 p{east-.292f,1.866f,zc},a{0,0,1.064f},b{0,.5985f,0};
    m.quad(p-a-b,p+a-b,p+a+b,p-a+b,{0xffffff,Monitor});
    m.rounded({east-.259f,2.510f,zc},{.067f,.051f,.142f},.014f,dark);
    m.rod({east-.290f,2.510f,zc},{east-.302f,2.510f,zc},.021f,.020f,{0x4c4947,Metal},20);
    m.rod({east-.302f,2.510f,zc},{east-.304f,2.510f,zc},.014f,.014f,0x151b21,20);
    m.rounded({east-.244f,1.155f,zc},{.111f,.064f,.937f},.017f,dark);
    m.box({east-.184f,1.154f,zc},{.085f,.037f,.52f},dark);
    m.box({east-.300f,1.155f,zc},{.002f,.043f,.896f},{0x353639,Linen});
    m.slab({east-.291f,.878f,zc},{.353f,.057f,2.496f},.035f,.008f,deskWood);
    m.box({east-.238f,.846f,zc},{.04f,.008f,2.286f},light);
    auto first=m.vertices.size();
    sockets(m,{});
    m.transform(first,translate({east-.167f,1.052f,zc+.86f})*rotateY(-90));
    for(int i=0;i<2;++i){
        Vec3 c{east-.298f,.9065f+i*.026f,zc-.854f+.020f*i};
        Surface cover{i?0x8d755fu:0x434847u};
        m.box(c+up*.013f,{.220f,.024f,.289f},0xded6c9);
        m.box(c+Vec3{-.112f,.013f,0},{.007f,.026f,.293f},cover);
        for(float h:{.001f,.025f})m.box(c+up*h,{.229f,.002f,.293f},cover);
    }
    m.slab({east-.31f,.916f,zc+.593f},{.141f,.019f,.046f},.011f,.006f,dark);
    m.rod({east-.282f,.925f,zc+.593f},{east-.282f,.928f,zc+.593f},.014f,.014f,0x655f59,14);
}
}

void Library::discussion(){
    constexpr float zc=boothZ,span=east-roomX,xc=(east+roomX)*.5f;
    constexpr float h=level-.34f, clear=2.78f, top=3.288f;
    constexpr float floor=.018f, doorMid=hinge+leaf*.5f;
    int room=addNode();
    auto& booth=nodes[room];
    auto& m=booth.solid;
    // Mount the reeded glass between metal profiles.
    m.box({xc,floor*.5f,zc},{span,floor,roomFront-roomBack},{0x817e79,Linen});
    for(float sideSign:{-1.f,1.f}){
        float z=sideSign<0?roomBack:roomFront;
        m.box({xc,h/2,z},{span,h,.14f},0xe2dfd9);
        m.box({roomX,h/2,z},{.144f,h,.20f},panel);
        m.box({xc,.069f,z-sideSign*.086f},{span,.104f,.03f},edging);
        for(int i=0;i<8;i++){
            float x=roomX+.454f+.645f*i;
            m.rounded({x,1.61f,z-sideSign*.096f},{.641f,2.966f,.049f},.006f,{0xc3bcb0,Linen});
        }
        m.box({east-.501f,1.61f,z-sideSign*.125f},{.748f,2.965f,.011f},0x383432);
        for(int i=0;i<9;i++)
            m.box({east-.17f-i*.083f,1.61f,z-sideSign*.149f},{.055f,2.964f,.041f},panel);
        m.box({xc,3.102f,z-sideSign*.119f},{span,.029f,.101f},edging);
        m.box({xc,3.084f,z-sideSign*.134f},{span-.13f,.007f,.028f},light);
    }
    m.box({roomX,(top+h)/2,zc},{.153f,h-top,roomFront-roomBack-.15f},panel);
    for(int i=-2;i<=2;i++)
        m.box({roomX-.079f,(top+h)*.5f,zc+.79f*i},{.008f,h-top,.006f},edging);
    m.label({roomX-.085f,3.543f,zc},{0,0,1.10f},{0,.275f,0},7,0xf2e5cc);
    m.box({xc,3.383f,zc},{span-.07f,.186f,4.04f},0xebe7df);
    m.box({roomX,top-.036f,zc},{.111f,.072f,4.064f},edging);
    for(float x:{6.77f,8.15f,9.52f}){
        m.box({x,3.273f,zc},{.048f,.028f,3.406f},dark);
        m.box({x,3.257f,zc},{.026f,.005f,2.75f},light);
    }
    for(float s:{-1.f,1.f}){
        float jamb=doorMid+s*(leaf/2+.039f), outside=zc+s*1.972f;
        float width=std::abs(outside-jamb)-.064f, mid=(outside+jamb)/2;
        for(float z:{outside,jamb}){
            m.box({roomX,1.62f,z},{.105f,3.24f,.069f},panel);
            m.box({roomX-.056f,1.62f,z},{.009f,3.24f,.025f},edging);
        }
        m.box({roomX,.041f,mid},{.11f,.082f,width},edging);
        booth.glass.box({roomX,1.66f,mid},{.012f,3.167f,width},{0xe3dfd7,Reeded});
        for(float k:{-1.f,1.f})
            m.box({roomX,1.655f,mid+k*(width*.5f-.012f)},{.038f,3.152f,.024f},dark);
    }
    m.box({roomX,clear+.039f,doorMid},{.11f,.068f,leaf+.02f},edging);
    booth.glass.box({roomX,3.032f,doorMid},{.012f,.425f,leaf},{0xdfe3e1,Glass});
    // The door and handle share a parent node at the hinge.
    door=addNode({},room);
    auto& frame=nodes[door];
    frame.glass.box({0,1.407f,leaf/2},{.012f,clear-.125f,leaf-.084f},{0xd9e2e4,Glass});
    for(float z:{.024f,leaf-.024f})frame.solid.box({0,1.405f,z},{.057f,clear-.045f,.046f},panel);
    for(float y:{.064f,clear-.033f})frame.solid.box({0,y,leaf/2},{.062f,.058f,leaf-.009f},edging);
    for(float y:{.232f,1.357f,2.551f}){
        m.rod({roomX+.037f,y,hinge},{roomX+.037f,y+.118f,hinge},.015f,.015f,dark);
        frame.solid.box({.033f,y+.061f,.034f},{.009f,.102f,.063f},dark);
    }
    for(float s:{-1.f,1.f}){
        float x=.097f*s;
        frame.solid.rod({x,.875f,leaf-.128f},{x,1.609f,leaf-.128f},.014f,.014f,dark,20);
        for(float y:{.93f,1.553f}){
            frame.solid.rod({x,y,leaf-.128f},{0,y,leaf-.128f},.011f,.011f,gold);
            frame.solid.rod({0,y,leaf-.128f},{.019f*s,y,leaf-.128f},.021f,.021f,dark);
        }
    }

    // The sign belongs to the fixed door frame.
    Vec3 signCenter{roomX-.084f,1.445f,doorMid+leaf*.5f+.203f};
    m.box(signCenter+Vec3{.021f,0,-.074f},{.017f,.09f,.237f},dark);
    m.rounded(signCenter,{.027f,.240f,.240f},.009f,dark);
    Vec3 a{0,0,.110f},b{0,.110f,0},p=signCenter+Vec3{-.014f,0,0};
    m.quad(p-a-b,p+a-b,p+a+b,p-a+b,{0xffffff,Wayfinding},{.7505f,.1880f},{.9995f,.4370f});
    // Build both benches in local space, then rotate the pair.
    for(float s:{-1.f,1.f}){
        auto first=m.vertices.size();
        bench(m);
        m.transform(first,translate({boothX,floor,zc+s*.956f})*rotateY(s>0?0.f:180.f));
    }
    auto first=m.vertices.size();
    seminarTable(m);
    m.transform(first,translate({boothX,0,zc}));
    // Derive the contact patches from the local prop positions.
    auto& contacts=booth.glass;
    Vec3 surface{boothX,.759f,zc};
    contacts.contact(surface+Vec3{-.515f,0,-.312f},.374f,.245f,173.f);
    contacts.contact(surface+Vec3{-.544f,0,.298f},.44f,.302f,9.f);
    contacts.contact(surface+Vec3{.50f,0,-.326f},.216f,.304f,170.f);
    contacts.contact(surface+Vec3{.645f,0,.226f},.106f,.106f,0,true);
    contacts.contact(surface,.318f,.134f);
    mediaWall(m);
}
