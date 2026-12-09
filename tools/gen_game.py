# Builds rom/src/game.h: trail tables, strings and event bytecode for the Super NES game.
import json,textwrap,struct
G=json.load(open('tools/game.json'))
W=28;BODY=8
STR=[];SIDX={}
def S(s):
    if s not in SIDX: SIDX[s]=len(STR);STR.append(s)
    return SIDX[s]
def wrap(t):
    L=[]
    for para in t.split('\n'): L+=textwrap.wrap(para,W) if para else ['']
    return L
def body(t,n):
    L=wrap(t);P=[]
    while len(L)>BODY-n:
        k=min(BODY,len(L)-1);P.append(L[:k]);L=L[k:]
    P.append(L);return '\f'.join('\n'.join(p) for p in P)
def B(t,n=1): return S(body(t,n))
def LBL(t): assert len(t)<=26,t;return S(t)
# ---------------- events ----------------
OPS=dict(MO=1,EN=2,HP=3,BODY=4,FOOD=5,PAY=6,GAIN=7,ML=8,DAYS=9,COND=10,FSET=11,FCLR=12,END=13,ZEROS=14,CREW=15,PART=16,MET=17,VOW=18,CRUMB=19,VET=20,FOODPCT=21,NEXT=22,MLSET=24,FUEL=26,TAG=27,RIBS=28,WAIT=29,HEAL=30,PHONE=31)
CONDS=dict(DAY=1,POS=2,HD=3,FLAG=4,NFLAG=5,SLEEP=6,WX=7,MONEYLT=8,MOLT=9,FRIENDS=10,NOTAG=11,LEFTLT=12,DRIFT=13,FREEZE=14,CROWD=15,BEARK=16,SNOWGT=17)
CN=dict(blister=0,shin=1,ankle=2,knee=3,noro=4,giardia=5,lyme=6,cold=7,heat=8,flu=9)
WX=dict(fair=0,cloud=1,rain=2,storm=3,snow=4,hot=5)
END=dict(done=0,closed=1,calendar=2,health=3,morale=4,fall=5,river=6)
EVS=[];EVID={}
def doy(m,d): ML=[31,28,31,30,31,30,31,31,30,31,30,31];return sum(ML[:m-1])+d-1
def ev(id,t,x,ch,w=0,cond=(),magic=0,still=255):
    EVID[id]=len(EVS);EVS.append((id,t,x,ch,w,cond,magic,still))
# choice: (label, effectsA, textA) or (label, pct, effectsA, textA, effectsB, textB)
GAPS='a gravel forest road'
ev('magic1','Trail magic',"At a gravel forest road there's a blue cooler with \"THRU-HIKERS\" on the lid in marker. Cold soda. Oranges. One honey bun left.",[
 ('Take one, sign the book',[('MO',8),('BODY',2)],"You drink the soda standing up and don't say anything for a while."),
 ('Fill your pockets',[('FOOD',10),('MO',2)],"A day's worth of food. The hiker behind you opens the lid and looks inside for a long time.")],w=12,cond=[('CROWD',0,0)],magic=1)
ev('magic2','Trail magic',"You smell it before you see it. At a paved gap, a church group has a grill going under a canopy. \"You hungry?\" a man asks, which is funny.",[
 ('Sit down and stay a while',[('MO',12),('EN',8),('BODY',9),('ML',60)],"Three burgers, two hot dogs, a folding chair. You get fewer miles today and regret none of them."),
 ('Grab a burger and go',[('MO',6),('BODY',4)],"You eat it walking. It lasts about two hundred feet.")],w=9,cond=[('CROWD',0,0)],magic=1)
ev('magic3','A trail angel',"A woman in a pickup at a trailhead parking lot says her son hiked this trail. She has a spare room, a washing machine and a pot of chili.",[
 ('Say yes',[('MO',14),('EN',25),('HP',7),('BODY',8),('FOOD',10),('ML',50)],"Clean clothes, a full phone, and a bag of cookies for the road. She won't take any money."),
 ('Thank her, keep walking',[('MO',3)],"She gives you a banana anyway.")],w=4,magic=1)
ev('cash','A folded twenty',"A day hiker asks where you started. When you tell him, he shakes your hand, and there's money in it. \"Get a steak,\" he says, and walks off.",[
 ('Put it in your wallet',[('GAIN',20),('MO',7)],"It turns out to be $20.")],w=2,magic=1)
ev('bear','A bear in camp',"Something heavy is moving around where you put your food. You can hear it breathing.",[
 ('Yell and bang your pot',28,[('FOODPCT',60),('MO',-6)],"It takes the bag and trots off with it. Most of your food is gone.",[('MO',2)],"It thinks about it, huffs, and crashes off into the laurel. Good story for the register."),
 ('Lie still and hope',60,[('FOODPCT',80),('MO',-9)],"An hour of crunching. In the morning most of your food bag is empty.",[('EN',-5)],"It can't get into your food and wanders off. You don't sleep much.")],w=11,cond=[('DAY',80,320),('BEARK',0,0)])
