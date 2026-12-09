import asyncio,base64,io,json,os
HERE=os.path.dirname(os.path.abspath(__file__))+'/art'
from playwright.async_api import async_playwright
from PIL import Image
JS=r"""
async ()=>{const X=window.X,out={},hk={};const cv=X.cv,c=X.c,R=X.R,H=104;
const grab=()=>cv.toDataURL('image/png');
const sky=['#5aa5cf','#8cc5dc','#d3e8dc'];
const P=2*Math.PI/512,rid=(n,base,amp,col,ph,hi)=>{for(let x=0;x<512;x++){const u=x*P*n+ph,y=Math.round(base-amp*(.5+.28*Math.sin(u)+.16*Math.sin(u*2+1)+.06*Math.sin(u*7+2)));R(x,y,1,104-y,col);if(hi)R(x,y,1,1+(x*7%3),hi)}};
const far=(snow)=>{cv.width=512;cv.height=104;X.setW(512);c.clearRect(0,0,512,104);
 for(let y=0;y<104;y++)R(0,y,512,1,y<22?sky[0]:y<26?(y%2?sky[0]:sky[1]):y<44?sky[1]:y<48?(y%2?sky[1]:sky[2]):sky[2]);
 for(const[x,y,w]of[[30,14,40],[170,26,30],[300,12,44],[420,22,28]])for(const o of[-512,0,512])X.blob(x+o,y,w,'#f3f7f2');
 rid(2,66,30,'#86aebb',0);rid(3,74,26,'#5f92a0',1.3,snow?'#e6eef0':0);rid(4,82,20,snow?'#d3dfe2':'#6c6552',2.1);
 for(let i=0;i<39;i++){const x=Math.round(i*512/39+X.hash(i)*6);if(X.hash(i+.5)>.25&&X.hash(i+.2)>.6)for(const o of[-512,0,512])X.spruce(x+o,89,16+X.hash(i)*12,'#2f5f4b',snow)}
 return grab()};
out.far=far(0);out.fars=far(1);
const LEAF={spring:['#9dbf5a','#86ab4a','#b7cf74'],green:['#3f7d3a','#4f9146','#35692f'],fall:['#d9822b','#c24d25','#e3b23c']};
const near=(v)=>{cv.width=512;cv.height=104;X.setW(512);c.clearRect(0,0,512,104);const gy=90,k={leaf:LEAF[v]||(v==='con'?LEAF.green:undefined),snow:v==='snow'},con=v==='con',bald=v==='bald';
 const ground=v==='snow'?'#dfe8ea':bald?'#a3a050':k.leaf||con?'#5c7f3c':'#8a7446',trail=v==='snow'?'#c3d0d4':'#9b7a52';
 if(k.leaf&&!bald)for(let i=0;i<40;i++){const x=Math.round(i*512/40+X.hash(i+70)*6);if(X.hash(i+71)>.45)for(const o of[-512,0,512])R(x+o-3,gy-14-X.hash(i)*6,9,9,k.leaf[i&1])}
 if(!bald)for(let i=0;i<11;i++){const n=i+3,x=Math.round(i*512/11+X.hash(n+9)*16);if(X.hash(n+3)>.25)for(const o of[-512,0,512]){if(con?X.hash(n)>.3:X.hash(n)>.62)X.spruce(x+o,gy+2,34+X.hash(n)*18,'#23503c',k.snow);else X.oak(x+o,gy+2,42+X.hash(n)*16,k,n,X.hash(n+8)>.4)}}
 else for(let i=0;i<4;i++){const x=Math.round(i*128+X.hash(i+90)*40);for(const o of[-512,0,512]){R(x+o,gy-6,14,7,'#8d9290');R(x+o+2,gy-8,9,3,'#a3a8a6');R(x+o,gy-1,14,2,'#666c6c')}}
 if(bald)for(let i=0;i<3;i++){const x=Math.round(i*170+60);for(const o of[-512,0,512])X.oak(x+o,gy+2,30,{leaf:LEAF.green},i+40,0)}
 R(0,gy,512,14,ground);R(0,gy+3,512,7,trail);for(let i=0;i<57;i++){const x=Math.round(i*512/57);R(x+X.hash(i)*6,gy+4+X.hash(i+2)*5,2+X.hash(i+1)*3,1,v==='snow'?'#a9b9be':'#7c5f3e');if(X.hash(i+4)>.6)R(x,gy+11,4,2,v==='snow'?'#b4c2c6':'#6d7a3a')}
 for(let i=0;i<8;i++){const x=Math.round(i*64+X.hash(i+40)*30);if(X.hash(i+41)>.5){R(x,gy-1,7,5,'#8d9290');R(x,gy+2,7,2,'#666c6c')}}
 return grab()};
for(const v of['bare','spring','green','fall','con','bald','snow'])out['near_'+v]=near(v);
// hikers
const HKF=(look)=>{const L=[];for(let f=0;f<4;f++){cv.width=32;cv.height=32;c.clearRect(0,0,32,32);X.hiker(15,31,f,1,{look,c});L.push(cv.toDataURL('image/png'))}return L};
const LK=X.LOOK;
for(const[k,l]of Object.entries({m:{...LK.m,beard:0,poles:1,tag:0},mt:{...LK.m,beard:0,poles:1},w:{...LK.w,poles:1,tag:0},wt:{...LK.w,poles:1},x:{...LK.x,poles:1,tag:0},xt:{...LK.x,poles:1},stranger:LK.stranger,one:LK['Number One'],crumb:LK.Breadcrumb,Biscuit:LK.Biscuit,WrongWay:LK['Wrong Way'],Moth:LK.Moth,Pickle:LK.Pickle,HalfMile:LK['Half Mile'],Dozer:LK.Dozer}))out['h_'+k]=HKF(l);
// stills: 256 wide, the player is left out and its spot recorded
const st=(name,fn)=>{cv.width=256;cv.height=104;X.setW(256);c.clearRect(0,0,256,104);window.HK=[];window.NOHK=1;fn();window.NOHK=0;out['s_'+name]=grab();hk[name]=window.HK.slice()};
const base={v:1,name:'x',look:'m',y:2027,age:30,dir:'N',day:150,start:80,pos:100,target:2197.9,sign:1,money:1000,g:{shelter:'mid',shoes:'run',pad:'air',bag:'d20',pack:'mid',cloth:'std',stove:'can',water:'filter',power:'p10',bear:'sack'},x:['poles'],food:5,fuel:10,phone:100,bank:100,health:90,energy:90,morale:80,body:90,legs:50,shoe:300,pace:'easy',ration:'norm',screen:'norm',sleep:'tent',cond:[],snow:0,log:[],ills:[],skip:[],walked:100,zeros:0,hikeDays:20,magic:0,nights:{shelter:0,tent:0,town:0},seen:{},mid:false,ml:0,phase:'trail',pending:null,town:null,over:null,warn:{},friends:0,best:0,wx:{k:'fair',hi:70,lo:50}};
const scene=(over)=>{X.setS({...base,...over});X.setShow(over.pos||100);X.setWalk(false);X.setScroll(0);X.draw(1000)};
st('camp_tent',()=>scene({sleep:'tent'}));st('camp_shelter',()=>scene({sleep:'shelter'}));
st('town',()=>scene({phase:'town',town:2,pos:109.4}));st('town_n',()=>scene({phase:'town',town:40,pos:1508,day:200}));
st('woods',()=>scene({phase:'town',town:57,pos:625.8,day:160}));
st('summit',()=>scene({over:'done',pos:2197.9,day:240}));st('springer',()=>scene({over:'done',pos:0,dir:'S',sign:-1,day:240}));
st('memorial',()=>{X.memorial(0)});
const kof=m=>({leaf:m<300?LEAF.spring:m>1900?null:LEAF.green,con:m>1780,snow:false});
const LM=[28.5,99.8,166,200,255,380,500,702,713,840,1050,1099,1262.5,1407,1593,1800,1823,1930,2017,2120];
X.setS({...base});
for(let i=0;i<20;i++){const k=kof(LM[i]);st('v'+i,()=>X.VISTA[i](128,k,k.leaf||k.con?'#5c7f3c':'#8a7446',0))}
for(const[n,m]of[['crumbM',691.5],['n1line',1068],['wash',1863],['notch',1925]]){const k=kof(m);X.setS({...base,pos:m,met:1});st(n,()=>X.VISTA[n](128,k,'#5c7f3c',0))}
return {out,hk}}
"""
async def main():
  async with async_playwright() as p:
    b=await p.chromium.launch(); g=await b.new_page(); e=[]; g.on('pageerror',lambda x:e.append(str(x)))
    await g.goto('file://'+HERE+'/lab.html'); await g.wait_for_timeout(300)
    r=await g.evaluate(JS); print(e)
    o=r['out']
    def save(n,d): Image.open(io.BytesIO(base64.b64decode(d.split(',')[1]))).save(f'{HERE}/{n}.png')
    for k,v in o.items():
      if isinstance(v,list): [save(f'{k}{i}',d) for i,d in enumerate(v)]
      else: save(k,v)
    json.dump(r['hk'],open(HERE+'/hk.json','w'))
    print(r['hk'])
    await b.close()
asyncio.run(main())
