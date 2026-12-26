#pragma once

#include <glad/gl.h>

class HelpOverlay {
public:
    HelpOverlay();
    ~HelpOverlay();
    HelpOverlay(const HelpOverlay&) = delete;
    HelpOverlay& operator=(const HelpOverlay&) = delete;

    // Draw after postprocessing with the default framebuffer bound and depth testing off.
    void draw(int width, int height,int tip=-1,float opacity=1.f) const;

private:
    GLuint program=0, vao=0, texture=0;
    GLint panelSize=-1;
    int panelWidth=0, panelHeight=0;
};
