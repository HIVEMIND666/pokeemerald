#!/usr/bin/env python3
"""Draws the PokéNav's little maps of Kanto's cities from the cities themselves.

    python3 tools/scenery/city_maps.py

Writes graphics/pokenav/region_map/city_maps/*.bin, 10x10 squares of zoom_tiles.png.
"""
from make_scenery import *

CITIES=['VermilionCity','CeruleanCity','PewterCity']
PLAIN,CENTER,GYM,MART,HOUSE,TREES,WATER,MOUNTAIN=1,2,3,5,6,7,24,26
def main():
    for city in CITIES:
        m=next(m for m in MAPS.values() if m['name']==city); l=layout(m['layout']); c=classes(KANTO,l,None); h,w=c.shape
        grid=np.full((10,10),PLAIN,'<u2')
        for y in range(10):
            for x in range(10):
                part=c[y*h//10:(y+1)*h//10,x*w//10:(x+1)*w//10]
                for kind,tile in ((T,TREES),(W,WATER),(M,MOUNTAIN)):
                    if (part==kind).mean()>=0.5: grid[y,x]=tile
        for warp in m['warp_events']:
            to=warp['dest_map']; tile=CENTER if 'CENTER' in to else MART if 'MART' in to else GYM if 'GYM' in to else HOUSE
            if 'CENTER' in to and not 'POKEMON_CENTER' in to: tile=HOUSE
            y,x=max(0,warp['y']-1)*10//h,warp['x']*10//w
            if grid[y,x] in (PLAIN,TREES,WATER,MOUNTAIN,HOUSE): grid[y,x]=tile
        (grid|3<<12).tofile(R+'graphics/pokenav/region_map/city_maps/%s_0.bin'%re.sub('City$','',city).lower())
        print(city); print(grid)
if __name__=='__main__': main()
