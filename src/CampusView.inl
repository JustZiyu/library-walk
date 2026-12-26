// Outdoor geometry gives the trees and distant buildings different parallax.
void Library::landscape(){
    // A fixed seed keeps the landscaping stable across runs.
    std::mt19937 rng(3167);
    auto pick=[&](float lo,float hi){return lo+(hi-lo)*float(rng()%10000)*.0001f;};
    auto ray=[](float a){return Vec3{std::cos(a),0,std::sin(a)};};
    auto& site=nodes[addNode()].solid;
    site.box({-39,-.192f,0},{62,.24f,138},{0x687449,Turf});

    // Break the curb at the crossing between the two paths.
    constexpr float crossZ=-1.85f;
    constexpr Surface paver{0xa6a39c,Floor}, kerb{0x918e85,Floor}, joint{0x686967};
    for(float x:{-11.28f,-27.38f}){
        site.box({x,-.071f,0},{2.54f,.042f,84},joint);
        for(int i=-35;i<35;i++)
            site.box({x,-.046f,1.2f*i+.6f},{2.54f,.016f,1.188f},paver);
        for(float s:{-1.f,1.f}){
            float sideX=x+s*1.325f;
            for(float q:{-1.f,1.f})
                site.box({sideX,-.052f,crossZ+q*22.f},{.11f,.074f,41.08f},kerb);
        }
    }
    site.box({-19.33f,-.062f,crossZ},{13.56f,.048f,2.92f},paver);
    for(float z:{crossZ-1.505f,crossZ+1.505f})
        site.box({-19.33f,-.052f,z},{13.56f,.074f,.09f},kerb);
    site.box({-29.93f,-.063f,crossZ},{2.56f,.05f,2.92f},paver);
    constexpr Surface iron{0x393e3d,Metal}, timber{0x806044,Oak};
    for(float z:{-16.f,-5.7f,7.24f,18.1f}){
        site.box({-13.27f,-.055f,z},{1.19f,.054f,2.38f},kerb);
        for(float q:{-.724f,.724f}){
            site.box({-13.18f,.155f,z+q},{.37f,.37f,.065f},iron);
            site.box({-13.18f,.35f,z+q},{.504f,.056f,.062f},iron);
            site.rod({-13.40f,.35f,z+q},{-13.478f,.80f,z+q},.024f,.024f,iron,6);
        }
        for(int j=0;j<5;j++)site.box({-13.369f+.094f*j,.403f,z},{.083f,.05f,1.93f},timber);
        for(int j=0;j<3;j++)site.box({-13.394f-.018f*j,.574f+.095f*j,z},{.049f,.078f,1.93f},timber);
    }
    for(float z:{-25.f,-13.f,-3.93f,2.86f,10.96f,23.5f}){
        site.rod({-13.f,-.08f,z},{-13.f,.625f,z},.078f,.070f,iron,8);
        site.rod({-13.f,.625f,z},{-13.f,.756f,z},.066f,.066f,{0xfbe0b3,Glow},8);
        site.rod({-13.f,.756f,z},{-13.f,.781f,z},.083f,.083f,iron,8);
    }

    // Recess the windows and light a few rooms at night.
    auto wing=[&](float x,float z,int bays,int floors,unsigned finish){
        auto& m=nodes[addNode()].solid;
        constexpr float pitch=3.68f,h=3.43f;
        float len=pitch*bays,high=h*floors;
        m.box({x-4,high*.5f-.04f,z},{8,high+.08f,len},finish);
        m.box({x-.13f,high+.14f,z},{1.72f,.28f,len+.42f},0xb6b6ae);
        for(int j=0;j<floors;j++){
            float y=h*j;
            m.box({x+.16f,y+.353f,z},{.39f,.806f,len},finish);
            m.box({x+.19f,y+.763f,z},{.52f,.09f,len},0xc2bfb1);
            m.box({x+.17f,y+3.19f,z},{.43f,.46f,len},finish);
            for(int i=0;i<bays;i++){
                float a=z-len*.5f+pitch*i;
                if((i==0 || i==bays-1) && bays>6){
                    m.box({x+.15f,y+h*.5f,a+pitch*.5f},{.58f,h,pitch},0x9c765f);
                    continue;
                }
                constexpr unsigned glazing[]={0x3e5055,0x40525e,0x3d474a,0x576568};
                Surface window=glazing[rng()%4];
                if(rng()%5<2)window={rng()%2?0xd4ae7bU:0x9d8b72U,Glow};
                m.quad({x+.04f,y+.79f,a+pitch},{x+.04f,y+.79f,a},
                       {x+.04f,y+3.f,a},{x+.04f,y+3.f,a+pitch},window);
                if(rng()%4==0){
                    float shade=pick(.38f,1.42f);
                    m.box({x+.07f,y+3.f-shade*.5f,a+pitch*.5f},{.03f,shade,pitch-.25f},0x8c877c);
                }
                m.box({x+.12f,y+2.505f,a+pitch*.5f},{.11f,.058f,pitch},iron);
                for(int k=1;k<3;k++)m.box({x+.112f,y+1.88f,a+pitch*k/3},{.098f,2.2f,.068f},iron);
            }
        }
        for(int i=0;i<=bays;i++)
            m.box({x+.254f,high*.5f,z-len*.5f+pitch*i},{.55f,high,.291f},finish);
    };
    wing(-34.2f,-26.4f,7,4,0xb7ae9e);
    wing(-31.2f,-1.85f,6,3,0xcac5b9);
    wing(-35.6f,22.2f,7,4,0xb8b4a9);
    site.box({-29.87f,2.92f,crossZ},{2.94f,.206f,6.17f},0x777369);
    for(float q:{-2.57f,2.57f})site.box({-29.04f,1.37f,crossZ+q},{.194f,2.90f,.194f},iron);
    site.box({-30.60f,1.37f,crossZ},{.164f,2.91f,4.87f},0x374248);
    for(int k=-2;k<2;k++){
        float z=crossZ+(k+.5f)*1.17f;
        site.box({-30.48f,1.246f,z},{.108f,2.40f,1.10f},0x566367);
        site.box({-30.417f,.925f,z},{.032f,.070f,1.10f},0xa5aaa7);
        site.box({-30.409f,2.63f,z},{.035f,.055f,.86f},{0xc3ac84,Glow});
    }
    for(float q:{-.14f,.14f})site.box({-30.383f,1.064f,crossZ+q},{.085f,.86f,.046f},iron);
    site.box({-48.f,3.83f,0},{4.f,7.82f,92},0x78838a);
    for(float z:{-42.72f,42.72f}){
        site.box({-25.f,3.87f,z},{33.f,7.96f,2.46f},0x53646a);
        for(int i=0;i<3;i++)site.box({-25.f,3.57f*i+.52f,z},{33.2f,1.022f,3.16f},0xc7c1b6);
        for(int i=0;i<12;i++)site.box({-40.f+2.72f*i,3.83f,z},{.24f,7.92f,3.19f},0xaea698);
    }

    // Anchor each foliage quad to its branch. The shadow pass uses the same cutout mask.
    auto spray=[&](Mesh& m,Vec3 base,Vec3 rise,float azimuth,float w,unsigned tint){
        int tile=int(rng()%4);
        float u=.5f*(tile%2),v=.5f*(tile/2);
        Vec3 r=ray(azimuth)*(w*.5f);
        m.quad(base-r,base+r,base+r+rise,base-r+rise,{tint,Leaves},
               {u+.002f,v+.001f},{u+.498f,v+.498f});
    };
    // Use fewer segments on trees farther from the windows.
    auto tree=[&](Mesh& m,float x,float z,float fork,float span,float height,bool nearTree){
        Vec3 root{x,-.09f,z};
        Vec3 knee=root+up*(.53f*fork)+ray(pick(0,6.28f))*.12f;
        Vec3 first=knee+up*(.47f*fork)+ray(pick(0,6.28f))*.23f;
        Surface bark{rng()%2?0x615444U:0x55493fU,Veneer};
        float thickness=span*.079f;
        Vec3 foot=root+(knee-root)*.18f;
        m.rod(root,foot,thickness*1.64f,thickness*1.14f,bark,9);
        m.rod(foot,knee+up*.02f,thickness*1.14f,thickness,bark,9);
        m.rod(knee-up*.03f,first,thickness,thickness*.76f,bark,9);
        int n=nearTree?9:6;
        float phase=pick(0,6.28f);
        constexpr unsigned hue[]={0xeff4e5,0xe3ebd2,0xffeee0,0xfffada,0xd7e9ef};
        unsigned tint=hue[rng()%5];
        for(int j=0;j<n;j++){
            float a=phase+j*2.39996f+pick(-.16f,.16f), tier=float(j)/(n-1);
            float reach=span*(1.f-.67f*tier)*pick(.78f,1.09f);
            Vec3 out=ray(a),start=first+(knee-first)*pick(0,.27f);
            Vec3 elbow=start+out*(.47f*reach)+up*(height*(.18f+.36f*tier));
            Vec3 tip=elbow+ray(a+pick(-.54f,.54f))*(.53f*reach)+up*(height*pick(.09f,.35f));
            m.rod(start,elbow,thickness*.52f,.048f,bark,6);
            m.rod(elbow,tip,.052f,.016f,bark,5);
            for(int k=0;k<(nearTree?5:3);k++){
                float phi=a+1.134f*k;
                Vec3 anchor=k==0?elbow:tip;
                Vec3 rise=up*(height*pick(.40f,.78f))+ray(phi+.71f)*(span*pick(.15f,.47f));
                spray(m,anchor,rise,phi,span*pick(1.05f,1.67f),tint);
            }
        }
    };
    auto& grove=nodes[addNode()].solid;
    // Keep a sightline open from the first desk toward the path.
    tree(grove,-15.86f,-13.75f,3.55f,2.27f,4.28f,true);
    tree(grove,-14.59f,-7.46f,3.32f,2.35f,4.21f,true);
    tree(grove,-16.10f,2.14f,3.07f,2.38f,4.17f,true);
    tree(grove,-15.16f,10.35f,3.42f,2.06f,4.09f,true);
    tree(grove,-17.35f,16.81f,2.71f,2.55f,4.74f,true);
    for(float z:{-33.f,-25.f,-20.f,24.f,31.f,38.f})
        tree(grove,pick(-18.f,-14.f),z,pick(2.2f,3.7f),pick(1.88f,2.48f),pick(2.8f,4.2f),false);
    auto& farTrees=nodes[addNode()].solid;
    for(float z:{-35.f,-29.f,-19.f,-11.f,-6.f,4.81f,14.f,22.f,31.f,36.f})
        tree(farTrees,pick(-25.f,-22.f),z,pick(1.95f,3.81f),pick(1.75f,2.72f),pick(2.62f,4.13f),false);
    for(float z:{-16.5f,-7.1f,2.3f,9.9f,16.7f}){
        for(int i=0;i<24;i++){
            float dz=(i-11.5f)*.146f+pick(-.09f,.09f);
            Vec3 p{pick(-15.22f,-14.48f),-.15f,z+dz};
            float a=pick(0,pi),h=pick(.82f,1.08f)-.11f*dz*dz;
            spray(grove,p,{pick(-.12f,.12f),h,-.08f*dz},a,1.12f,0xfff5cf);
            spray(grove,p,{pick(-.12f,.12f),h*.84f,.04f*dz},a+pi*.5f,1.05f,0xdaefde);
        }
    }
}