ev('mice','Mice',"The mice were busy last night. There's a neat round hole in your food bag.",[
 ('Sort through the damage',[('FOOD',-5),('MO',-2)],"Half a day of food goes in the trash.")],w=10,cond=[('SLEEP',0,0)])
ev('snake','Rattlesnake',"A timber rattler, thick as your wrist, is stretched across the trail in the one patch of sun. It starts to buzz.",[
 ('Wait for it to move',[('ML',90),('MO',2)],"It takes twenty minutes. You get a very good look at it."),
 ('Go wide through the brush',[],"You push through the brambles with your heart going hard. It never moves."),
 ('Move it with a stick',14,[('HP',-40),('PAY',900),('DAYS',4)],"That was a mistake. It bites you. You spend four days near a hospital, and your share of the antivenom is $900.",[('MO',3)],"It slides off the trail, insulted. Please don't do that again.")],w=9,cond=[('DAY',110,280),('POS',0,1650)])
ev('storm','Thunder on the ridge',"The sky goes green-black. You're on an open ridge and the hair on your arms is standing up.",[
 ('Drop down and wait it out',[('ML',50),('EN',-3)],"You crouch in the rhododendron for two hours while it booms overhead. Soaked, slow and fine."),
 ('Run for the next gap',14,[('HP',-22),('COND',CN['ankle'])],"Wet rock, running feet. You go down hard.",[('MO',5),('EN',-7)],"You have never hiked a faster mile. You come out below the cloud, laughing.")],w=40,cond=[('WX',WX['storm'],0)])
ev('lost','Where are the blazes?',"It has been a while since you saw a white blaze. A long while.",[
 ('Walk back to the last one',[('ML',65)],"It was a mile and a half back, at a turn you walked straight past."),
 ('Push on, it must be ahead',35,[('MO',3)],"There it is, on a birch. You knew it all along.",[('ML',20),('MO',-6),('EN',-8)],"You follow a deer path to a swamp. It takes most of the day to undo.")],w=3)
ev('tram','New friends',"You keep ending up at the same camps as three others: Biscuit, Wrong Way and a retired welder named Moth. \"We're heading out at seven,\" Biscuit says. \"You coming?\"",[
 ('Hike with them',[('CREW',0),('MO',10)],"You have a trail family. Hard days will wear on you a little less from here on."),
 ('Hike your own hike',[('EN',4)],"You like your own pace and your own quiet. They wave as they go by.")],w=13,cond=[('FRIENDS',0,0),('HD',6,0),('LEFTLT',1,0),('DRIFT',0,0)])
ev('tram2','New friends',"You keep leapfrogging the same three hikers: Pickle, Half Mile and a very large man named Dozer. \"You might as well walk with us,\" Pickle says. \"You're eating all our snacks anyway.\"",[
 ('Hike with them',[('CREW',1),('MO',10)],"You have a trail family again. Hard days will wear on you a little less from here on."),
 ('Hike your own hike',[('EN',4)],"You like your own pace and your own quiet. They wave as they go by.")],w=13,cond=[('FRIENDS',0,0),('HD',6,0),('LEFTLT',2,1),('DRIFT',0,0)])
ev('part','A goodbye',"Moth's knee is finished. He gives everyone a hug at the road crossing and gets into his daughter's car.",[
 ('Watch the car out of sight',[('PART',0),('MO',-7)],"The other two stay with you for now, but it isn't the same. Within a week they have drifted off as well.")],w=4,cond=[('FRIENDS',1,0),('HD',50,0),('LEFTLT',1,0)])
ev('part2','A goodbye',"Dozer has run out of money. He gives everyone a hug at the road crossing, lifting each of you off the ground, and gets into his brother's car.",[
 ('Watch the car out of sight',[('PART',0),('MO',-7)],"The other two stay with you for now, but it isn't the same. Within a week they have drifted off as well.")],w=4,cond=[('FRIENDS',1,0),('HD',90,0),('LEFTLT',2,1)])
ev('home','A call from home',"One bar of signal on a ridge. Everyone is at your sister's house. They pass the phone around, and you can hear plates.",[
 ('Talk until it dies',65,[('MO',8)],"You hang up smiling and walk into the dark without minding it.",[('MO',-4)],"Afterward the woods are very quiet."),
 ('Keep it short',[('MO',-2)],"You say you're fine. You mostly are.")],w=9,cond=[('HD',30,0)])
ev('gearb','Something broke',"A strap on your pack lets go halfway up a climb.",[
 ('Patch it with tape',60,[('EN',-2),('MO',1)],"It isn't pretty, but it holds.",[('EN',-9),('MO',-3)],"It fails twice more before you get it right. Two bad nights."),
 ('Send for a part ($35)',[('PAY',35),('MO',2)],"It's waiting at the next post office. Good as new.")],w=10)
