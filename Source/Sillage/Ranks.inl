// Authoritative rank totals. The card preview and the combat code use the same table.
int rankValue(int id,int rank){
    static constexpr int values[][3]={
        {2,4,6},{1,2,4},{2,4,7},{1,2,4},{16,25,40},
        {100,160,250},{15,23,35},{2,3,5},{200,260,350},{30,45,65},
        {30,48,75},{60,95,145},{25,32,42},{20,34,55},{20,32,50},
        {6,10,16},{12,20,32},{5,7,10},{4,6,9},{3,5,9},
        {30,40,52},{52,63,78},{2,4,7},{15,23,34},{7,11,17},
        {25,40,60},{2,3,5},{22,31,43},{3,2,1},{38,65,110},
        {3,5,8},{4,6,9},{12,18,28},{2,3,5},{10,16,24},
        {23,41,72},{5,8,13},{3,4,6},{4,6,10},{2,3,5},
        {3,5,8},{10,7,4},{38,70,125},{3,5,8},{5,9,15},
        {100,155,240},{1,2,4},{35,60,100},{16,26,42},{2,4,8},
        {20,32,50},{30,50,80},{55,80,120},{30,40,55},{15,25,40},
        {2,3,5},{4,3,2},{4,7,11},{1,2,3},{38,70,125}
    };
    static_assert(sizeof(values)/sizeof(*values)==NPerks);
    return id>=0&&id<NPerks&&rank>=1&&rank<=MaxRank?values[id][rank-1]:0;
}
void migrateRanks(Run& r){
    r.rules={};
    // Previously the sun egg used 2 to mean its sole charge had been spent.
    if(r.perks[58]==2){r.perks[58]=1;r.rules.spent=1;}
}
