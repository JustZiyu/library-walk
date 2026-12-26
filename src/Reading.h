#pragma once
#include "Geometry.h"

// Each chair maps to a book. Bookmarks persist until reset or exit.
struct Reading {
    struct Book {
        int chair;
        Mat4 pose;            // Spine transform. Local +Z points toward the reader.
        int initial, page;    // Each index selects a two-page spread.
    };
    std::vector<Book> books;
    Mesh pages;
    unsigned revision=0;     // Upload the paper mesh only when the revision changes.
    int active=-1;
    int direction=0;
    float elapsed=0;
    static constexpr float duration=.76f;

    const Book* current() const { return active<0?nullptr:&books[active]; }
    void add(int chair,const Mat4& pose,int page) {
        books.push_back({chair,pose,page,page});
    }
    bool open(int chair);
    void close();
    void turn(int step);
    void update(float seconds);
    void reset();
private:
    void rebuild();
};
