"""Local heraldic pigments for the articulated heroes, after the Fleet check.

Use the primitive labels recorded by HeroRigs. Keep the shared glaze, light
marks and equipment masks independent of the painted facets.
"""

# Cape panels, from the centre seam to the outer pleat. A row in the weave
# follows both triangles of the same fold, including the forked lower edge.
# (lining, shadow, body, light, ridge), upper weave, lower weave.
CLOTH=(
    ('530e2d 801039 a11837 d32b3e f95642','433211','433210'), # heraldic red, bright centre
    ('381b21 562821 793c24 ac582b de8941','112234','001223'), # short hide, rubbed at the sides
    ('10312f 125149 23674e 448759 76ab63','122341','234110'), # green chevrons
    ('2d194c 4a267a 7336a0 9857cf cc83eb','211232','123443'), # violet lining at the turn
    ('565781 889ac0 c5d4eb fff3de fffbe9','433321','432110'), # ivory mantle, cool half-tones
    ('280f27 4e1030 80152f b92536 f34a33','011234','001134'), # dark heart, red split tails
    ('123264 144d90 1278bb 24abe0 80e5f4','423210','344321'), # glacial fan
    ('170d28 2c103e 4c1653 68246b 9e4889','001230','112341'), # plum ribs
    ('111931 102f3b 15504c 20716a 439887','012331','012443'), # cowl shadow, verdigris folds
)

# Lower plate, middle plane, bevel, polished edge. Materials are sRGB keys,
# like Forge.material; the regular MotionExport path also paints the .blend.
STEEL=('253457','476991','a9cde5','edfbff')
BRONZE=('552630','914326','dd8235','ffce64')
GOLD=('863727','ca6e26','ffbb40','fff1ab')
IVORY=('765043','af825e','efd4a2','fff7d7')
FROST=('193d78','387aa2','9bd8ee','efffff')
AZURE=('102154','123d76','1268aa','1d9acc')
VIOLET=('291442','4a2677','8952bd','b17fe3')
PINE=('112f30','195443','38795a','649951')
NIGHT=('110c26','241039','46245b','70367a')
WOOD=('301526','61252a','934626','d4873f')
IRON=('261932','472f45','84738a','d7cad1')
PLATES=(STEEL,BRONZE,PINE,VIOLET,GOLD,IRON,FROST,NIGHT,STEEL)

def facet(i,part,source,trace,coords,normal):
    if '+' in source:return source
    kind=trace[0][0]
    sub=trace[1][0] if len(trace)>1 else ''
    # Edges are painted in bind space: broad light-facing caps, narrower
    # side planes. The game's baked normal shading still applies to each.
    slope=normal.z
    band=3 if slope>.68 else 2 if slope>.1 else 1 if slope>-.4 else 0
    if kind=='cape':
        _,row,fold,_,_=coords[0]
        if row==4:return source   # original braid / emissive hem
        palette,upper,lower=CLOTH[i]
        weave=upper if row<2 else lower
        tone=0 if fold==12 else int(weave[min(abs(5-fold),abs(6-fold))])
        if row==0 or row==5:tone=max(0,tone-1)
        return palette.split()[tone]
    if kind=='arm':
        if sub=='section':
            if source in ('f8af3a','fff0ad','b96429'):return GOLD[band]
            if source=='e8c99f':return IVORY[band]
            if source=='e2f4ff':return (FROST if i==6 else STEEL)[3]
            return PLATES[i][band]
        return source
    if part=='body':
        if kind=='hood' and sub in ('section','panel'):
            return {2:PINE,3:VIOLET,6:AZURE,7:NIGHT,8:NIGHT}[i][band]
        if kind=='helmet' and sub=='section' and source not in ('131f39','f8af3a','283955'):
            return (IVORY if i==4 else PLATES[i])[band]
        if kind=='spike':
            if i==3:return VIOLET[band]
            if i==6:return AZURE[band]
            if i==7:return NIGHT[band]
        if i in (1,5,8) and source in ('e8c99f','fff3de'):return IVORY[band]
        if i==2 and kind=='rod':return WOOD[band] if source=='482423' else GOLD[band]
        return source
    if kind=='shield':
        if source in ('fff3de','fff0ad'):return GOLD[3]
        if source=='f8af3a':return GOLD[2]
        if sub=='panel':
            r,g,b=bytes.fromhex(source)
            if b>r or g<75:return (AZURE if i==0 else ('5d102d','85102c','ca2335','fa5a40'))[band]
            return GOLD[band]
    if kind=='longsword':
        if not sub:return '7597bf' if source=='9ab8d6' else STEEL[3]
        return WOOD[band] if source=='462634' else GOLD[band]
    if kind=='axe':
        if sub=='panel':
            if source=='e2f4ff':return STEEL[3]
            if source=='9ab8d6':return STEEL[2]
            return (STEEL if i==1 else IRON)[band]
        if source=='713d28':return WOOD[band]
        return (BRONZE if i==1 else STEEL)[band]
    if kind=='bow':
        if source=='fff3de':return source # bowstring
        return (WOOD if source in ('482423','914425') else GOLD)[band]
    if kind=='pole':
        if source=='f8af3a':return GOLD[band]
        return {3:VIOLET,4:WOOD,6:FROST,7:NIGHT,8:NIGHT}[i][band]
    if i==1:return BRONZE[band] if kind=='oval' else GOLD[band]
    if i==2:return IVORY[band] if kind=='gem' else BRONZE[band]
    if i==3:return VIOLET[band] if kind=='gem' else GOLD[band]
    if i==4:return IVORY[band] if source=='fff3de' else GOLD[band]
    if i==6:return FROST[band]
    if i==7:
        if part=='guard':return GOLD[band] if source=='f8af3a' else VIOLET[band]
        return STEEL[band] if source=='9ab8d6' else VIOLET[band]
    if i==8:return STEEL[band] if source=='283955' else IVORY[band]
    return source

def apply(index,part,mesh,meta,triangles,material):
    if part in ('left','right'):return
    slots={m.name.split()[1]:j for j,m in enumerate(mesh.materials)}
    for face,(trace,coords),(_,_,_,source) in zip(mesh.polygons,meta,triangles,strict=True):
        key=facet(index,part,source,trace,coords,face.normal)
        if key==source:continue
        assert '+' not in source and '+' not in key
        if key not in slots:
            slots[key]=len(mesh.materials)
            mesh.materials.append(material(key))
        face.material_index=slots[key]
