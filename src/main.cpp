#include <windows.h>
#include "Renderer.h"
#include "HelpOverlay.h"
#include <GLFW/glfw3.h>
#include <bitset>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace fs = std::filesystem;

Vec3 Camera::forward() const {
    // Yaw and pitch are in degrees. Zero points along the negative Z axis.
    float a=radians(yaw), b=radians(pitch);
    return {std::sin(a)*std::cos(b),std::sin(b),-std::cos(a)*std::cos(b)};
}

void Camera::preset(int number) {
    switch (number) {
    // Presets store eye position, yaw, pitch, vertical shift and vertical field of view.
    case 10: *this={{-1.11f,1.64f,9.94f},-25.f,-19.f}; break;
    case 11: *this={{-2.15f,2.38f,7.63f},0.f,-90.f}; break;
    // F8 frames the adjustable lamp upstairs.
    case 12: *this={{8.38f,5.61f,-3.59f},119.f,-14.f,0,38.f}; break;
    // F4 looks out through the west window.
    case 13: *this={{-6.02f,1.56f,6.14f},-65.f,0.f,.04f}; break;
    case 1: *this={{0,Plan::eye,11.86f},0,0,.125f}; break;
    case 2: *this={{4.21f,1.64f,5.54f},90.f,-8}; break;
    // The seated views (0 and 3) use the chair transforms in selectPreset.
    case 4: *this={{5.79f,1.64f,-6.98f},180.f,11.f}; break;
    case 5: *this={{6.11f,5.78f,10.78f},12.f,-9.f}; break;
    case 6: *this={{-4.92f,5.78f,-8.89f},138.f,-14.f}; break;
    case 7: *this={{-1.42f,1.64f,-7.45f},147.f,0,.131f}; break;
    case 8: *this={{1.04f,1.64f,6.83f},72.f,0,.035f}; break;
    case 9: *this={{7.02f,5.78f,-6.29f},-120.f,-18.f}; break;
    }
}

namespace {
struct Application {
    Camera camera;
    Library library;
    bool shot=false, walking=true, help=false;
    double mouseX=0, mouseY=0;
    float pendingYaw=0, pendingPitch=0;
    std::bitset<GLFW_KEY_LAST+1> pendingKeys;

    static Application& get(GLFWwindow* window) {
        return *static_cast<Application*>(glfwGetWindowUserPointer(window));
    }

    // Hold left Alt to look around without changing the walking direction.
    bool captured=false, dragging=false, focused=true, looking=false, seated=false;
    float bodyYaw=0,bodyPitch=0,returnTime=0;
    float travel=0;
    Camera from{},target{},standing{};
    bool wasWalking=true;
    int chairId=-1;
    Camera beforeReading{};
    float tipSeconds=0;
    int tipIndex=0;
    void hint(int row,float seconds=1.65f){tipIndex=row;tipSeconds=seconds;}

    // Derive the reading camera from the book pose on either floor.
    void toggleReading(GLFWwindow* window){
        if(travel>0)return;
        auto& reading=library.reading;
        if(reading.current()){
            reading.close();
            target=beforeReading;
        }else{
            if(!seated || !reading.open(chairId)){
                hint(seated?4:3,2.4f);
                return;
            }
            beforeReading=camera;
            const Mat4& pose=reading.current()->pose;
            target.eye=pose.point({0,.70f,.035f});
            Vec3 gaze=pose.point({0,.021f,-.007f})-target.eye;
            target.yaw=std::atan2(gaze.x,-gaze.z)*180.f/pi;
            target.pitch=std::atan2(gaze.y,std::hypot(gaze.x,gaze.z))*180.f/pi;
            target.shift=0;
            int w,h;
            glfwGetFramebufferSize(window,&w,&h);
            float slope=std::max(.313f,.465f*h/std::max(1,w));
            target.fov=std::min(75.f,2.f*std::atan(slope)*180.f/pi);
        }
        from=camera;
        tipSeconds=returnTime=0;
        if(reading.current())hint(5+reading.current()->page,2.1f);
        looking=false;
        clearMouse();
        travel=.43f;
    }

