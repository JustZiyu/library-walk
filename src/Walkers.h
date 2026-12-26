#pragma once

// Each pedestrian has one root, articulated limbs and shoe contact shadows.
struct Walkers {
    struct Limb {
        int thigh, shin, shoe, shade, sleeve, forearm;
    };
    struct Student {
        int root, body, head, umbrella;
        Limb limbs[2];
        bool present=true;
    };
    static constexpr int count=10;
    Student students[count]{};
    int firstNode=-1;
    double elapsed=0;
};
