"""Builds tools/art/lab.html and tools/game.json from the web game.

Usage: python3 tools/make_lab.py path/to/fourteen-states/index.html
The web game is one HTML file with two scripts: the engine (rules and trail data) and the
interface (drawing code). The lab is the same page with its drawing helpers exposed, so
tools/render.py can draw every scene, hiker and landmark at Super NES size.
"""
import sys,os,re,json,subprocess
src=open(sys.argv[1],encoding='utf-8').read()
here=os.path.dirname(os.path.abspath(__file__));os.makedirs(here+'/art',exist_ok=True)
scripts=re.findall(r'<script>(.*?)</script>',src,re.S)
engine=next(s for s in scripts if 'const E=(()=>' in s)
lab=src
for a,b in[("let lastT=0,lastD=0;","window.X={c,cv,R,hash,ridge,spruce,oak,hiker,LOOK,blob,disc,heaven,VISTA,txt,clouds,blue,poly,who,memorial,woods,setW:v=>{W=v},setS:v=>{s=v},draw,setScroll:v=>{scroll=v},setShow:v=>{showPos=v},setWalk:v=>{walking=v}};let lastT=0,lastD=0;"),
 ("function hiker(x,y,f,d,o={}){","function hiker(x,y,f,d,o={}){if(window.NOHK&&(!o.look||o.look.you)){window.HK.push([x,y,d]);return}")]:
    assert lab.count(a)==1,a;lab=lab.replace(a,b)
open(here+'/art/lab.html','w',encoding='utf-8').write(lab)
open(here+'/engine.js','w',encoding='utf-8').write(engine)
subprocess.run(['node',here+'/export_game.js'],check=True)
print('wrote tools/art/lab.html and tools/game.json')