ev('freeze','Frozen filter',"You left your water filter out of your sleeping bag, and last night went well below freezing. It might be cracked inside. There's no way to tell.",[
 ('Use it anyway',22,[('COND',CN['giardia'])],"It was cracked.",[],"A week goes by and your stomach is fine. You got lucky."),
 ('Boil water, buy a new one',[('FUEL',-5),('PAY',45)],"Five boils of fuel and $45 for a new filter sent ahead.")],w=20,cond=[('FREEZE',0,0)])
ev('water','Dry spring',"The spring in the guide is a patch of damp leaves. The next water is nine miles off.",[
 ('Ration water and go',[('EN',-9),('HP',-3)],"Your tongue feels like a sock by the time you hear the creek."),
 ('Walk down to a farmhouse',[('ML',70),('MO',4)],"A man fills your bottles from his garden hose and tells you about his knees.")],w=10,cond=[('DAY',170,290),('POS',700,1500)])
ev('berry','Blueberries',"The whole ridge is blue with them, warm from the sun.",[
 ('Stop and eat',[('ML',85),('MO',8),('BODY',3)],"An hour later your hands are purple and you have walked forty feet."),
 ('Eat on the move',[('MO',4)],"One handful every ten steps, for two miles.")],w=11,cond=[('DAY',185,240)])
ev('moose','Moose',"A bull moose is standing in the trail. He's much bigger than you expected, and he has nowhere to be.",[
 ('Back away and wait',[('ML',90),('MO',7)],"He finishes his pond weed and walks off through the bog without a sound."),
 ('Get closer for a photo',25,[('HP',-14),('MO',-3)],"His ears go flat. You spend ten minutes behind a spruce and come out with bark burn.",[('MO',9)],"The picture is perfect. Your hands shake for an hour.")],w=10,cond=[('POS',1650,2200)])
ev('sunrise','Awake before dawn',"You're awake at five for no reason. There's a lookout half a mile up the trail.",[
 ('Go and see',[('MO',9),('EN',-4)],"Fog fills the valleys like milk, and the sun comes up out of it. Nobody else is there."),
 ('Go back to sleep',[('EN',7)],"Two more hours. Also wonderful.")],w=9)
ev('steep','The green tunnel',"Trees. More trees. You've been thinking about one song lyric for three days and you don't even know the rest of it.",[
 ('Put on a podcast',[('MO',5)],"Four hours about the history of salt. It helps."),
 ('Make it a short day',[('ML',50),('EN',9),('MO',6)],"You stop at a creek at noon and put your feet in it."),
 ('Head down and walk',[('MO',-4)],"One foot, then the other one.")],w=12,cond=[('HD',40,0),('MOLT',60,0)])
ev('ford','High water',"The stream is up and the color of coffee. There's no bridge. You can hear rocks rolling along the bottom.",[
 ('Wait for it to drop',[('ML',0),('EN',8)],"You camp on the bank. By morning it's knee deep."),
 ('Unclip your pack and wade',18,[('FOOD',-20),('HP',-16),('MO',-5)],"It takes your feet out. You crawl up the far side bruised, with two days of food soaked through.",[('MO',6)],"Waist deep and shockingly cold. You get across.")],w=40,cond=[('POS',1935,2200),('WX',WX['rain'],WX['storm'])])
RIB=["A hiker at the spring walks all the way around you, looking at your pack. \"Where's your tag?\" She flicks the yellow one on hers so it swings.",
"Two hikers are eating lunch on a log. \"Day hiker,\" one whispers. \"With that smell?\" says the other. \"No tag,\" says the first. \"Has to be a day hiker.\"",
"\"You dropped your hang tag!\" a hiker yells. You spin around and look at the ground. \"Oh wait,\" he says. \"You never had one.\"",
"A section hiker looks at the tag on his pack, and then at the empty strap on yours. \"I'm out here for four days,\" he says. \"Four. And I got one.\"",
"There's a new entry in the shelter register: \"To the hiker with no hang tag: we checked the lost and found. All we found was your dignity.\"",
"Everyone in camp has hung their packs in a row, and every pack has a yellow tag. Somebody has made you one out of a tortilla. It already has a bite in it."]
for i,t in enumerate(RIB):
    ev(f'rib{i}','No hang tag',t,[
     ('Laugh it off',[('RIBS',0),('MO',-1)],"You laugh. It only stings a little, for about four miles."),
     ('Claim it fell off',40,[('RIBS',0),('MO',2)],"\"Sure it did. How deep is a cathole?\" Six to eight inches, you say, without blinking. There is a long silence. \"Huh. Okay. Then go and get your tag.\"",[('RIBS',0),('MO',-4)],"\"Sure it did. How deep is a cathole?\" You say, \"Deep enough.\" Everybody within thirty miles has heard about it by supper.")],w=3,cond=[('NOTAG',0,0),('HD',3,0)])
