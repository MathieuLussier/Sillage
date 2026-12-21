// The graph is the minimum navigable floor. This is *additional* free space,
// never a subtraction from a required crossing, chamber or side room.
float provinceFloor(int area,int plan,V p,float bank,float ripple){
    if(p.x>=28.f||std::abs(p.y)>132.f)return -100.f;
    const float x=p.x+83.f,y=p.y,phase=float(plan%13)-6.f;
    auto fold=[](float n,float spacing){return std::abs(n-spacing*std::round(n/spacing));};
    auto radius=[](float u,float v){return std::sqrt(u*u+v*v);};
    const float inland=lower(lower(bank,24.f-p.x),123.f-std::abs(y));
    switch(area){
    case 3:{ // Vary the diagonal orchard rows, keeping a central headland.
        const float bed=fold(x+.38f*y+phase,32.f);
        const float ford=fold(y-.32f*x,51.f);
        const float brook=std::abs(y-26.f*std::sin(.055f*x)+phase);
        return lower(inland,higher(5.f-ford,higher(5.f-bed,brook-5.2f+.11f*ripple)));
    }
    case 4:{ // Axial streets around staggered districts and breaches.
        const float dx=fold(x+phase,42),dy=fold(y-phase,36);
        const float block=lower(dx-12,dy-9);
        const float avenue=7.4f-std::abs(y+.53f*x-phase);
        return lower(inland,higher(higher(5.8f-lower(dx,dy),block),avenue));
    }
    case 5:{
        const float d=radius(x+.3f*phase,(y+phase)*.94f);
        return lower(inland,higher(8.4f-fold(d+phase,27),higher(5.f-std::abs(x-.48f*y),6.f-std::abs(y+.47f*x))));
    }
    case 6:{ // Three frozen expanses split by a broken pressure ridge.
        float sheet=higher(59-radius(x+47,y+phase),higher(47-radius(x-29,y-40),49-radius(x-28,y+51)));
        const float cleft=std::abs(x-.24f*y+.28f*ripple);
        sheet=lower(sheet,higher(cleft-4.8f,7.f-std::abs(y+18+phase)));
        return lower(inland,sheet);
    }
    case 7:{
        const float u=fold(.81f*x+.59f*y+phase,49),v=fold(.81f*y-.59f*x,44);
        return lower(inland,higher(4.7f-lower(u,v),16.f-higher(u,v)));
    }
    case 8:{
        const float a=fold(x-.51f*y,42),b=fold(y+phase,40);
        return lower(inland,higher(14.f-radius(a,b)+.56f*ripple,5.5f-std::abs(x+.65f*y+phase)));
    }
    case 9:{
        const float cut=fold(y+.23f*x+11.f*std::sin(x*.082f+phase*.12f)+ripple,42);
        return lower(inland,higher(cut-7.7f,4.1f-fold(x-.48f*y,58)));
    }
    case 10:{
        const float ring=higher(std::abs(x)-61.f,std::abs(y)-82.f);
        return lower(inland,higher(9.f-std::abs(ring),higher(6.f-fold(x+phase,32),4.8f-fold(y,26))));
    }
    default:return -100.f; // Islands have only graph platforms and bridges.
    }
}
// No detached speck of apparent floor on the far side of a ravine. This
// flood is performed once, independent of decoration detail and of combat.
template<int Rows,int Cols>
void joinProvince(float (&field)[Rows][Cols],V entry){
    auto visited=std::make_unique<uint8_t[]>(Rows*Cols);
    auto nodes=std::make_unique<int[]>(Rows*Cols);
    int end=0;
    auto add=[&](int i,int j){
        if(i<0||i>=Rows||j<0||j>=Cols||field[i][j]<.46f)return;
        const int floodCell=i*Cols+j;
        if(visited[floodCell])return;
        visited[floodCell]=1;nodes[end++]=floodCell;
    };
    add(int(entry.x+208),int(entry.y+224));
    for(int n=0;n<end;++n){
        const int i=nodes[n]/Cols,j=nodes[n]%Cols;
        add(i-1,j);add(i+1,j);add(i,j-1);add(i,j+1);
    }
    for(int i=0;i<Rows;++i)for(int j=0;j<Cols;++j)
        if(field[i][j]>=.46f&&!visited[i*Cols+j])field[i][j]=-2.5f;
}
