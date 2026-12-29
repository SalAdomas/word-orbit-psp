"""Generate English UI type, Word Orbit artwork and dictionaries for PSP."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from math import sin,cos,pi

out=Path('generated')
out.mkdir(exist_ok=True)
def font(size,weight):
    f=ImageFont.truetype('assets/Inter.ttf',size)
    f.set_variation_by_axes([min(32,max(size,14)),weight])
    return f

# Render the small planet mark at 6x for a smooth diagonal ring.
def mark(size):
    z=size*6
    image=Image.new('RGB',(z,z),'white')
    d=ImageDraw.Draw(image)
    def pt(t):
        a,b=.486*cos(t),.127*sin(t)
        return (round((.50+.882*a+.471*b)*z),round((.50-.471*a+.882*b)*z))
    orbit=[pt(i*pi/90) for i in range(181)]
    d.line(orbit,fill='#19212a',width=round(.061*z))
    d.ellipse((z*.17,z*.17,z*.83,z*.83),'#48a769')
    d.line(orbit[11:80],fill='white',width=round(.145*z))
    d.line(orbit[:91],fill='#19212a',width=round(.066*z))
    d.ellipse((z*.70,z*.017,z*.83,z*.147),'#e7ac2a')
    return image.resize((size,size),Image.Resampling.LANCZOS)
def star(size):
    z=size*8
    image=Image.new('RGB',(z,z),'white')
    d=ImageDraw.Draw(image)
    pts=[]
    for i in range(10):
        r=(.49 if i%2==0 else .265)*z
        pts.append((.50*z+r*sin(i*pi/5),.54*z-r*cos(i*pi/5)))
    d.polygon(pts,fill='#e8a612')
    return image.resize((size,size),Image.Resampling.LANCZOS)
for name,w,h in [('ICON0',144,80),('PIC1',480,272)]:
    icon=name=='ICON0'
    im=Image.new('RGB',(w,h),'white')
    x=72 if icon else 340
    sz=44 if icon else 112
    im.paste(mark(sz),(x-sz//2,5 if icon else 42))
    d=ImageDraw.Draw(im)
    d.text((x,61 if icon else 183),'WORD ORBIT',font=font(17 if icon else 32,880),anchor='mm',fill='#191e24')
    im.save(out/(name+'.PNG'))
with (out/'data.h').open('w') as o:
    def write(line): print(line,file=o)
    def array(name,items,kind='unsigned char',cols=24):
        write(f'static const {kind} {name}[]={{')
        for i in range(0,len(items),cols):
            write(','.join(map(str,items[i:i+cols]))+',')
        write('};')
    words=[set(Path('assets/'+s+'.txt').read_text().split()) for s in ('answers','guesses')]
    words[1]|=words[0]
    for name,group in zip(('answers','guesses'),words):
        assert all(w.isascii() and w.isalpha() and w.isupper() and len(w)==5 for w in group)
        write('static const char '+name+'[][6]={')
        for w in sorted(group):write('"'+w+'",')
        write('};')
        print(name,len(group))
    from ladder import ladder
    four,starts,step,distance=ladder()
    write('static const char four[][5]={')
    for w in four: write('"'+w+'",')
    write('};')
    array('puzzles',starts,'unsigned short')
    array('nextStep',step,'unsigned short')
    array('minimum',distance)
    print('Poople',len(starts),'starts,',len(four),'words')
    for name,im in [('planet',mark(28)),('badge',star(18))]:
        array(name,[r+(g<<8)+(b<<16) for r,g,b in zip(*[iter(im.tobytes())]*3)],'unsigned int',12)
    chars=''.join(chr(i) for i in range(32,127))
    for no,(size,weight) in enumerate([(12,610),(14,650),(18,760),(20,800),(24,830)]):
        f=font(size,weight)
        meta=[];bitmap=[]
        for c in chars:
            im=Image.new('L',(40,40))
            ImageDraw.Draw(im).text((6,29),c,font=f,anchor='ls',fill=255)
            l,t,r,b=im.getbbox() or (6,29,6,29)
            meta.append('{%d,%d,%d,%d,%d,%d}'%(len(bitmap),l-6,t-29,r-l,b-t,round(f.getlength(c))))
            bitmap.extend(im.crop((l,t,r,b)).tobytes())
        array('glyph'+str(no),meta,'Glyph',6)
        array('mask'+str(no),bitmap)
    write('static const Font fonts[]={{glyph0,mask0},{glyph1,mask1},{glyph2,mask2},{glyph3,mask3},{glyph4,mask4}};')