# place-based (mile, direction: 1 NOBO only, -1 SOBO only, 0 both)
PLACE=[]
def place(id,m,sg,*a,**k): ev(id,*a,**k);PLACE.append((EVID[id],int(round(m*10)),sg,k.get('dmin',0),k.get('dmax',400)))
ev('half','The half-gallon challenge',"At the Pine Grove Furnace store, hikers mark the halfway point by eating a half gallon of ice cream in one sitting. The record holders have signed the wall. It's $14.",[
 ('Eat the whole thing',70,[('PAY',14),('BODY',10),('MO',12),('EN',2)],"Forty-one minutes. They hand you a little wooden spoon. You have earned it and you feel awful.",[('PAY',14),('BODY',10),('MO',5),('EN',-10)],"You hit a wall with a pint to go. You lie on the porch for some time."),
 ('Just a cone',[('PAY',4),('MO',3)],"A wise choice that nobody will ever ask you about.")]);PLACE.append((EVID['half'],11060,0,doy(4,1),doy(10,30)))
ev('smoky','Smokies permit',"Thru-hikers need a $40 permit to cross Great Smoky Mountains National Park.",[
 ('Pay for the permit',[('PAY',40)],"Printed, folded, and in a zip bag."),
 ('Walk in without one',45,[('PAY',130),('MO',-5)],"A ranger at the second shelter asks to see it. The fine is $130.",[],"Nobody asks. You feel bad about it for seventy miles.")]);PLACE.append((EVID['smoky'],1670,1,0,400));PLACE.append((EVID['smoky'],2380,-1,0,400))
ev('days','Trail Days',"It's Trail Days in Damascus. Thousands of hikers, a parade with water balloons, and free gear repair.",[
 ('Stay for the party',[('DAYS',2),('ML',0),('MO',18),('EN',15),('PAY',70),('ZEROS',2)],"Two days of old friends and bad singing. It costs you $70."),
 ('Walk on through',[('MO',-2)],"You can hear the drums for a couple of miles.")]);PLACE.append((EVID['days'],4715,0,doy(5,8),doy(5,20)))
ev('wash','Mount Washington',"Lakes of the Clouds hut, just below the summit. The forecast board says it's cold on top, with gusts to 50 miles an hour.",[
 ('Go over the top now',[('MO',11)],"You lean on the wind the whole way and it holds you up. At the top, a man in loafers is buying a bumper sticker."),
 ('Sweep floors at the hut',[('ML',0),('BODY',5),('EN',8),('MO',4)],"Leftover lasagna and a place on the dining room floor. In the morning the wind has dropped, and you go over the top.")],still='wash');PLACE.append((EVID['wash'],18630,0,0,400))
ev('notch','Mahoosuc Notch',"One mile of house-sized boulders. Hikers call it the hardest mile on the trail, or the most fun. There's still ice down in the cracks.",[
 ('Take your time',[('ML',45),('MO',9)],"It takes two hours and ten minutes. You push your pack through one hole and crawl after it."),
 ('Go fast',20,[('EN',-12),('COND',CN['knee'])],"Fifty-five minutes, and one bad jump.",[('EN',-12),('MO',11)],"Fifty-five minutes. You come out scraped, filthy and delighted.")],still='notch');PLACE.append((EVID['notch'],19250,0,0,400))
ev('kenn','The Kennebec River',"The river is wide, and a dam upstream can raise it without warning. A canoe with a white blaze painted on the floor is the official route.",[
 ('Take the canoe',[('MO',5)],"You paddle in front. It's the only part of the trail you do sitting down."),
 ('Ford it',40,[('HP',-35),('FOOD',-30)],"The water comes up fast, the way everyone said it would. You're swept a quarter mile and dragged out by a fisherman. Half your food is gone.",[('MO',8)],"Cold, fast, and up to your chest. You make it, and you never tell your mother.")]);PLACE.append((EVID['kenn'],20458,0,0,400))
ev('hundred','The Hundred-Mile Wilderness',"The sign says not to go in with less than ten days of supplies. The next store of any kind is at Abol Bridge, a hundred miles on.",[
 ('Walk in',[('MO',4)],"The trees close up behind you."),
 ('Buy more food ($110)',[('PAY',110),('FOOD',40),('ML',0)],"Four more days of food from Monson. Your pack weighs a ton again. Good.")]);PLACE.append((EVID['hundred'],20835,1,0,400))
ev('n1line','The Mason-Dixon Line',"A hiker with a brown mohawk is sitting by the sign at the Maryland and Pennsylvania line with his boot off. \"Number One,\" he says, and shakes your hand. \"Did you see what the emo kids who built that last shelter did? Three walls. They said the fourth one left them.\" He looks down at his ankle. \"This is where I had to stop. More than a thousand miles, and then one bad step. Is it just me, or does this trail never seem to end?\"",[
 ('Promise you will finish',[('MET',0),('VOW',0),('MO',16)],"\"Good. Then go touch the end for me, and I'll catch up. I'm coming back for the rest of it.\" He holds out a fist and you bump it. You think about that on a lot of hard days afterward, and it helps."),
 ('Share your snacks',[('MET',0),('VOW',0),('FOOD',-5),('MO',14),('EN',6)],"You split a bag of trail mix and he lets you have the chocolate. \"Don't quit on a bad day,\" he says. \"And don't quit on a good one either. I'd give a lot to be where you are tomorrow.\"")],still='n1line');PLACE.append((EVID['n1line'],10680,0,0,400))