    static float yawDelta(float a,float b){ return std::remainder(b-a,360.f); }
    void turn(float dx,float dy){
        if(travel>0 || !focused || (dx==0 && dy==0))return;
        returnTime=0;
        camera.yaw=std::remainder(camera.yaw+dx,360.f);
        // Avoid a degenerate camera basis at the poles. The overhead preset has its own up vector.
        camera.pitch=std::clamp(camera.pitch+dy,-88.f,88.f);
    }
    void setLook(bool active){
        if(active==looking)return;
        if(active){
            if(travel>0 || !focused)return;
            bodyYaw=camera.yaw;
            bodyPitch=camera.pitch;
            returnTime=0;
        }else returnTime=.19f;
        looking=active;
    }
    float moveYaw() const { return looking || returnTime>0 ? bodyYaw:camera.yaw; }

    void clearMouse(){ pendingYaw=pendingPitch=0; }

    void cursorMode(GLFWwindow* window){
        // Reset the cursor reference whenever the capture mode changes.
        bool turnWithMouse=focused && !help && (captured || dragging);
        if(!turnWithMouse && glfwRawMouseMotionSupported())
            glfwSetInputMode(window,GLFW_RAW_MOUSE_MOTION,GLFW_FALSE);
        glfwSetInputMode(window,GLFW_CURSOR,turnWithMouse?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL);
        if(turnWithMouse && glfwRawMouseMotionSupported())
            glfwSetInputMode(window,GLFW_RAW_MOUSE_MOTION,GLFW_TRUE);
        glfwGetCursorPos(window,&mouseX,&mouseY);
        clearMouse();
    }
    static void focus(GLFWwindow* window,int state){
        auto& self=get(window);
        self.focused=state==GLFW_TRUE;
        self.pendingKeys.reset();
        self.dragging=self.looking=false;
        self.returnTime=0;
        self.cursorMode(window);
    }

    Camera seatCamera(int nodeId) const{
        // Place the eye 1.235 m above the chair origin, facing local -Z.
        const Mat4& pose=library.nodes.at(nodeId).world;
        Vec3 gaze=pose.direction({0,0,-1});
        float heading=std::atan2(gaze.x,-gaze.z)*180.f/pi;
        return {pose.point({0,1.235f,.008f}),heading,-25.f,0};
    }
    Camera computerCamera() const{
        int chair=library.readingChairs[0];
        Camera view=seatCamera(chair);
        const auto& pod=library.nodes.at(library.nodes.at(chair).parent).world;
        // Aim the seat camera at the center of the laptop display.
        Vec3 screen=pod.point(Plan::Sample::computer+Vec3{0,.136f,-.144f});
        Vec3 direction=screen-view.eye;
        view.yaw=std::atan2(direction.x,-direction.z)*180.f/pi;
        view.pitch=std::atan2(direction.y,std::hypot(direction.x,direction.z))*180.f/pi;
        return view;
    }
    void selectPreset(int number){
        pendingKeys.reset();
        library.reading.close();
        chairId=-1;
        tipSeconds=0;
        clearMouse();
        looking=false;
        returnTime=travel=0;
        seated=(number==0 || number==3);
        walking=!seated;
        if(number==0 || number==3){
            // Stand up on the aisle side of the preset seat.
            bool top=number==3;
            standing=top?Camera{{8.12f,Plan::level+Plan::eye,-3.25f},90.f,-8.f}:
                         Camera{{Plan::Sample::origin.x,Plan::eye,Plan::firstZ+1.53f},0,-11.f};
            wasWalking=true;
            chairId=top?library.upstairsChairs[1]:library.readingChairs[0];
            camera=top?seatCamera(chairId):computerCamera();
        } else camera.preset(number);
    }

