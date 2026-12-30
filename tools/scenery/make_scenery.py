#!/usr/bin/env python3
"""Draws the land and sea around the maps, which the wide map view shows.

    python3 tools/scenery/make_scenery.py [--pictures FOLDER]

Places a region's maps next to each other, continues the terrain at their edges
outward, and adds shores, tree lines and cliffs where two kinds of terrain meet.
Writes graphics/scenery/*.bin and src/data/scenery.h. Run it again after changing
the edge of an outdoor map or connecting a new one. Needs numpy, scipy, Pillow.
"""
import sys
from world import *
from scipy.ndimage import distance_transform_edt, binary_erosion, uniform_filter, maximum_filter

# Kinds of terrain: water, round trees, forest, mountain, ash trees, red rock, palms
W,T,S,M,A,R_,Pm=range(1,8)
KANTO=dict(name='kanto',roots=['MAP_VERMILION_CITY','MAP_CERULEAN_CITY'],
 fill={W:[473]*4,T:[28,29,20,21],M:[113]*4},
 W=dict(n=291,nw=290,ne=292,w=298,e=300,cnw=305,cne=304),
 T=dict(top=(14,15),topw=(266,267),topw2=(250,251),topm=(180,181),l={0:30,1:22},r={0:31,1:23},bot=(36,37),bl=38,br=39),
 M=dict(n=105,nw=104,ne=106,w=112,e=114,s=121,sw=120,se=122),
 cls={W:list(range(290,293))+[298,299,300,304,305]+list(range(459,461))+list(range(464,469))+list(range(472,475))+[480,481,482,272,273,280,281],T:[10,11,20,21,22,23,28,29,30,31,36,37,38,39,14,15,250,251],M:[104,105,106,107,108,109,112,113,114,115,117,120,121,122,123,124,125,178,179,186,187]})
SEA=['ROUTE%d'%i for i in (105,107,108,109,122,124,125,126,127,128,129,130,131,132,133,134)]+['PACIFIDLOG_TOWN','MOSSDEEP_CITY','EVER_GRANDE_CITY']
HOENN=dict(name='hoenn',sea=SEA,roots=['MAP_LITTLEROOT_TOWN'],
 fill={W:[368]*4,T:[468,469,476,477],S:[199]*4,M:[113]*4},
 W=dict(n=393,nw=392,ne=394,w=400,e=402,cnw=408,cne=410),
 T=dict(top=(462,463),topw=(502,503),topw2=(468,469),topm=(462,463),l={0:470,1:476},r={0:471,1:477},bot=(484,485),bl=486,br=487),
 S=dict(n=15,nw_=403,s=23),
 M=dict(n=105,nw=104,ne=106,w=112,e=114,s=121,sw=120,se=122),
 cls={})
def classes(cfg,l,k):
    """class of every cell of a map"""
    m=l['m']; o=np.zeros(m.shape,np.uint8); b=l['b']
    if cfg['name']=='kanto':
        for c,ids in cfg['cls'].items(): o[np.isin(m,ids)]=c
        return o
    pri,sec=l['primary_tileset'],l['secondary_tileset']
    s=sec[9:]
    att=ts_attr(pri),ts_attr(sec)
    for (y,x),i in np.ndenumerate(m):
        i=int(i); a=(att[0][i] if i<512 else att[1][i-512] if i-512<len(att[1]) else 0)&0xff
        if a in WATERB: o[y,x]=W
    o[np.isin(m,[468,469,476,477,470,471,484,485,486,487,462,463,454,455])]=T
    o[np.isin(m,[198,199,14,15,22,23,29,30,31])]=S
    o[np.isin(m,list(range(104,110))+list(range(112,118))+list(range(120,126))+[137])]=M
    if s=='Fallarbor': o[(m>=600)&(m<=640)&(o==0)]=A
    if s=='Lavaridge': o[(m==625)]=R_
    if s=='Dewford': o[m==579]=Pm
    return o
def water_behaviors():
    names=re.findall(r'^\s*(MB_\w+)',open(R+'include/constants/metatile_behaviors.h').read(),re.M)
    return {i for i,n in enumerate(names) if re.search('WATER|OCEAN|SEAWEED|CURRENT|SURFAC',n) and not re.search('PUDDLE|BRIDGE',n)}
