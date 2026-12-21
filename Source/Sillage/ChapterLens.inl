// Fit the whole rising silhouette into the *usable* rectangle. Bounds
// cover all three studies, including the wings while fully extended.
namespace {
struct FRiseExtent {double radius,floor,top;bool airborne;};
#include "ChapterBounds.inl"
static double arcLift(int code,float elapsed){
    return ChapterBounds[code].airborne?1.69*(1.-FMath::SmoothStep(.29f,1.64f,elapsed)):0.;
}
static double arcCentre(int code,float elapsed){
    const auto& bounds=ChapterBounds[code];
    return .5*(bounds.floor+bounds.top)+arcLift(code,elapsed);
}
static float arcFrame(int code,float elapsed,FVector feet,FVector focus,FRotator view,
                      double distance,float aspect,float usual,float weight){
    const auto& bounds=ChapterBounds[code];
    const double ratio=FMath::Clamp(aspect/1.778,.25,1.);
    const double bands=FMath::SmoothStep(0.f,.49f,elapsed)*
        (1.-FMath::SmoothStep(2.39f,flight::Entrance,elapsed));
    const double safe=FMath::Lerp(.456,.288*ratio,bands);
    const double sideLimit=FMath::Max(.12,.452*aspect);
    const FVector horizon=view.UnrotateVector(feet-focus);
    const double pitch=FMath::DegreesToRadians(view.Pitch);
    const double rise=FMath::Sin(pitch),forward=FMath::Cos(pitch);
    double required=usual;
    for(int edge:{-1,1})for(int cap:{0,1}){
        const double z=(cap?bounds.top:bounds.floor)+arcLift(code,elapsed);
        const double ahead=edge*bounds.radius;
        const double depth=FMath::Max(1.,distance+horizon.X+ahead*forward+z*rise);
        const double vertical=FMath::Abs(horizon.Z-ahead*rise+z*forward);
        const double horizontal=FMath::Abs(horizon.Y)+bounds.radius;
        required=FMath::Max(required,distance/depth*FMath::Max(vertical/safe,horizontal/sideLimit));
    }
    return float(FMath::Lerp(double(usual),required,double(weight)));
}
} // namespace