ev('crumbM','Breadcrumb',"A hiker is setting a stone on the pile. She takes a moment before she turns around. \"I'm Breadcrumb,\" she says. \"I'm in the military, so I always stop here.\" She makes room for you beside the marker, and asks, \"Did you serve?\"",[
 ('"Yes, I served."',[('CRUMB',0),('VET',0),('MO',14),('FOOD',5)],"She shakes your hand and holds on to it a second. \"Thank you. I mean that.\" She takes a small flag patch from her pocket and fixes it to your pack. \"Wear it all the way.\" Then she gives you a bag of cookies, already mostly crumbs. \"And if you lose the trail, look down. I leave a few.\""),
 ('"No, but thank you."',[('CRUMB',0),('MO',11),('FOOD',5)],"\"Thank you for stopping,\" she says. \"Most of what we can do is remember.\" You find a good flat stone and add it to the pile together. Then she gives you a bag of cookies, already mostly crumbs. \"And if you lose the trail, look down. I leave a few.\"")],still='crumbM')
ev('crumb','Brush Mountain',"A small sign points down a side trail to the Audie Murphy Monument. He was one of the most decorated American soldiers of World War II, and he died when his plane hit this mountain in the rain in 1971. It's a short walk.",[
 ('Take the side trail',[('ML',95),('MO',3),('NEXT',-1)],"The path bends through the oaks to a granite marker. Flags, coins and dog tags are tucked around it, and hundreds of stones are piled beside it, one for nearly everyone who came. Somebody is already here."),
 ('Stay on the white blazes',[],"You have miles to make. Through the trees you think you see a flag moving.")]);PLACE.append((EVID['crumb'],6915,0,0,400))
ev('woods','Morning at Woods Hole',"The sky is going pink and gold over the ridge. There is fog in the hollow, a rooster with poor timing, and the smell of coffee that was roasted right here. Someone is rolling out yoga mats, and a few people are sitting down to meditate by the garden. The porch swing is empty.",[
 ('Sunrise and the coffee',[('MO',13),('EN',4)],"Somebody hands you a warm mug and you carry it out to the grass. The light comes over the ridge and runs down through the fog, one tree at a time. The coffee was roasted here at the house, and it is the best you have had on this trail, or maybe ever. Nobody talks. Nobody needs to."),
 ('Join the yoga class',[('EN',9),('HP',5),('HEAL',20)],"You can't touch your toes. Nobody cares. Your hips forgive you for the last six hundred miles or so."),
 ('Sit in on the meditation',[('MO',7),('EN',7)],"For a while you just think about pancakes. Then there is a creek, and a wren, and your own breathing, and no miles to make at all. When the bell rings you are surprised to find you have legs."),
 ('Claim the porch swing',[('MO',12)],"You mean to stay ten minutes. The fog burns off the garden a row at a time, and you watch all of it.")],still='woods')
ev('vortex','The vortex',"It's checkout time. It's raining. Someone is making pancakes, and there's a movie on. \"One more night?\" says everyone.",[
 ('One more night ($42)',[('PAY',42),('DAYS',1),('ZEROS',1),('MO',6),('EN',20)],"You watch two movies and eat nine pancakes."),
 ('Put your wet shoes on',[('MO',2)],"The first half mile is the worst. Then it's fine.")])
ev('baxter','Katahdin Stream',"The last campground. Five miles and more than four thousand feet of climbing to go.",[
 ('Climb it',[],"Iron rungs, boulders, then the long flat Tableland. Ahead, small and brown, is a sign."),
 ('Wait for better weather',[('WAIT',0),('EN',10)],"You've walked more than two thousand miles. You can wait one more day.")])
PLACE.append((EVID['baxter'],21927,1,0,400))
# ---------- bytecode ----------
STILLS=['camp_tent','camp_shelter','town','town_n','woods','summit','springer','memorial']+['v%d'%i for i in range(20)]+['crumbM','n1line','wash','notch']
code=bytearray();EVOFF=[]
def u16(v): return struct.pack('<H',v&0xFFFF)
def s16(v): return struct.pack('<h',v)
for id,t,x,ch,w,cond,magic,still in EVS:
    EVOFF.append(len(code))
    code+=bytes([w&255,magic,255 if still==255 else STILLS.index(still),len(cond)])
    for c in cond: code+=bytes([CONDS[c[0]]])+s16(c[1])+s16(c[2])
    code+=u16(S(t))+u16(B(x,len(ch)))+bytes([len(ch)])
    for c in ch:
        if len(c)==3: lab,pct,ea,ta,eb,tb=c[0],100,c[1],c[2],[],''
        else: lab,pct,ea,ta,eb,tb=c
        code+=u16(LBL(lab))+bytes([pct])
        for eff,txt in((ea,ta),(eb,tb)):
            code+=bytes([len(eff)])
            for op,v in eff:
                if op=='NEXT' and v==-1: v=EVID['crumbM']
                code+=bytes([OPS[op]])+s16(v)
            code+=u16(B(txt) if txt else 0xFFFF)