WATERB=water_behaviors()
def ts_attr(n):
    ts(n); return np.fromfile(R+PATH[n]+'/metatile_attributes.bin','<u2')
def noise(h,w,cell,rng):
    gh,gw=h//cell+2,w//cell+2; g=rng.random((gh,gw)); ys=np.arange(h)/cell; xs=np.arange(w)/cell
    y0=ys.astype(int); x0=xs.astype(int); fy=(ys-y0)[:,None]; fx=(xs-x0)[None]; fy=fy*fy*(3-2*fy); fx=fx*fx*(3-2*fx)
    return (g[y0][:,x0]*(1-fy)*(1-fx)+g[y0+1][:,x0]*fy*(1-fx)+g[y0][:,x0+1]*(1-fy)*fx+g[y0+1][:,x0+1]*fy*fx)-0.5
# How far outside a map the wide view can show
MARGIN_X,MARGIN_Y=46,26
def build(cfg,P,override=None):
    xs=[];ys=[]
    for k,(x,y) in P.items(): l=layout(MAPS[k]['layout']); xs+=[x,x+l['width']]; ys+=[y,y+l['height']]
    x0,y0,x1,y1=min(xs)-MARGIN_X,min(ys)-MARGIN_Y,max(xs)+MARGIN_X,max(ys)+MARGIN_Y
    x0-=x0%2; y0-=y0%2; w,h=x1-x0,y1-y0
    C=np.zeros((h,w),np.uint8); own=np.zeros((h,w),bool); edge=np.zeros((h,w),bool); D=np.zeros((h,w,1),np.uint8)
    for k,(x,y) in reversed(list(P.items())):
        l=layout(MAPS[k]['layout']); a,b=y-y0,x-x0; hh,ww=l['height'],l['width']
        c=classes(cfg,l,k); C[a:a+hh,b:b+ww]=c; own[a:a+hh,b:b+ww]=True
    seed=C.copy(); far=np.zeros((h,w),bool)
    for k,(x,y) in P.items():
        if k[4:] in cfg.get('sea',()):
            l=layout(MAPS[k]['layout']); sub=seed[y-y0:y-y0+l['height'],x-x0:x-x0+l['width']]; sub[(sub==M)|(sub==0)|(sub==S)]=W
            if k[4:] in ('PACIFIDLOG_TOWN','EVER_GRANDE_CITY'): # their cliffs go on to the north
                top=C[y-y0,x-x0:x-x0+l['width']]; far[y-y0,x-x0:x-x0+l['width']]=top==M; seed[y-y0,x-x0:x-x0+l['width']][top==M]=M
    CC=C; C=seed
    edge=own&~binary_erosion(own,border_value=0,structure=np.ones((3,3)))
    # distance to the nearest edge cell of each class, bent by noise
    rng=np.random.default_rng(7); K=[c for c in range(1,8) if (edge&(C==c)).any()]; best=np.full((h,w),1e9); cc=np.zeros((h,w),np.uint8)
    dv=distance_transform_edt(~own)
    for c in K:
        d=distance_transform_edt(~(edge&(C==c)&~far))
        if c==M and far.any(): d=np.minimum(d,distance_transform_edt(~far)+np.maximum(dv-7,0)*9)
        d=d+np.minimum(dv,12)/12*(noise(h,w,14,rng)*14+noise(h,w,6,rng)*5)*(dv>3)
        if c==Pm: d=d+np.maximum(dv-12,0)*9
        s=d<best; best[s]=d[s]; cc[s]=c
    # work in blocks of 2x2, the size of a tree: rows start at odd y
    C=CC; G=np.where(own,C,cc)
    def blocks(G):
        o=G.copy()
        for by in range(-1,h,2):
            for bx in range(0,w,2):
                ya,yb=max(by,0),min(by+2,h); sub=[(y,x) for y in range(ya,yb) for x in range(bx,min(bx+2,w)) if not own[y,x]]
                if not sub: continue
                v=[G[y,x] for y,x in sub]; c=max(set(v),key=v.count)
                for y,x in sub: o[y,x]=c
        return o
    # smooth away slivers
    for _ in range(4):
        cnt=np.stack([uniform_filter((G==c).astype(float),7) for c in range(8)]); cnt[0]=0
        md=cnt.argmax(0); s=~own&(dv>2); G[s]=md[s]
    if override: override(G,own,x0,y0)
    G=blocks(G)
    return G,own,x0,y0