    void resetScene(GLFWwindow* window){
        library.period=0;
        library.reading.reset();
        library.resetWeather();
        library.doorOpen=false;
        library.screenOn=library.lampOn=true;
        library.armAngle=Library::restingArmAngle;
        library.lampIntensity=1.f;
        captured=dragging=false;
        selectPreset(1);
        cursorMode(window);
    }
    void sitOrStand(){
        // Save the standing pose and find the nearest accessible chair on this floor.
        if(travel>0)return;
        if(!seated){
            float best=1.48f;
            int choice=-1;
            auto consider=[&](int id){
                const Mat4& pose=library.nodes[id].world;
                Vec3 offset=camera.eye-pose.point({0,Plan::eye,0});
                if(std::abs(offset.y)>.45f)return;
                // Do not reach through the back of a partition.
                if(dot(offset,pose.direction({0,0,1}))<-.18f)return;
                float d=length(offset);
                if(d<best){best=d;choice=id;}
            };
            for(int id:library.readingChairs)consider(id);
            for(int id:library.upstairsChairs)consider(id);
            if(choice<0)return;
            standing=camera;
            wasWalking=walking;
            chairId=choice;
            target=seatCamera(choice);
            walking=false;
        }else{
            target=standing;
            chairId=-1;
        }
        target.fov=library.reading.current()?beforeReading.fov:camera.fov;
        library.reading.close();
        tipSeconds=0;
        clearMouse();
        from=camera;
        seated=!seated;
        looking=false;
        returnTime=0;
        travel=.43f;
    }
    void animateView(float dt){
        if(travel>0){
            travel=std::max(0.f,travel-dt);
            // Smoothstep eases into the seat. Interpolate yaw along the shorter arc.
            float t=1.f-travel/.43f;
            t=t*t*(3-2*t);
            camera.eye=from.eye+(target.eye-from.eye)*t;
            camera.yaw=from.yaw+yawDelta(from.yaw,target.yaw)*t;
            camera.pitch=from.pitch+(target.pitch-from.pitch)*t;
            camera.shift=from.shift+(target.shift-from.shift)*t;
            camera.fov=from.fov+(target.fov-from.fov)*t;
            if(travel==0){
                camera=target;
                if(!seated)walking=wasWalking;
            }
        } else if(returnTime>0){
            float step=std::min(1.f,dt/returnTime);
            camera.yaw+=yawDelta(camera.yaw,bodyYaw)*step;
            camera.pitch+=(bodyPitch-camera.pitch)*step;
            returnTime=std::max(0.f,returnTime-dt);
        }
    }

    static void key(GLFWwindow* window, int key, int, int action, int) {
        auto& self=get(window);
        if(action==GLFW_PRESS && (key==GLFW_KEY_H || (key==GLFW_KEY_ESCAPE && self.help))){
            // Opening the guide releases the mouse and cancels pending motion.
            self.help=!self.help;
            self.pendingKeys.reset();
            self.dragging=self.looking=false;
            self.returnTime=0;
            self.cursorMode(window);
            return;
        }
        if(self.help)return;
        if(key==GLFW_KEY_LEFT_ALT){
            if(action==GLFW_REPEAT)return;
            self.clearMouse();
            self.setLook(action!=GLFW_RELEASE);
            return;
        }
        if(action!=GLFW_PRESS)return;
        // Remember taps that start and end within a single polling interval.
        if(key==GLFW_KEY_W || key==GLFW_KEY_A || key==GLFW_KEY_S ||
           key==GLFW_KEY_D || key==GLFW_KEY_J || key==GLFW_KEY_K){
            if(self.focused)self.pendingKeys.set(key);
            return;
        }
        if(key==GLFW_KEY_F4){self.selectPreset(13);return;}
        if(key==GLFW_KEY_Y){
            self.library.changeWeather();
            self.hint(int(self.library.weather));
            return;
        }
        if(key==GLFW_KEY_B){self.toggleReading(window);return;}
        if(key==GLFW_KEY_PAGE_UP || key==GLFW_KEY_PAGE_DOWN){
            self.library.reading.turn(key==GLFW_KEY_PAGE_DOWN?1:-1);
            return;
        }
        if(key==GLFW_KEY_F6 || key==GLFW_KEY_F7){
            self.selectPreset(key==GLFW_KEY_F6?10:11);
            self.walking=key==GLFW_KEY_F6;
            return;
        }
        if(key==GLFW_KEY_F8){self.selectPreset(12);self.walking=false;return;}
        int preset=-1;
        if(key>=GLFW_KEY_0 && key<=GLFW_KEY_9)preset=key-GLFW_KEY_0;
        else if(key>=GLFW_KEY_KP_0 && key<=GLFW_KEY_KP_9)preset=key-GLFW_KEY_KP_0;
        else if(key==GLFW_KEY_C)preset=0;
        if(preset>=0){self.selectPreset(preset);return;}
        if(key==GLFW_KEY_HOME){self.resetScene(window);return;}
        if(key==GLFW_KEY_TAB){
            self.captured=!self.captured;
            self.cursorMode(window);
        }
        if(key==GLFW_KEY_R || (key==GLFW_KEY_F && self.seated)){
            self.sitOrStand();
            return;
        }
        if(key==GLFW_KEY_F && self.travel==0){
            auto& p=self.camera.eye;
            float y=Library::floorAt(p.x,p.z);
            if(y>=Plan::level && p.y<Plan::level)y=0;
            if(self.library.canMove({p.x,y+Plan::eye,p.z})){
                p.y=y+Plan::eye;
                self.walking=true;
            }
        }
        if(key==GLFW_KEY_T) self.library.period=(self.library.period+1)%3;
        if(key>=GLFW_KEY_F1 && key<=GLFW_KEY_F3) self.library.period=key-GLFW_KEY_F1;
        if(key==GLFW_KEY_L) self.library.lampOn=!self.library.lampOn;
        // Keep the brightness setting when the lamp is off.
        if(key==GLFW_KEY_EQUAL || key==GLFW_KEY_KP_ADD)
            self.library.lampIntensity=std::min(1.5f,self.library.lampIntensity+.25f);
        if(key==GLFW_KEY_MINUS || key==GLFW_KEY_KP_SUBTRACT)
            self.library.lampIntensity=std::max(.25f,self.library.lampIntensity-.25f);
        if(key==GLFW_KEY_Z && self.travel==0)self.camera.fov=Camera::defaultFov;
        // Only set a target here. The scene advances the hinge each frame.
        if (key==GLFW_KEY_O) self.library.doorOpen=!self.library.doorOpen;
        if (key==GLFW_KEY_M) self.library.screenOn=!self.library.screenOn;
        if (key==GLFW_KEY_F12) self.shot=true;
        if (key==GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window,true);
    }