# ---------- tables ----------
T=G['towns'];RES={'F':0,'P':1,'L':2}
o=['// generated by gen_game.py']
o.append('#define NTOWN %d'%len(T))
o.append('const u16 TM[]={'+','.join(str(int(round(t[0]*10))) for t in T)+'};')
o.append('const u8 TOFF[]={'+','.join(str(int(round(t[2]*10))) for t in T)+'};')
o.append('const u8 TFL[]={'+','.join(str(RES[t[4]]|(t[5]<<2)|(t[6]<<3)|(t[7]<<4)|(t[8]<<5)) for t in T)+'};')
o.append('const u16 TNAME[]={'+','.join(str(S(t[1])) for t in T)+'};')
o.append('const u16 TAT[]={'+','.join(str(S(t[3])) for t in T)+'};')
L=G['land'];o.append('#define NLAND %d'%len(L))
o.append('const u16 LM[]={'+','.join(str(int(round(l[0]*10))) for l in L)+'};')
o.append('const u16 LNAME[]={'+','.join(str(S(l[1])) for l in L)+'};')
o.append('const u16 LTEXT[]={'+','.join(str(B(l[2]+'\n')) for l in L)+'};')
o.append('const u16 ELEV[]={'+','.join(map(str,G['elev']))+'};')
o.append('const u8 TERRM[]={'+','.join(str(t[0]) for t in G['terr'])+'};')
o.append('const u8 TERRR[]={'+','.join(str(t[1]) for t in G['terr'])+'};')
o.append('const s8 TEMP[]={'+','.join(str(max(-128,min(127,v))) for r in G['temp'] for v in r)+'};')
st=G['states'];names=[];idx=[]
for s in st:
    if s not in names: names.append(s)
    idx.append(names.index(s))
o.append('const u8 STATEI[]={'+','.join(map(str,idx))+'};')
o.append('const u16 STATEN[]={'+','.join(str(S(n)) for n in names)+'};')
A=G['age'];o.append('const u16 AGEMONEY[]={'+','.join(str(a[0]) for a in A)+'};')
for k,i in(('AGESPD',1),('AGEREC',2),('AGEHURT',3),('AGEGRIT',4)): o.append(f'const u8 {k}[]={{'+','.join(str(a[i]) for a in A)+'};')
PR=G['presets'];PK=['budget','classic','ul','winter']
DESC={'budget':'Heavy and cheap. A budget tent, a synthetic bag and a foam pad.','classic':'What most thru-hikers carry. A good tent, a down bag, poles, a first-aid kit and soap.','ul':'Light and pricey. A tiny tent, no stove, and nothing extra.','winter':'For snow. A 0-degree bag, winter clothes, boots and microspikes.'}
o.append('const u16 GCOST[]={'+','.join(str(PR[k]['cost']) for k in PK)+'};')
o.append('const u16 GBASE[]={'+','.join(str(PR[k]['base']) for k in PK)+'};')
for f in('cap','bag','cloth','pad','padc','wet','cozy','cold','water','bear','life'):
    o.append(f'const s16 G{f.upper()}[]={{'+','.join(str(PR[k][f]) for k in PK)+'};')
o.append('const u8 GBOOT[]={'+','.join('1' if PR[k]['shoes']=='boot' else '0' for k in PK)+'};')
o.append('const u8 GSTOVE[]={'+','.join('1' if PR[k]['stove']=='can' else '0' for k in PK)+'};')
for xk in('soap','poles','aid','perm','maps','spikes'):
    o.append(f'const u8 GX_{xk.upper()}[]={{'+','.join('1' if xk in PR[k]['x'] else '0' for k in PK)+'};')
