import json
d,c,_=json.load(open('base.json'))
d[1]=['Decay',.15,32,' s'];d[6]=['Scatter',0,100,'%'];d[7]=['Distance',0,100,'%'];d[10]=['Space',0,3,''];d[11]=['Converter',0,2,''];d[19]=['High time',.1,1,' x'];d[20]=['Density',0,100,'%'];d[21]=['First tap',0,150,' ms'];d[22]=['Tail',0,100,'%'];d[23]=['Freeze',0,1,''];d[31]=['Early',0,100,'%']
c[0]=['Studio','Gallery','Theatre','Vault'];c[1]=['Direct','Copper','Grain 12']
bank=[]
def room(name,space,model,mix,decay,size,pre,dist,first,early,tail,bass,high,dense=75,gate=0,sync=0):
 bank.append([name,mix,decay,size,pre,85,16500,64,dist,108,0,space,model,sync,gate,2 if gate else 0,6,310,bass,4700,high,dense,first,tail,0,-40,160,3,44,100,0,500,early])
room('Walnut Studio',0,1,25,1.27,43,15,18,7,49,78,1.14,.63)
room('Piano Gallery',1,0,28,2.72,61,30,17,11,35,88,1.25,.72)
room('Vocal Focus',1,1,21,2.1,48,58,4,19,23,84,.76,.53)
room('Front Row',2,0,24,2.85,67,38,5,17,55,70,1.1,.78)
room('Back Row',2,0,39,2.85,67,38,90,17,55,70,1.1,.78)
room('Bare Walls',0,0,40,.44,30,0,15,4,90,0,1,.84)
room('Tail Only',1,0,30,4,78,52,20,20,0,95,1.3,.67)
room('Grain Chamber',0,2,29,1.8,46,11,30,8,50,80,.9,.42,48)
room('Bronze Vault',3,1,32,6.4,88,40,37,18,30,87,1.5,.39)
room('String Loft',2,0,30,3.6,81,32,28,12,28,91,1.12,.83)
room('Drum Cut',0,2,44,2.1,63,10,8,6,48,98,.91,.55,84,1)
room('Quarter Pulse',1,1,47,5.6,69,0,4,10,21,99,1.08,.71,91,3,2)
room('Distant Choir',3,0,49,8.3,95,67,79,24,29,93,1.3,.54)
room('Glass Atrium',1,0,33,4.1,65,18,8,5,65,84,.72,.97)
room('Low Tide',2,1,35,6.8,79,45,40,24,28,91,1.85,.24)
room('Orbit Hold',3,0,44,16,98,22,20,12,13,87,1,.87,100)
def arr(a):return json.dumps(a).replace('[','{').replace(']','}')
open('StillRoom.json','w').write(json.dumps([d,c,bank]))
open('StillRoom.h','w').write('Spec specs[]='+arr(d)+';\nStringArray choices[]='+arr(c)+';\nStringArray titles='+arr([b[0] for b in bank])+';\nfloat bank[][32]='+arr([b[1:] for b in bank])+';')