def tile(cfg,G,own):
    h,w=G.shape; O=np.zeros((h,w),np.uint16)
    def at(y,x): return int(G[y,x]) if 0<=y<h and 0<=x<w else 0
    def dif(y,x,c): v=at(y,x); return v not in(0,c)
    trunk=np.zeros((h,w),bool)
    for y in range(1,h):
        for x in range(w):
            if not own[y,x] and y%2==1 and G[y,x]!=T and at(y-1,x)==T: trunk[y,x]=True
    for y in range(h):
        for x in range(w):
            if own[y,x]: continue
            c=int(G[y,x]); p=x%2+(y%2)*2; f=cfg['fill'].get(c)
            if trunk[y,x]:
                t=cfg['T']; O[y,x]=t['bl'] if x%2==0 and not trunk[y,max(x-1,0)] and at(y,x-1)!=T else t['br'] if x%2 and not (x+1<w and trunk[y,x+1]) and at(y,x+1)!=T else t['bot'][x%2]; continue
            land=lambda yy,xx: 0<=yy<h and 0<=xx<w and (trunk[yy,xx] or dif(yy,xx,W))
            if c==W:
                t=cfg['W']; n,l_,r=land(y-1,x),land(y,x-1),land(y,x+1)
                O[y,x]=t['nw'] if n and l_ else t['ne'] if n and r else t['n'] if n else t['w'] if l_ else t['e'] if r else t['cnw'] if land(y-1,x-1) else t['cne'] if land(y-1,x+1) else f[p]
            elif c==T:
                t=cfg['T']; n=at(y-1,x)
                if y%2 and n not in(0,T): O[y,x]=(t['topw'] if n==W else t['topm'] if n==M else t['top'])[x%2]
                elif x%2==0 and dif(y,x-1,T): O[y,x]=t['l'][y%2]
                elif x%2 and dif(y,x+1,T): O[y,x]=t['r'][y%2]
                elif y%2==0 and at(y-2,x)==W: O[y,x]=t['topw2'][x%2]
                else: O[y,x]=f[p]
            elif c==M:
                t=cfg['M']; n=dif(y-1,x,M) or trunk[y-1,x]; s=dif(y+1,x,M) and at(y+1,x)!=T or (y+1<h and trunk[y+1,x]); l_=dif(y,x-1,M); r=dif(y,x+1,M)
                O[y,x]=t['nw'] if n and l_ else t['ne'] if n and r else t['n'] if n else t['sw'] if s and l_ else t['se'] if s and r else t['s'] if s else t['w'] if l_ else t['e'] if r else 113
            elif c==S:
                t=cfg['S']; n=at(y-1,x); O[y,x]=t['nw_'] if n==W else t['s'] if dif(y+1,x,S) else t['n'] if n not in(0,S) else 199
            elif c==A: O[y,x]=[619,620,627,628][p]|(1<<10)
            elif c==R_: O[y,x]=625|(2<<10)
            elif c==Pm: O[y,x]=579|(3<<10)
    return O
def draw(cfg,P,O,own,x0,y0,box=None,lay=None):
    h,w=O.shape; img=np.zeros((h*16,w*16,3),np.uint8); base=layout(MAPS[cfg['roots'][0]]['layout'])
    src=[base]+[layout(MAPS[m]['layout']) for m in ('MAP_FALLARBOR_TOWN','MAP_LAVARIDGE_TOWN','MAP_DEWFORD_TOWN')]
    for y in range(h):
        for x in range(w):
            if not own[y,x]: v=int(O[y,x]); img[y*16:y*16+16,x*16:x*16+16]=meta(src[v>>10],v&1023)
    for k,(x,y) in reversed(list(P.items())):
        l=layout(MAPS[k]['layout'])
        for (b,a),v in np.ndenumerate(l['m']): yy,xx=(y-y0+b)*16,(x-x0+a)*16; img[yy:yy+16,xx:xx+16]=meta(l,int(v))
    return Image.fromarray(img)
