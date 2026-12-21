// Run state is the clock. Save just the gesture on its first real contact.
// Subsequent echoes must not start an identical swing on the disarmed boss.
static void gestureMark(Run& r,int first,int gesture,unsigned signer=0){
    int lead=-1;
    float earliest=999.f;
    for(int i=first;i<r.nZones;++i){
        const auto& z=r.zones[i];
        if(z.kind==Shrine||z.kind==Sanctuary||z.kind==Vortex)continue;
        const float eta=z.kind==Drain?drainDelay(z):z.time;
        if(eta<earliest){earliest=eta;lead=i;}
    }
    if(lead>=0){
        r.zones[lead].firstGesture=unsigned(gesture+1);
        r.zones[lead].signer=signer;
    }
}
