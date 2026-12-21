// QA/ChapterLens.py. Metres, relative to the feet, before elevation.
constexpr FRiseExtent ChapterBounds[]={
    {3.1,-0.3,5.6,true},
    {4.8,-0.2,5.0,false},
    {3.0,-0.2,5.8,false},
    {3.6,-0.2,6.0,false},
    {3.6,-0.2,5.2,false},
    {3.2,-0.1,6.3,true},
    {5.0,-0.2,4.5,false},
    {3.7,-0.3,5.2,false},
    {4.0,-0.2,6.0,false},
    {3.4,-0.2,4.0,false},
    {3.2,-0.2,6.3,false},
    {3.1,-0.1,6.3,true},
};
static_assert(sizeof(ChapterBounds)/sizeof(ChapterBounds[0])==flight::ChapterEntries);
