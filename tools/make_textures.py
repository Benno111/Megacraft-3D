"""Original 16x16 pixel materials. No third-party artwork; deterministic PNG atlas."""
import pathlib, random, struct, zlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
# Each entry has a name, RGB base and style; 16 families x 8 variants.
groups = [
 ("Earth", ["Moss turf","Loam","Grey shale","Dune sand","Blue water","Amber bark","Fern canopy","Basalt"], [(83,139,92),(123,86,57),(119,130,140),(218,192,132),(46,127,171),(150,102,61),(53,123,78),(55,63,76)],["moss","grain","rock","sand","water","wood","leaf","rock"]),
 ("Stone", ["Limestone","Slate","Granite","Pumice","Chalk","Red sandstone","Obsidian","Marble"], [(177,175,149),(85,103,116),(151,127,122),(157,146,132),(225,222,199),(180,105,73),(48,42,63),(219,214,220)],["rock"]*8),
 ("Metal", ["Copper","Tin","Iron","Brass","Bronze","Nickel","Silver","Gold"], [(183,108,76),(157,176,178),(124,136,146),(193,164,76),(137,95,57),(148,157,129),(197,205,216),(218,169,53)],["metal"]*8),
 ("Ore", ["Copper vein","Tin vein","Iron vein","Amber vein","Jade vein","Blue vein","Quartz vein","Crimson vein"], [(206,117,78),(180,192,203),(174,123,103),(224,170,57),(79,193,142),(73,136,222),(229,220,224),(201,72,109)],["ore"]*8),
 ("Timber", ["Ash boards","Cedar boards","Walnut boards","Pine boards","Birch boards","Rosewood boards","Teak boards","Driftwood boards"], [(185,166,137),(166,106,82),(102,71,59),(201,166,104),(218,203,160),(142,76,81),(159,116,75),(137,143,128)],["boards"]*8),
 ("Foliage", ["Olive leaves","Mint leaves","Autumn leaves","Violet leaves","Silver leaves","Coral leaves","Dark ferns","Lime leaves"], [(105,130,66),(79,178,132),(190,116,45),(136,97,170),(146,171,161),(187,93,105),(34,80,54),(134,183,65)],["leaf"]*8),
 ("Masonry", ["Cream brick","Rust brick","Charcoal brick","Cobalt brick","Jade brick","Plum brick","Ochre brick","Snow brick"], [(193,169,138),(174,87,64),(70,75,84),(87,124,170),(81,135,118),(132,89,126),(185,145,73),(219,223,218)],["brick"]*8),
 ("Ceramic", ["Cream tile","Sage tile","Ocean tile","Sunset tile","Ink tile","Orchid tile","Lemon tile","Cloud tile"], [(228,212,176),(131,171,143),(58,140,188),(219,115,91),(48,61,83),(191,119,189),(222,200,76),(215,226,240)],["tile"]*8),
 ("Crystal", ["Amethyst prism","Jade prism","Topaz prism","Azure prism","Ruby prism","Pearl prism","Rose prism","Smoke prism"], [(137,87,208),(81,190,126),(229,183,68),(69,167,220),(192,61,97),(218,227,234),(229,127,178),(101,109,144)],["crystal"]*8),
 ("Fabric", ["Scarlet weave","Indigo weave","Moss weave","Cream weave","Peach weave","Teal weave","Lavender weave","Graphite weave"], [(179,65,79),(66,86,154),(84,123,78),(215,201,170),(225,151,117),(56,153,154),(163,140,205),(69,74,85)],["weave"]*8),
 ("Polished", ["Ivory polish","Onyx polish","Aquamarine polish","Garnet polish","Ochre polish","Lilac polish","Olive polish","Steel polish"], [(224,218,191),(43,46,61),(83,186,184),(155,62,81),(188,129,53),(161,133,190),(111,137,78),(138,154,168)],["polish"]*8),
 ("Glass", ["Sky glass","Lime glass","Amber glass","Pink glass","Ink glass","Mint glass","Frost glass","Violet glass"], [(100,179,219),(153,196,86),(230,159,78),(221,141,177),(75,88,133),(111,204,182),(203,227,232),(153,126,207)],["glass"]*8),
 ("Sand", ["Shell sand","Black sand","Orange sand","Pale gravel","River gravel","Ivory dust","Copper dust","Glacial gravel"], [(230,215,173),(64,67,76),(211,130,76),(177,176,163),(105,126,133),(220,210,195),(169,101,68),(156,180,185)],["sand"]*8),
 ("Panels", ["Copper plate","Steel plate","Blue panel","White panel","Carbon panel","Orange panel","Green panel","Violet panel"], [(176,110,78),(126,140,149),(67,106,171),(219,218,211),(52,58,66),(203,125,62),(77,145,103),(133,91,157)],["panel"]*8),
 ("Carved", ["River carving","Sun carving","Reed carving","Star carving","Moon carving","Leaf carving","Wave carving","Maze carving"], [(95,141,151),(207,157,70),(100,150,99),(113,108,176),(170,177,192),(133,172,102),(66,135,175),(177,132,100)],["carved"]*8),
 ("Luminous", ["Dawn lamp","Sea lamp","Lime lamp","Ember lamp","Snow lamp","Orchid lamp","Rose lamp","Night lamp"], [(232,170,88),(80,197,225),(156,218,88),(227,107,64),(232,238,216),(186,128,229),(228,133,171),(107,130,226)],["lamp"]*8),
]
materials = [(n,c,s) for _,names,colors,styles in groups for n,c,s in zip(names,colors,styles)]
assert len(materials)==128
def pixels(i,c,s):
    rnd=random.Random(93879+i*997)
    for y in range(16):
        for x in range(16):
            n=rnd.randint(-13,13)
            if s=="rock": n+=((x*5+y*3+i)%11-5)*2
            elif s=="grain": n+=rnd.choice([-16,0,0,0,8])
            elif s=="moss": n+=18 if (x+y*3)%7<2 else -3
            elif s=="sand": n+=4 if (x+y)%3==0 else 0
            elif s=="wood": n+=(x%5-2)*9
            elif s=="boards": n+=-35 if y%5==0 or (x+(y//5)*7)%16==0 else (x%5)*3
            elif s=="leaf": n+=24 if (x//2+y//3)%3==0 else -12
            elif s=="brick": n+=-45 if y%5==0 or (x+4*(y//5))%8==0 else 4
            elif s=="tile": n+=-38 if x%8==0 or y%8==0 else 10 if x%8==1 or y%8==1 else 0
            elif s=="ore":
                if (x*7+y*11+i)%13>3: c0=(103,109,119)
                else: c0=c
                yield tuple(max(0,min(255,v+n)) for v in c0)+(255,);continue
            elif s=="metal": n+=16-y*2+(12 if x%4==0 else 0)
            elif s=="crystal": n+=35 if (x+y)%7<2 else -25 if (x-y)%7<2 else 4
            elif s=="weave": n+=10 if (x+y)%2==0 else -10
            elif s=="polish": n+=22-(x+y)
            elif s=="glass": n+=40 if x in (0,15) or y in (0,15) or (x-y)%10==0 else -4
            elif s=="panel": n+=-45 if x in (0,15) or y in (0,15) else 26 if x in (2,13) and y in (2,13) else 0
            elif s=="carved": n+=32 if (x*x+y*y+i)%13<3 else -22 if (x+y)%7==0 else 0
            elif s=="lamp": n+=35 if 3<x<12 and 3<y<12 else -44
            elif s=="water": n+=18 if (y+(x//4))%6==0 else -8
            yield tuple(max(0,min(255,v+n)) for v in c)+(184 if s=="water" else 255,)
def png(path,w,h,data):
    def chunk(t,b):return struct.pack(">I",len(b))+t+b+struct.pack(">I",zlib.crc32(t+b)&0xffffffff)
    rows=b"".join(b"\0"+data[i*w*4:(i+1)*w*4] for i in range(h))
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(rows,9))+chunk(b"IEND",b""))
def main():
    import sys
    atlas=bytearray(256*128*4)
    for i,(name,c,s) in enumerate(materials):
        tile=bytes(v for p in pixels(i,c,s) for v in p)
        for y in range(16):
            pos=((i//16*16+y)*256+i%16*16)*4
            atlas[pos:pos+64]=tile[y*64:(y+1)*64]
        if "--individual" in sys.argv:
            folder=ROOT/"assets"/"blocks";folder.mkdir(exist_ok=True)
            png(folder/f"{i+1:03d}.png",16,16,tile)
    png(ROOT/"assets"/"blocks.png",256,128,atlas)
    (ROOT/"src"/"blocks.c").write_text('#include "blocks.h"\nconst char *const blockNames[BLOCK_COUNT+1] = {\n    "Air",\n'+''.join(f'    "{n}",\n' for n,_,_ in materials)+'};\n')
if __name__=="__main__":main()
