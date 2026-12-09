// Exports trail tables and gear presets from the web engine to tools/game.json.
const fs=require('fs'),path=require('path');const E=eval(fs.readFileSync(path.join(__dirname,'engine.js'),'utf8')+';E');
const T=E.TOWNS.slice().sort((a,b)=>a.m-b.m);
const out={towns:T.map(t=>[t.m,t.n,t.off,t.at,t.r,t.hostel,t.motel,t.gear,t.sp?1:0,t.i]),land:E.LAND.map(l=>[l.m,l.n,l.t]),elev:[],terr:[],temp:[],states:[],age:[]};
for(let m=0;m<=2200;m+=10)out.elev.push(Math.round(E.elev(Math.min(m,E.LEN))));
for(let m=0;m<=2200;m+=10){const t=E.terr(Math.min(m,E.LEN));out.terr.push([Math.round(t[1]*100),Math.round(t[2]*10)])}
for(let b=0;b<45;b++){const m=Math.min(b*50+25,E.LEN);const row=[];for(let w=0;w<53;w++){const d=w*7+3;row.push(Math.round(E.meanT(m,d,Math.min(E.elev(m),E.elev(m)*.8+300))))}out.temp.push(row)}
for(let a=18;a<=80;a++){const s=E.ageStats(a);out.age.push([s.money,Math.round(s.speed*100),Math.round(s.recover*100),Math.round(s.hurt*100),Math.round(s.grit*100)])}
for(let m=0;m<=2200;m+=10)out.states.push(E.state(Math.min(m,E.LEN-.1)));
out.presets=Object.fromEntries(Object.entries(E.PRESET).map(([k,p])=>{const s={g:p.g,x:p.x,food:5,fuel:12};return [k,{n:p.n,cost:E.gearCost(p.g,p.x),base:Math.round(E.baseW(s)*10),cap:E.GEAR.pack.o[p.g.pack].cap,bag:E.GEAR.bag.o[p.g.bag].t,cloth:E.GEAR.cloth.o[p.g.cloth].t,pad:E.GEAR.pad.o[p.g.pad].t,padc:E.GEAR.pad.o[p.g.pad].c,wet:Math.round(E.GEAR.shelter.o[p.g.shelter].wet*100),cozy:E.GEAR.shelter.o[p.g.shelter].cozy?1:0,cold:E.GEAR.shelter.o[p.g.shelter].cold||0,shelter:p.g.shelter,stove:p.g.stove,water:Math.round(E.GEAR.water.o[p.g.water].g*100),bear:Math.round(E.GEAR.bear.o[p.g.bear].k*100),shoes:p.g.shoes,life:E.GEAR.shoes.o[p.g.shoes].life,x:p.x}]}));
fs.writeFileSync(path.join(__dirname,'game.json'),JSON.stringify(out));
