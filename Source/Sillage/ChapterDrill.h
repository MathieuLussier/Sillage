#pragma once
#include "ChapterDirector.h"

namespace chapter_scene {
// 0 is the unmodified road/arena sequence. 1..5 rehearse a single split
// corridor, two charges and both bows. 6..13 are the eight regional casts.
struct Exercise : Director {
    int subject=0,source=-1,launch=0,due=0,flanks=0,signals=0;
    flight::V origin{},end{};
    bool moving() const {return subject>=2&&subject<=5;}
    bool bow() const {return subject==4||subject==5;}
    bool stage(flight::Run& h,flight::Run& shadow,uint32_t key,int act,int number);
    bool advance(flight::Run& h,flight::Run& shadow);
private:
    void simulate(flight::Run& h,bool dash) const;
    bool aimed(const flight::Run& h) const;
};
} // namespace chapter_scene