def cerulean(G,own,x0,y0):
    # west of Cerulean: the mountain, and trees from where the road leaves
    v=~own
    for y in range(-4,34):
        for x in range(-16,0):
            i=y-y0,x-x0
            if v[i]: G[i]=T if y>=19+(x<-6)*2 else M
KANTO['fix']={'MAP_CERULEAN_CITY':cerulean}
def cliffs(G,own,x0,y0):
    # the cliffs at the north edge of two sea maps go on behind them
    P=place('MAP_LITTLEROOT_TOWN')
    for k,rows in (('MAP_EVER_GRANDE_CITY',30),('MAP_PACIFIDLOG_TOWN',12)):
        x,y=P[k]; a=x-x0; b=a+layout(MAPS[k]['layout'])['width']-1; y-=y0
        while own[y,a-1] and G[y,a-1]==M: a-=1
        while own[y,b+1] and G[y,b+1]==M: b+=1
        for r in range(1,rows+1):
            cut=max(0,r-rows+6)**2//2
            for i in range(a+cut,b-cut+1):
                if not own[y-r,i]: G[y-r,i]=M
HOENN['fix']={'MAP_LITTLEROOT_TOWN':cliffs}
SOURCES=['MAP_FALLARBOR_TOWN','MAP_LAVARIDGE_TOWN','MAP_DEWFORD_TOWN']
def main():
    pics=sys.argv[2] if sys.argv[1:2]==['--pictures'] else None
    regions=[]; out=[]
    for cfg in (HOENN,KANTO):
        for r in cfg['roots']:
            P=place(r); G,own,x0,y0=build(cfg,P,override=cfg['fix'].get(r)); O=tile(cfg,G,own)
            if pics: draw(cfg,P,O,own,x0,y0).save('%s/%s.png'%(pics,r[4:].lower()))
            near=maximum_filter(own.astype(np.uint8),size=(MARGIN_Y*2+1,MARGIN_X*2+1))>0
            O[own|~near]=0
            regions.append((r,cfg,P,O,x0,y0))
    for r,cfg,P,O,x0,y0 in regions:
        n=r[4:].title().replace('_',''); ids=np.unique(O); ids=np.concatenate([[0],ids[ids>0]]); assert len(ids)<=256
        np.searchsorted(ids,O).astype(np.uint8).tofile(R+'graphics/scenery/%s.bin'%r[4:].lower())
        out.append('static const u8 sScenery%s[] = INCBIN_U8("graphics/scenery/%s.bin");\n'%(n,r[4:].lower()))
        out.append('static const u16 sSceneryMetatiles%s[] =\n{\n    %s\n};\n'%(n,'\n    '.join(' '.join('0x%04X,'%v for v in ids[i:i+12]) for i in range(0,len(ids),12))))
        out.append('static const struct SceneryMap sSceneryMaps%s[] =\n{\n%s};\n'%(n,''.join('    {MAP_GROUP(%s), MAP_NUM(%s), %d, %d},\n'%(k,k,x-x0,y-y0) for k,(x,y) in P.items())))
    out.append('static const struct SceneryRegion sSceneryRegions[] =\n{\n')
    for r,cfg,P,O,x0,y0 in regions:
        n=r[4:].title().replace('_',''); src=[r]+(SOURCES if cfg is HOENN else [])
        out.append('    {\n        .width = %d,\n        .height = %d,\n        .numMaps = ARRAY_COUNT(sSceneryMaps%s),\n        .maps = sSceneryMaps%s,\n        .cells = sScenery%s,\n        .metatiles = sSceneryMetatiles%s,\n        .sources = {%s},\n    },\n'%(O.shape[1],O.shape[0],n,n,n,n,', '.join(MAPS[k]['layout'] for k in src)))
    out.append('};\n')
    open(R+'src/data/scenery.h','w').write('// Made by tools/scenery/make_scenery.py. Do not edit.\n\n'+'\n'.join(out).replace('{\n\n','{\n').replace('},\n\n','},\n'))
if __name__=='__main__': main()