    static void mouse(GLFWwindow* window, double x, double y) {
        auto& self=get(window);
        // Refresh the baseline even when the mouse is free to avoid jumps on the next drag.
        if(self.focused && !self.help && !self.travel && (self.captured || self.dragging)){
            constexpr float degreesPerPixel=.08f;
            self.pendingYaw+=float(x-self.mouseX)*degreesPerPixel;
            self.pendingPitch+=float(self.mouseY-y)*degreesPerPixel;
        }
        self.mouseX=x;
        self.mouseY=y;
    }

    static void mouseButton(GLFWwindow* window,int button,int action,int){
        auto& self=get(window);
        if(button!=GLFW_MOUSE_BUTTON_RIGHT || !self.focused || self.help)return;
        self.dragging=action==GLFW_PRESS;
        if(!self.captured)self.cursorMode(window);
    }

    void zoom(double steps){
        if(!focused || help || travel>0)return;
        float minFov=library.reading.current()?23.f:35.f;
        camera.fov=std::clamp(camera.fov-4.f*float(steps),minFov,75.f);
    }

    static void scroll(GLFWwindow* window,double,double steps){
        if(glfwGetKey(window,GLFW_KEY_LEFT_CONTROL)==GLFW_PRESS ||
           glfwGetKey(window,GLFW_KEY_RIGHT_CONTROL)==GLFW_PRESS)
            get(window).zoom(steps);
        else if(get(window).focused && !get(window).help && steps!=0)
            get(window).library.reading.turn(steps<0?1:-1);
    }

