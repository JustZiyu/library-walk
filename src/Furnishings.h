#pragma once
#include "Geometry.h"

// Local +Y is up. Readers sit at the +Z side of the desk.
void chair(Mesh& mesh,Surface cloth);
void pen(Mesh& mesh,Vec3 center,float degrees);
void tumbler(Mesh& mesh,Vec3 base,unsigned color);
// The atlas contains three book spreads, five notepads and a label for each seat.
void studyBook(Mesh& mesh,Vec3 center,int edition,bool interactive=false);
void studyNote(Mesh& mesh,Vec3 center,float yaw,int page);
void studyNumber(Mesh& mesh,Vec3 center,Vec3 across,Vec3 vertical,int id);
// Pods run from the entrance toward the stacks, left then right in each row.
// Absent props use distant coordinates to keep their contact shadows off the desk.
struct DeskLayout {
    Vec3 computer, textbook, notes, bottle, mousePos, pencil;
    float bookYaw, notesYaw;
    int screen; // Display atlas index, or -1 for no laptop.
    int bookPage,notePage; // Negative indices omit the corresponding props.
};
const DeskLayout& deskLayout(int id);
// The display faces local +Z, with the origin at the center of the base.
void laptop(Mesh& mesh, Vec3 base,float yaw,int page, bool graphite=false);
