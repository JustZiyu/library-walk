// Upper-floor desks face local -Z.
namespace {
void quietPlace(Mesh& m,int i) {
    // Offset the wood grain on each panel.
    auto top=m.vertices.size();
    m.slab({0,deskY-.018f,0},{2.020f,.036f,1.030f},.047f,.006f,{0x72523e,Desktop});
    for(size_t j=top;j<m.vertices.size();++j){
        m.vertices[j].uv.x+=.216f*i;
        m.vertices[j].uv.y+=.078f*(i%3);
    }
    for(float side:{-1.f,1.f}){
        float x=.956f*side;
        m.box({x,.356f,-.020f},{.036f,.712f,.911f},column);
        m.box({x,.706f,-.020f},{.067f,.018f,.922f},steel);
        m.box({x,.015f,-.02f},{.040f,.03f,.921f},black);
    }
    m.box({0,.69f,-.367f},{1.886f,.050f,.045f},steel);
    m.box({0,.695f,.342f},{1.886f,.040f,.030f},steel);
    m.box({0,.616f,-.443f},{1.89f,.016f,.123f},black);
    for(float x:{-.54f,.54f})m.box({x,.65f,-.467f},{.022f,.130f,.057f},black);

    // Keep cables behind the partitions, outside the lamp's reach.
    m.rounded({0,1.121f,-.561f},{2.023f,.814f,.074f},.021f,{0xb7afa4,Linen});
    m.box({0,.765f,-.516f},{2.019f,.028f,.018f},edge);
    m.box({0,1.525f,-.553f},{2.019f,.029f,.105f},walnut);
    for(float x:{-.815f,.815f})m.box({x,1.148f,-.524f},{.003f,.721f,.0015f},0x887d70);
    Vec3 outlet{-.642f,.855f,-.509f};
    m.rounded(outlet,{.228f,.082f,.033f},.010f,black);
    for(float x:{-.067f,-.005f}){
        Vec3 p=outlet+Vec3{x,0,.016f};
        m.rod(p,p+Vec3{0,0,.003f},.023f,.023f,steel,16);
        for(float u:{-.008f,.008f})m.box(p+Vec3{u,0,.0034f},{.003f,.012f,.001f},0x151514);
    }
    for(float y:{-.011f,.011f}){
        m.box(outlet+Vec3{.064f,y,.017f},{.024f,.008f,.002f},0x918c84);
        m.box(outlet+Vec3{.064f,y,.018f},{.019f,.004f,.001f},0x151515);
    }
    Vec3 cable{-.653f,deskY,-.400f};
    m.rod(cable,cable+up*.002f,.031f,.031f,steel,24);
    m.box(cable+Vec3{0,.0022f,.007f},{.029f,.001f,.007f},0x222120);
}

void quietMaterials(Mesh& m,Mesh& shadow,int i,Reading& reading,int chairId,const Mat4& deskPose) {
    // Vary the equipment at each desk.
    auto book=[&](float x,float z,float angle,int page){
        auto first=m.vertices.size();
        studyBook(m,{},page,true);
        const Mat4 bookPose=translate({x,deskY,z})*rotateY(angle);
        reading.add(chairId,deskPose*bookPose,page);
        shadow.contact({x,deskY,z},.44f,.302f,angle);
        m.transform(first,bookPose);
    };
    auto journal=[&](float x,float z,float angle){
        auto first=m.vertices.size();
        notebook(m,{},0x454947);
        shadow.contact({x,deskY,z},.169f,.236f,angle);
        m.box({.055f,.0335f,0},{.010f,.0012f,.235f},0x927c62);
        m.transform(first,translate({x,deskY,z})*rotateY(angle));
    };
    switch(i){
    case 0:
        book(-.219f,.105f,-11.f,2);
        studyNote(m,{.227f,deskY,.134f},-9.f,1);
        shadow.contact({.227f,deskY,.134f},.216f,.304f,-9.f);
        pen(m,{.420f,deskY,.156f},6.f);
        break;
    case 1:
        laptop(m,{-.035f,deskY,.170f},0.f,0);
        shadow.contact({-.035f,deskY,.170f},.374f,.245f,0.f);
        book(-.515f,.145f,-7.f,1);
        studyNote(m,{.356f,deskY,.180f},-8.f,2);
        shadow.contact({.356f,deskY,.180f},.216f,.304f,-8.f);
        pen(m,{.558f,deskY,.191f},15.f);
        break;
    case 3:
        laptop(m,{.021f,deskY,.105f},0.f,2,true);
        shadow.contact({.021f,deskY,.105f},.374f,.245f,0.f);
        journal(-.452f,.043f,7.f);
        tumbler(m,{.555f,deskY,-.045f},0x75463b);
        shadow.contact({.555f,deskY,-.045f},.092f,.092f,0,true);
        break;
    case 4:
        book(.039f,.187f,4.f,0);
        journal(.481f,.038f,-7.f);
        pen(m,{.354f,deskY,.182f},-4.f);
        break;
    case 5:
        studyNote(m,{.017f,deskY,.128f},-13.f,3);
        shadow.contact({.017f,deskY,.128f},.216f,.304f,-13.f);
        pen(m,{.217f,deskY,.129f},8.f);
        tumbler(m,{-.487f,deskY,-.066f},0x434a4d);
        shadow.contact({-.487f,deskY,-.066f},.092f,.092f,0,true);
        break;
    case 6:
        laptop(m,{-.060f,deskY,.122f},0.f,3);
        shadow.contact({-.060f,deskY,.122f},.374f,.245f,0.f);
        studyNote(m,{.324f,deskY,.170f},-5.f,4);
        shadow.contact({.324f,deskY,.170f},.216f,.304f,-5.f);
        pen(m,{.511f,deskY,.145f},12.f);
        break;
    default: break; // A03 and A08 are empty.
    }
}

void quietPartition(Mesh& m,float z,int i){
    m.box({9.36f,.023f,z},{1.822f,.046f,.043f},steel);
    m.rounded({9.36f,.701f,z},{1.924f,1.318f,.056f},.022f,{0x90897f,Linen});
    m.box({9.36f,1.364f,z},{1.922f,.016f,.052f},walnut);
    m.box({8.400f,.703f,z},{.026f,1.332f,.055f},column);
    if(i==upperSeats)return;
    Vec3 tag{8.378f,1.174f,z};
    m.rounded(tag,{.036f,.101f,.272f},.009f,edge);
    studyNumber(m,tag+Vec3{-.0188f,0,0},{0,0,.243f},{0,.081f,0},12+i);
}
}

