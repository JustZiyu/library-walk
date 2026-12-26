#pragma once
#include "Geometry.h"
#include <deque>
#include <array>
#include "Walkers.h"
#include "Reading.h"

// All dimensions are in meters. The entrance looks along -Z. The glass wall faces -X.
namespace Plan {
constexpr float level=4.14f, roof=8.25f, west=-8.65f, east=10.4f;
constexpr float back=-10.4f, front=12.4f, gallery=-7.65f, side=6.75f;
constexpr float stairX=4.91f, start=-5.95f, tread=.314f, rise=level/24;
constexpr float flight=12*tread, landing=1.54f, end=start+2*flight+landing;
constexpr float roomX=4.96f, roomBack=3.45f, roomFront=7.65f, hinge=4.95f, leaf=1.18f;
constexpr float eye=1.64f;
// Geometry, collision bounds and contact shadows share the same row spacing.
constexpr int rows=6;
constexpr float podX=2.118f, firstZ=7.7f, spacing=2.61f, chairZ=.678f;
constexpr float tableHalf=.91f, tableBack=-.54f;
constexpr float shellRadius=.042f, shellX=tableHalf+shellRadius;
constexpr float footX=.269f, footZ=.239f;
constexpr float stripZ=tableBack+.085f, stripHalf=.314f;
constexpr int upperSeats=8;
constexpr float deskY=.751f, boothZ=(roomBack+roomFront)*.5f;
constexpr float boothX=8.13f, boothHalf=1.186f, boothDepth=1.358f;

// Desk coordinates are local to the pod, offset away from the center aisle.
namespace Sample {
constexpr float half=.990f, rear=-.620f, front=.360f, thick=.036f;
constexpr float corner=.314f, gap=.004f, padding=.027f, tip=.476f;
constexpr float extent=half+gap+2*padding, inset=extent-(shellX+shellRadius);
constexpr Vec3 origin={-podX-inset,0,firstZ};
constexpr float barZ=rear+.059f, barY=1.236f, barHalf=.404f;
constexpr Vec3 computer={-.022f,deskY,.005f}, textbook={-.474f,deskY,.071f};
constexpr Vec3 notes={.407f,deskY,.074f}, bottle={.654f,deskY,-.247f};
constexpr Vec3 mousePos={.228f,deskY,.083f}, pencil={.579f,deskY,.108f};
constexpr float bookYaw=-8, notesYaw=-9;
constexpr float foot=.865f;
}
constexpr float centerX=podX+Sample::inset;
constexpr Vec3 pod(int sideSign,int row) { return {sideSign*centerX,0,firstZ-spacing*row}; }
}

// Parents precede children in the scene graph. Each node separates solid and transparent geometry.
struct Node {
    int parent;
    Mat4 local, world;
    Mesh solid, glass;
};

struct Library {
    std::deque<Node> nodes;
    std::array<Vec3,3> lights, lightDirections;
    static constexpr float restingArmAngle=13.f;
    float doorAngle=0, armAngle=restingArmAngle, lampIntensity=1.f;
    bool doorOpen=false, screenOn=true, lampOn=true;
    int period=0;  // Afternoon, sunset, night.
    std::array<int,Plan::rows*2> readingChairs{}; // Seated viewers face local -Z.
    std::array<int,Plan::upperSeats> upstairsChairs{};
    Library();
    // Weather transitions are independent of the lighting preset.
    enum class Weather { Clear, Overcast, Rain };
    Weather weather=Weather::Clear;
    float cloud=0, rain=0, weatherTime=0;
    Walkers walkers;
    Reading reading;
    void changeWeather();
    void resetWeather();
    void update(float seconds,float armInput);
    bool canMove(Vec3 eye) const;
    bool walk(Vec3& eye, Vec3 offset) const;
    static float floorAt(float x,float z);
private:
    void updateWeather(float dt);
    void buildWalkers();
    void moveWalkers(float dt);
    int door, lowerArm;
    std::array<int,3> shades;
    // A parent of -1 denotes a root node.
    int addNode(Mat4 local={},int parent=-1);
    void architecture();
    void stacks();
    void circulation();
    void hall();
    void discussion();
    void study();
    void landscape();
    void lamp(int index,Vec3 base);
};
