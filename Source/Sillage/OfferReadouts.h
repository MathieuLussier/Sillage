#pragma once
#include "Flight.h"

// Values used by both the draft and the book. Keep the unit with the scaled
// quantity, not the hero's name. The numbers themselves come from Lineages.
namespace flight {
enum class ArtMeasure {
    Damage, Shield, Bolts, Percent, Blades, Duration, Recovery, Range, Arrows,
    Targets, Shards, HitPoints, Rays, Axes, Bleed, Shades, Spirits, Servants
};
inline ArtMeasure artMeasure(int hero,int art){
    using enum ArtMeasure;
    static constexpr ArtMeasure units[][ClassCards]={
        {Damage,Damage,Shield,Bolts,Percent,Shield,Shield,Blades,Duration,Recovery,Damage,Duration},
        {Damage,Damage,Range,Damage,Percent,Range,Range,Shield,Range,Shards,Shield,Damage},
        {Percent,Range,Damage,Arrows,Duration,Percent,Range,Duration,Duration,Targets,Recovery,Duration},
        {Bolts,Damage,Bolts,Duration,Bolts,Duration,Range,Shards,Range,Damage,Shield,Damage},
        {Percent,Damage,Range,Damage,Duration,HitPoints,Damage,Shield,Range,Rays,Duration,Damage},
        {Shield,Percent,HitPoints,Damage,Percent,HitPoints,Range,Duration,HitPoints,Axes,Duration,Damage},
        {Damage,Damage,Shield,Damage,Percent,Range,Range,Shield,Range,Damage,Shards,Duration},
        {Damage,Duration,HitPoints,Damage,Bleed,Damage,Range,Damage,Shield,Shades,Damage,Duration},
        {Shield,Damage,Shield,Spirits,Percent,Servants,Range,Shield,Duration,Duration,Servants,Shield}
    };
    static_assert(sizeof(units)/sizeof(units[0])==NPilots);
    return units[hero][art];
}

struct EquipmentReading {
    // Exact base values before enemy and situational modifiers. Do not use
    // an actual Run for this projection. The UI provides its rested preview.
    float damageBonus,critical,resist,speed,attacks,cooldown;
    int families[Houses];
    static EquipmentReading capture(const Run& hero){
        const auto& equipment=hero.gear;
        const int fire=setCount(equipment,1);
        const float weapon=1.f+.01f*(roll(equipment.blade)+roll(equipment.pieces[0]));
        return {100.f*(weapon*(fire>=2?1.08f:1.f)-1.f),
            critChance(hero,false)*100.f,resistance(hero)*100.f,
            stride(hero),attackRate(hero),powerDelay(hero),
            {fire,setCount(equipment,2),setCount(equipment,3)}};
    }
    float value(int slot)const{
        switch(slot){
        case 0:return damageBonus;
        case 1:return critical;
        case 2:return resist;
        case 3:return speed;
        case 4:return attacks;
        default:return cooldown;
        }
    }
};
struct EquipmentSwap {
    EquipmentReading before,after;
    // A single substitution may gain and lose two different bonuses at once.
    int threshold(int house)const{
        const int a=before.families[house-1],b=after.families[house-1];
        for(int count:{2,4}){
            if(a<count&&b>=count)return count;
            if(a>=count&&b<count)return -count;
        }
        return 0;
    }
};
inline EquipmentSwap equipmentSwap(Run& preview,int slot,uint16_t candidate){
    const auto old=preview.gear.pieces[slot];
    const auto before=EquipmentReading::capture(preview);
    preview.gear.pieces[slot]=candidate;
    const auto after=EquipmentReading::capture(preview);
    preview.gear.pieces[slot]=old;
    return {before,after};
}
} // namespace flight
