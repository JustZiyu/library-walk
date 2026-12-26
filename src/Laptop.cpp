#include "Furnishings.h"

// The keyboard faces the viewer on local +Z.
namespace {
constexpr Surface graphite{0x55585e,Metal}, aluminium{0xaaaeb1,Metal}, carbon{0x22252c};
constexpr float halfWidth=.187f, hingeZ=-.113f;

void keyboard(Mesh& m){
    // Normalize key widths within each row, allowing extra space for large keys.
    constexpr float sizes[6][16]={
        {1.4f,1,1,1,1,1,1,1,1,1,1,1,1,1.3f},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1.9f},
        {1.49f,1,1,1,1,1,1,1,1,1,1,1,1,1.41f},
        {1.82f,1,1,1,1,1,1,1,1,1,1,1,2.08f},
        {2.35f,1,1,1,1,1,1,1,1,1,1,2.55f},
        {1.38f,1.1f,1.26f,5.81f,1.26f,1.1f,1,1,1}
    };
    m.slab({0,.0165f,-.039f},{.32f,.0016f,.124f},.005f,.0004f,0x353639);
    for(int row=0; row<6; row++){
        float total=0;
        for(float u:sizes[row])total+=u;
        float start=-.157f;
        for(int i=0;i<16 && sizes[row][i]>0;i++){
            float step=sizes[row][i]*.314f/total;
            float x=start+step*.5f,z=-.089f+row*.0202f;
            float w=step-.0027f,h=row?.0174f:.013f;
            m.box({x,.0183f,z},{w,.0025f,h},carbon);
            // Sample key legends only on the top faces.
            Vec3 p{x,.01964f,z},a{w*.48f,0,0},b{0,0,-h*.49f};
            m.quad(p-a-b,p+a-b,p+a+b,p-a+b,{0xffffff,KeyLegend},
                   {.5f+(i+.008f)/32.f,.5f-(row+.99f)/12.f},
                   {.5f+(i+.992f)/32.f,.5f-(row+.01f)/12.f});
            start+=step;
        }
    }
    for(float side:{-1.f,1.f})for(int i=0;i<23;i++){
        float z=-.093f+i*.00485f;
        m.box({side*.172f,.01665f,z},{.009f,.00045f,.00125f},0x43474d);
    }
}
}

void laptop(Mesh& m, Vec3 base,float yaw,int page, bool darkBody){
    auto start=m.vertices.size();
    Surface shell=darkBody?graphite:aluminium;
    m.slab({0,.004f,0},{.365f,.008f,.234f},.015f,.003f,graphite);
    m.slab({0,.011f,0},{halfWidth*2,.011f,.245f},.013f,.003f,shell);
    keyboard(m);
    m.slab({0,.0168f,.071f},{.139f,.001f,.080f},.005f,.0003f,graphite);
    m.slab({0,.0174f,.071f},{.137f,.0007f,.078f},.004f,.0002f,darkBody?0x616268:0x9ca1a6);
    m.rounded({0,.014f,.1222f},{.074f,.0036f,.0018f},.0008f,graphite);
    for(float s:{-1.f,1.f})
        m.rod({.108f*s,.018f,hingeZ},{.164f*s,.018f,hingeZ},.006f,.006f,graphite,14);
    for(float z:{-.067f,-.038f,.04f})
        m.box({-halfWidth,.011f,z},{.0006f,.004f,.012f},0x20212a);

    auto hinge=m.vertices.size();
    m.rounded({0,.122f,0},{.372f,.243f,.007f},.0034f,shell);
    m.rounded({0,.122f,.0037f},{.368f,.239f,.0016f},.0007f,0x11151c);
    m.rod({0,.237f,.0046f},{0,.237f,.005f},.00155f,.00155f,0x475465,12);
    Vec3 p{0,.1227f,.0049f},a{.176f,0,0},b{0,.110f,0};
    if(page==3) {
        // Inset display UVs to avoid touching other regions of the atlas.
        m.quad(p-a-b,p+a-b,p+a+b,p-a+b,{0xffffff,StudyScreen},
               {.0006f,.1881f},{.4994f,.4994f});
    } else {
        float u=.5f*(page%2),v=page<2?.5f:0;
        m.quad(p-a-b,p+a-b,p+a+b,p-a+b,{0xffffff,LaptopScreen},
               {u+.0006f,v+.0007f},{u+.4994f,v+.4993f});
    }
    // Rotate only the display vertices around the hinge before placing the entire laptop.
    m.transform(hinge,translate({0,.017f,hingeZ})*rotateX(-17.f));
    m.transform(start,translate(base)*rotateY(yaw));
}