    void advance(GLFWwindow* window, float dt) {
        // Consume each tap once, including any that occurred during a camera transition.
        const auto pressed=pendingKeys;
        pendingKeys.reset();
        auto down=[&](int key) {
            return (pressed[key] || glfwGetKey(window,key)==GLFW_PRESS) ? 1.f : 0.f;
        };
        int turning=library.reading.direction;
        library.update(dt,focused && !help?down(GLFW_KEY_J)-down(GLFW_KEY_K):0.f);
        if(!focused || help)return;
        if(turning && !library.reading.direction && library.reading.current())
            hint(5+library.reading.current()->page);
        tipSeconds=std::max(0.f,tipSeconds-dt);
        animateView(dt);
        if(travel>0)return;
        // Exponential smoothing preserves mouse movement across irregular frame intervals.
        float portion=1.f-std::exp(-26.f*dt);
        float yawStep=std::abs(pendingYaw)<.01f?pendingYaw:pendingYaw*portion;
        float pitchStep=std::abs(pendingPitch)<.01f?pendingPitch:pendingPitch*portion;
        pendingYaw-=yawStep;
        pendingPitch-=pitchStep;
        turn(yawStep,pitchStep);
        turn(dt*96.f*(down(GLFW_KEY_RIGHT)-down(GLFW_KEY_LEFT)),
             dt*72.f*(down(GLFW_KEY_UP)-down(GLFW_KEY_DOWN)));
        if(seated)return;
        // Project the walking direction onto the floor, independently of camera pitch.
        float heading=radians(moveYaw());
        Vec3 front{std::sin(heading),0,-std::cos(heading)};
        Vec3 move=front*(down(GLFW_KEY_W)-down(GLFW_KEY_S))
                 +cross(front,up)*(down(GLFW_KEY_D)-down(GLFW_KEY_A))
                 +up*(down(GLFW_KEY_E)-down(GLFW_KEY_Q));
        float speed=down(GLFW_KEY_LEFT_SHIFT)>0 ? 4.65f : 2.45f;
        // Normalize the direction so diagonal movement has the same speed.
        Vec3 delta=unit(move)*(dt*speed);
        Vec3& p=camera.eye;
        if(down(GLFW_KEY_E) || down(GLFW_KEY_Q)) walking=false;
        // Keep steps below 5 cm to avoid skipping over thin obstacles.
        int steps=std::max(1,int(std::ceil(length(delta)/.05f)));
        delta=delta*(1.f/steps);
        for(int i=0;i<steps;i++){
            if(walking){
                library.walk(p,{delta.x,0,0});
                library.walk(p,{0,0,delta.z});
            } else {
                if(library.canMove({p.x+delta.x,p.y,p.z}))p.x+=delta.x;
                if(library.canMove({p.x,p.y,p.z+delta.z}))p.z+=delta.z;
                if(library.canMove({p.x,p.y+delta.y,p.z}))p.y+=delta.y;
            }
        }
    }
};

struct Options {
    fs::path output;
    int view = 1;
    int period = 0;
    Library::Weather weather = Library::Weather::Clear;
};

constexpr const char* usage =
    "Library Walk\n"
    "  LibraryWalk [--view 0-13] [--time day|sunset|night]\n"
    "              [--weather clear|cloudy|rain] [--screenshot FILE.bmp]\n"
    "  Run without --screenshot to explore. Press H for controls.\n"
    "  --screenshot saves one frame in a hidden window and exits.\n";

Options parseOptions(int argc, wchar_t** argv) {
    Options result;
    for (int i = 1; i < argc; i += 2) {
        std::wstring_view key(argv[i]);
        if (i + 1 == argc) throw std::invalid_argument("Expected an option and a value.");
        std::wstring_view value(argv[i + 1]);
        if (key == L"--view") {
            if (value.empty() || value.size() > 2 || value.find_first_not_of(L"0123456789") != value.npos)
                throw std::invalid_argument("Expected a numeric view.");
            result.view = std::stoi(std::wstring(value));
            if (result.view > 13) throw std::invalid_argument("View must be between 0 and 13.");
        } else if (key == L"--time") {
            if (value == L"day") result.period = 0;
            else if (value == L"sunset") result.period = 1;
            else if (value == L"night") result.period = 2;
            else throw std::invalid_argument("Unknown time of day.");
        } else if (key == L"--weather") {
            if (value == L"clear") result.weather = Library::Weather::Clear;
            else if (value == L"cloudy") result.weather = Library::Weather::Overcast;
            else if (value == L"rain") result.weather = Library::Weather::Rain;
            else throw std::invalid_argument("Unknown weather preset.");
        } else if (key == L"--screenshot") {
            // Resolve the command-line path before switching to the asset directory.
            fs::path path(argv[i + 1]);
            if (path.extension() != L".bmp" && path.extension() != L".BMP")
                throw std::invalid_argument("Please specify a .bmp output path.");
            result.output = fs::absolute(path);
        } else {
            throw std::invalid_argument("Unknown option.");
        }
    }
    return result;
}

void saveScreenshot(int w, int h, fs::path name = {}) {
    // OpenGL and bottom-up BMP share the same row order and four-byte alignment.
    BITMAPFILEHEADER header{};
    BITMAPINFOHEADER info{};
    header.bfType=0x4d42;
    header.bfOffBits=sizeof(header)+sizeof(info);
    info.biSize=sizeof(info);
    info.biWidth=w;
    info.biHeight=h;
    info.biPlanes=1;
    info.biBitCount=24;
    info.biSizeImage=((w*3+3)/4)*4*h;
    header.bfSize=header.bfOffBits+info.biSizeImage;
    std::vector<char> pixels(info.biSizeImage);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0,0,w,h,GL_BGR,GL_UNSIGNED_BYTE,pixels.data());
    if (glGetError() != GL_NO_ERROR) throw std::runtime_error("Could not read the rendered frame.");
    if(name.empty()){
        name="screenshots/view-"+std::to_string(GetTickCount64())+".bmp";
    }
    if (name.has_parent_path()) fs::create_directories(name.parent_path());
    std::ofstream out(name,std::ios::binary);
    out.write(reinterpret_cast<const char*>(&header),sizeof(header));
    out.write(reinterpret_cast<const char*>(&info),sizeof(info));
    out.write(pixels.data(),pixels.size());
    out.close();
    if (!out) throw std::runtime_error("Could not save the screenshot.");
    std::cout << "Saved " << name.filename().u8string() << " (" << w << "x" << h << ")\n";
}