o.append('const u16 GNAME[]={'+','.join(str(LBL(PR[k]['n'])) for k in PK)+'};')
o.append('const u16 GDESC[]={'+','.join(str(S(DESC[k])) for k in PK)+'};')
o.append('#define NEV %d'%len(EVS))
for k,v in EVID.items(): o.append(f'#define EV_{k.upper()} {v}')
o.append('const u16 EVOFF[]={'+','.join(map(str,EVOFF))+'};')
o.append('const u8 EVB[]={'+','.join(map(str,code))+'};')
o.append('#define NPLACE %d'%len(PLACE))
o.append('const u8 PLEV[]={'+','.join(str(p[0]) for p in PLACE)+'};')
o.append('const u16 PLM[]={'+','.join(str(p[1]) for p in PLACE)+'};')
o.append('const s8 PLSG[]={'+','.join(str(p[2]) for p in PLACE)+'};')
o.append('const u16 PLD0[]={'+','.join(str(p[3]) for p in PLACE)+'};')
o.append('const u16 PLD1[]={'+','.join(str(p[4]) for p in PLACE)+'};')
# conditions: name, mult%, days, health/day x10, sick, doc
COND=[('Blisters',82,6,-6,0,0,'Your heels are raw.'),('Shin splints',62,10,-10,0,0,'Your shins burn on every downhill. You pushed too hard, too soon.'),('Rolled ankle',55,9,-10,0,0,'A loose rock turns under you and your ankle goes with it.'),('Sore knee',68,12,-8,0,0,'Something in your knee starts to click, then to ache.'),('Norovirus',22,3,-90,1,0,'It hits at two in the morning. You do not make it to the privy.'),('Giardia',50,40,-26,1,1,'Cramps, sulfur burps and worse. Something in the water got you.'),('Lyme disease',55,90,-22,1,1,'Fever, aching joints, and a red ring on the back of your leg. You need antibiotics.'),('Hypothermia',60,2,-70,1,0,"You can't stop shivering, and your fingers won't work the zipper."),('Heat exhaustion',50,2,-60,1,0,'Headache, nausea, and you have quit sweating. You lie down in the shade.'),('A bad cold',75,6,-14,1,0,'You wake up with a head full of cement.')]
o.append('const u16 CNAME[]={'+','.join(str(S(c[0])) for c in COND)+'};')
o.append('const u16 CTEXT[]={'+','.join(str(B(c[6]+(' This won\'t clear up without a doctor. Get to a town.' if c[5] else ' Rest heals this faster than walking on it.'),3)) for c in COND)+'};')
for i,f in((1,'CMUL'),(2,'CDAYS'),(3,'CHP'),(4,'CSICK'),(5,'CDOC')): o.append(f'const s8 {f}[]={{'+','.join(str(c[i]) for c in COND)+'};')
# fixed screens
FX={}
def fx(k,t,body_,n): FX[k]=(S(t),B(body_,n))
fx('AMIC','Amicalola Falls',"It's the morning before Springer Mountain. Under the pavilion at Amicalola Falls State Park, a conservancy volunteer is giving a short class on Leave No Trace. Pass the quiz at the end and you get an official A.T. hang tag for your pack. Most of the hikers here already have theirs.",2)
fx('LNT1','Plan, camp, watch your step','"Seven principles, three minutes," says the instructor. "One: plan ahead. Know the rules where you\'re headed, and bring what you need. Two: walk and camp on durable ground. If there\'s a mud puddle in the trail, go straight through it. Every hiker who steps around it makes the trail wider. Camp where people have already camped."',1)
fx('LNT2','The part everyone came for','"Three: waste. If there\'s a privy, use it. If there isn\'t, dig a hole six to eight inches deep, at least 200 feet from water, camp and the trail. That\'s about 70 big steps. Wipes never go in the hole or the privy. They go home with you, and so do your orange peels. Four: leave what you find. Flowers, antlers, old bottles. And don\'t carve your name in the shelter."',1)
fx('LNT3','Fires, bears and neighbors','"Five: skip the campfire and cook on a stove. If you do have a fire where it\'s allowed, keep it small, put it out cold, and never burn trash. Six: respect wildlife. Hold out your thumb. If it doesn\'t cover the whole animal, you\'re too close. Your food and everything that smells goes in a bear canister. Seven: be considerate. Nobody hiked up here to hear your speaker. Any questions? Good. I have some."',1)
fx('PASS','You earned your hang tag',"Three for three. The instructor hands you a yellow A.T. hang tag and you clip it to your pack. It weighs nothing, and you keep turning around to look at it. There's one per hike, so take care of it.",1)
fx('FAIL','So close',"You need all three right. \"No hard feelings,\" says the instructor. \"Want to hear it again? I've got all day.\"",2)
fx('HELENE','Remembering Helene',"There are 251 lights on the water, one for each person in seven states known to have lost their life because of Hurricane Helene.\n\nThe storm reached the southern Appalachians on September 27, 2024. Rivers rose higher than anyone living had seen them, and whole mountainsides came down.\n\nThey were parents and children, neighbors and coworkers, and people who had gone out to help someone else. We remember them, and everyone who is still missing them.\n\nHelene closed 430 miles of the trail. The towns that have fed and housed hikers for generations were hit far harder. Recovery will take years, and everyone can help, most of all by visiting, staying and shopping in the mountain towns.",1)
fx('ABOUT','About Fourteen States',"Fourteen States is a free game about thru-hiking the Appalachian Trail, made by Brad \"Number One\" Ploeger. It borrows its spirit from the trail games many of us played on school computers, with fewer oxen and more instant mashed potatoes.\n\nTowns, landmarks and road crossings sit at about their real miles. Katahdin closes around October 15. Illness, prices and the hikers you meet are made up.\n\nPlease don't plan a real hike with it. Start with the Appalachian Trail Conservancy instead.\n\nThe web version is at bradploeger.com.",1)
fx('NEVERQUIT','Never quit on a bad day',"You sit down on a log and start looking up bus tickets. Another hiker sits down next to you, hands you half a candy bar, and tells you the oldest rule out here: never quit on a bad day. You get up. There won't be a second talk like that, so look after your morale.",1)
fx('KWARN','Katahdin is closing soon',"Baxter State Park shuts the mountain when the snow comes, usually around October 15. Look at the miles you have left and the days you have to do them in.",1)
fx('KWAIT','Katahdin is still closed',"Snow is hanging on near the summit and the rangers haven't opened the trail. You wait in a Millinocket hostel at $45 a night until the gate opens.",1)
fx('START_N','Springer Mountain',"You touch the bronze plaque on Springer Mountain and follow the first white blaze north.",1)
fx('START_S','Katahdin',"You touch the weathered sign on top of Katahdin, then turn around and start down.",1)
fx('NOCLASS','No class',"You head for the trailhead. Most of the packs around you have a yellow tag swinging from them. Yours does not.",1)
END_TXT=[('You did it','The sign at the top of Katahdin is smaller than you pictured. You put both hands on it. Georgia is 2,197.9 miles behind you.'),
('Katahdin is closed',"Snow came to Baxter State Park and the rangers shut the mountain. It won't open again until about June, and by then your year is up."),
('Out of year',"It's December 31. You walked a very long way. It just wasn't all of it."),
('Off the trail',"You sit down and can't get back up. Other hikers carry your pack to the road, and a doctor says what you already know: your hike is over."),
('Going home',"You don't decide, exactly. You just get to a road, and a car stops, and you get in. Most people who start this trail don't finish it."),
('You broke your leg',"One wet rock. It takes eleven people and six hours to carry you out. The trail will be here next year."),
('The river won',"The Kennebec takes you off your feet. You wake up in a hospital in Skowhegan, lucky to be alive. The canoe was free."),
('You did it',"There's a bronze plaque set in a rock on Springer Mountain, and a register in a metal box. You sign it. Nobody else is here. You walked from Maine.")]
o.append('const u16 ENDT[]={'+','.join(str(S(a)) for a,b in END_TXT)+'};')
o.append('const u16 ENDB[]={'+','.join(str(S(body(b,0))) for a,b in END_TXT)+'};')
for k,(a,b) in FX.items(): o.append(f'#define FT_{k} {a}\n#define FB_{k} {b}')
Q=[('How deep do you dig a cathole?','Six to eight inches','Two inches and a leaf','As deep as your arm','Six to eight inches. Deep enough to stay buried, shallow enough to break down.'),
('How far from water, camp and trail does it go?','At least 200 feet','Behind the nearest tree','Twenty feet is plenty','At least 200 feet. Seventy big steps. Count them.'),
('A long mud puddle fills the trail. What now?','Walk straight through it','Go around it on the grass','Cut a path through ferns','Straight through. Your shoes will dry. A wider trail won\'t grow back.'),
('What do you do with a used wet wipe?','Pack it out','Drop it in the privy','Bury it. It says flushable','Pack it out. The volunteer who digs out the privy will thank you.'),
('Where does an orange peel go?','In your trash bag','In the bushes. It rots','Under a rock','In your trash bag. Peels take ages to rot, and they teach animals to beg.'),
('How do you know you\'re too close to a bear?','Thumb can\'t cover it','It looks annoyed','You can read its ear tag','The thumb rule. If your thumb doesn\'t cover the whole animal, back up.'),
('Where does your food spend the night?','In a bear canister','In your tent, guarded','On the picnic table','In a bear canister, with everything else that smells.'),
('You find a beautiful antler. What now?','Admire it and leave it','Strap it to your pack','Mail it home','Leave it. The next hiker gets to find it too, and mice need the calcium.'),
('What\'s the lowest-impact way to cook?','A small stove','A campfire of trash','A new fire ring','A small stove. No scar, no smoke, no ashes.')]
o.append('#define NQ %d'%len(Q))
o.append('const u16 QQ[]={'+','.join(str(B(q[0],3)) for q in Q)+'};')
o.append('const u16 QA[]={'+','.join(str(LBL(a)) for q in Q for a in q[1:4])+'};')
o.append('const u16 QW[]={'+','.join(str(B(q[4])) for q in Q)+'};')
# strings last (they were collected above)
def cstr(s): return '"'+s.replace('\\','\\\\').replace('"','\\"').replace('\n','\\n').replace('\f','\\f')+'"'
o.insert(1,'#define NSTR %d'%len(STR))
blob=bytearray();offs=[]
for s_ in STR:
    offs.append(len(blob));blob+=s_.encode('latin-1')+b'\0'
assert len(blob)<32768,len(blob)
open('data/strs.bin','wb').write(bytes(blob))
o.append('extern char strs;')
o.append('const u16 STROFF[]={'+','.join(map(str,offs))+'};')
o.append('#define STR(i) ((const char *)(&strs + STROFF[i]))')
open('src/game.h','w').write('\n'.join(o)+'\n')
print('events',len(EVS),'place',len(PLACE),'strings',len(STR),'code',len(code),'bytes of text',sum(len(s) for s in STR))
