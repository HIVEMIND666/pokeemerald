"""Reads the maps and tilesets in data/ and renders metatiles."""
import json,re,os
import numpy as np
from PIL import Image
R=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'))+'/'
LAY={l['id']:l for l in json.load(open(R+'data/layouts/layouts.json'))['layouts'] if l.get('id')}
txt=''.join(open(R+'src/data/tilesets/'+f).read() for f in os.listdir(R+'src/data/tilesets'))
PATH={}
for m in re.finditer(r'gMetatiles_(\w+)\[\] = INCBIN_U16\("([^"]+)/metatiles.bin"',txt): PATH['gTileset_'+m[1]]=m[2]
_ts={}
def ts(name):
    if name not in _ts:
        p=R+PATH.get(name,'')
        im=np.array(Image.open(p+'/tiles.png')); im=im if im.ndim==2 else im[...,0]
        if im.max()>15: im=im//17
        h,w=im.shape; t=im.reshape(h//8,8,w//8,8).swapaxes(1,2).reshape(-1,8,8)
        pal=np.zeros((16,16,3),np.uint8)
        for i in range(16):
            f=p+'/palettes/%02d.pal'%i
            if os.path.exists(f):
                L=open(f).read().split('\n')[3:19]; pal[i]=[list(map(int,x.split()[:3])) for x in L if x.strip()]
        _ts[name]=(t,pal,np.fromfile(p+'/metatiles.bin','<u2').reshape(-1,8))
    return _ts[name]
_mt={}
def meta(l,i):
    k=(l['primary_tileset'],l['secondary_tileset'],i)
    if k in _mt: return _mt[k]
    tp,pp,mp=ts(k[0]); t2,p2,m2=ts(k[1])
    o=np.zeros((16,16,3),np.uint8); o[:]=(pp[0][0])
    M=mp if i<512 else m2; j=i if i<512 else i-512
    if j<len(M):
        for a,e in enumerate(M[j]):
            e=int(e); n=e&1023; T=tp if n<512 else t2; n2=n if n<512 else n-512
            if n2>=len(T): continue
            q=T[n2]; 
            if e&0x400: q=q[:,::-1]
            if e&0x800: q=q[::-1]
            pl=(pp if (e>>12)<6 else p2)[e>>12]; y=(a%4)//2*8; x=a%2*8; s=q>0; o[y:y+8,x:x+8][s]=pl[q][s]
    _mt[k]=o; return o
MAPS={}
for d in os.listdir(R+'data/maps'):
    f=R+'data/maps/'+d+'/map.json'
    if os.path.exists(f): j=json.load(open(f)); MAPS[j['id']]=j
_l={}
def layout(id):
    if id not in _l:
        l=dict(LAY[id]); l['m']=np.fromfile(R+l['blockdata_filepath'],'<u2')[:l['width']*l['height']].reshape(l['height'],l['width'])&1023; l['b']=np.fromfile(R+l['border_filepath'],'<u2')&1023; _l[id]=l
    return _l[id]
def place(root):
    P={root:(0,0)}; q=[root]
    while q:
        a=q.pop(0); la=layout(MAPS[a]['layout']); x,y=P[a]
        for c in MAPS[a].get('connections') or []:
            b=c['map']; d=c['direction']; o=int(c['offset'])
            if d not in('up','down','left','right') : continue
            lb=layout(MAPS[b]['layout'])
            p={'up':(x+o,y-lb['height']),'down':(x+o,y+la['height']),'left':(x-lb['width'],y+o),'right':(x+la['width'],y+o)}[d]
            if b in P:
                continue
            P[b]=p; q.append(b)
    return P