void run(GLFWwindow* window, const Options& options) {
    glfwMakeContextCurrent(window);
    if (!gladLoadGL(glfwGetProcAddress)) throw std::runtime_error("GLAD initialization failed.");
    std::cout<<glGetString(GL_RENDERER)<<" / OpenGL "<<glGetString(GL_VERSION)<<std::endl;
    glfwSwapInterval(1);
    Application app;
    app.library.period = options.period;
    app.library.weather = options.weather;
    // Let the clouds and rain settle at a repeatable point on the animation timeline.
    app.library.update(2.f, 0.f);
    app.selectPreset(options.view);
    if (options.view == 11 || options.view == 12) app.walking = false;
    Renderer renderer(app.library);
    HelpOverlay help;
    if (!options.output.empty()) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0) throw std::runtime_error("No framebuffer available.");
        renderer.draw(app.library, app.camera, width, height);
        saveScreenshot(width, height, options.output);
        return;
    }
    glfwSetWindowUserPointer(window,&app);
    glfwSetKeyCallback(window,Application::key);
    glfwSetCursorPosCallback(window,Application::mouse);
    glfwSetMouseButtonCallback(window,Application::mouseButton);
    glfwSetScrollCallback(window,Application::scroll);
    glfwSetWindowFocusCallback(window,Application::focus);
    Application::focus(window,glfwGetWindowAttrib(window,GLFW_FOCUSED));
    double last=glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        int w,h;
        glfwGetFramebufferSize(window,&w,&h);
        if (!w || !h) {
            glfwWaitEvents();
            last=glfwGetTime();
            continue;
        }
        double now=glfwGetTime();
        // Cap the time step after a pause or a slow frame.
        app.advance(window,std::min(float(now-last),.08f));
        last=now;
        renderer.draw(app.library,app.camera,w,h);
        if (app.shot) {
            try {
                saveScreenshot(w,h);
            }
            catch(const std::exception& e){ std::cerr<<e.what()<<std::endl; }
            app.shot=false;
        }
        if(app.help)help.draw(w,h);
        else if(app.tipSeconds>0)help.draw(w,h,app.tipIndex,std::min(1.f,app.tipSeconds*3.5f));
        GLenum error=glGetError();
        if (error!=GL_NO_ERROR)
            throw std::runtime_error("OpenGL error "+std::to_string(error));
        glfwSwapBuffers(window);
    }
}
}

int wmain(int argc, wchar_t** argv) {
    if (argc == 2 && std::wstring_view(argv[1]) == L"--help") {
        std::cout << usage;
        return 0;
    }
    try {
        const Options options = parseOptions(argc, argv);
        wchar_t module[32768];
        const DWORD length = GetModuleFileNameW(nullptr, module, 32768);
        if (!length || length >= 32768) throw std::runtime_error("Cannot locate executable.");
        fs::current_path(fs::path(module).parent_path());

        glfwSetErrorCallback([](int, const char* text) { std::cerr << text << '\n'; });
        if (!glfwInit()) throw std::runtime_error("GLFW initialization failed.");
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        int x = 0, y = 0, width = 1600;
        if (options.output.empty()) {
            if (auto* monitor = glfwGetPrimaryMonitor()) {
                int w, h;
                glfwGetMonitorWorkarea(monitor, &x, &y, &w, &h);
                width = std::max(320, std::min({1440, w - 70, (h - 100) * 16 / 9}));
                x += (w - width) / 2;
                y += (h - width * 9 / 16) / 2;
            }
        } else {
            glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        }
        auto* window = glfwCreateWindow(width, width * 9 / 16, "Library Walk", nullptr, nullptr);
        if (!window) throw std::runtime_error("Cannot open an OpenGL 3.3 core window.");
        if (options.output.empty()) glfwSetWindowPos(window, x, y);
        run(window, options);
        glfwDestroyWindow(window);
        glfwTerminate();
    } catch (const std::invalid_argument& error) {
        std::cerr << error.what() << '\n' << usage;
        return 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        glfwTerminate();
        return 1;
    }
    return 0;
}