void Library::study(){
    // Use one local transform for each desk and all of its props.
    int floorNode=addNode(translate({0,level,0}));
    auto& m=nodes[floorNode].solid;
    constexpr float first=-5.35f,pitch=2.10f;
    for(int i=0;i<upperSeats;i++){
        float z=first+pitch*i;
        quietPartition(m,z-pitch*.5f,i);
        int place=addNode(translate({9.75f,0,z})*rotateY(-90.f),floorNode);
        auto& desk=nodes[place].solid;
        quietPlace(desk,i);
        auto& contacts=nodes[place].glass;
        // Leave space behind each chair for the aisle.
        upstairsChairs[i]=addNode(translate({0,0,.838f}),place);
        quietMaterials(desk,contacts,i,reading,upstairsChairs[i],nodes[floorNode].local*nodes[place].local);
        if(i<3)contacts.contact({.529f,deskY,-.237f},.23f,.23f,0,true);
        else contacts.contact({.58f,deskY,-.316f},.158f,.158f,0,true);
        chair(nodes[upstairsChairs[i]].solid,seat);
        // The first three desks have articulated lamps. A02 is interactive.
        if(i<3)lamp(i,{9.987f,level+deskY,z+.529f});
        else {
            m.rod({10.066f,deskY,z+.58f},{10.066f,deskY+.020f,z+.58f},.079f,.073f,black,20);
            beam(m,{10.066f,deskY+.01f,z+.58f},{10.066f,1.316f,z+.58f},.011f,black);
            m.box({10.066f,1.316f,z+.2f},{.073f,.026f,.820f},black);
            m.box({10.066f,1.298f,z+.2f},{.054f,.016f,.8f},lampWhite);
        }
        m.box({10.31f,2.218f,z},{.17f,1.16f,2.054f},plaster);
        m.box({10.26f,2.854f,z},{.298f,.098f,pitch},walnut);
        m.box({10.159f,2.798f,z},{.043f,.018f,2.064f},lampWhite);
        m.box({10.248f,2.212f,z-1.05f},{.16f,1.204f,.052f},column);
        m.box({10.184f,1.602f,z},{.32f,.068f,pitch},walnut);
        m.box({10.221f,2.554f,z},{.014f,.094f,1.226f},steel);
        for(int k=-2;k<=2;k++)
            m.box({10.210f,2.554f+.018f*k,z},{.016f,.010f,1.211f},plaster);
    }
    float last=first+pitch*(upperSeats-.5f);
    quietPartition(m,last,upperSeats);
    m.box({10.248f,2.212f,last},{.16f,1.204f,.052f},column);
    // Place signage relative to the floor node.
    m.label({8.453f,2.204f,front-.015f},{-2.332f,0,0},{0,.583f,0},3,0x44332b);
}
