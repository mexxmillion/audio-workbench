import json
for v,name in enumerate(['TideEcho','MoonHall']):
 d=[('Mix',0,100,'%'),('Decay',.2,24,' s') if v else ('Time',10,2000,' ms'),('Size' if v else 'Feedback',0,100,'%'),('Pre-delay',0,250,' ms') if v else ('Offset',-30,30,'%'),('Low cut',20,1000,' Hz'),('High cut',1200,20000,' Hz'),('Diffusion' if v else 'Drive',0,100,'%'),('Motion',0,100,'%'),('Width',0,150,'%'),('Duck',0,100,'%')]
 choices=[['Hall','Chamber','Plate','Cathedral'],['Velvet','PCM','Clear']] if v else [['Stereo','Ping Pong','Dual','Cascade'],['Tape','Bucket','Digital'],['Free','1/16','1/8 T','1/8','1/8 D','1/4','1/4 D','1/2']]
 for label,c in zip(['Mode','Colour','Clock'],choices):d.append((label,0,len(c)-1,''))
 bank=[
 ['Silk Hall',24,2.8,65,28,130,9500,78,22,112,15,0,0],
 ['Vocal Plate',20,1.8,52,56,230,12000,93,13,112,46,2,1],
 ['Studio A',15,.52,28,7,90,15000,53,3,88,0,1,2],
 ['Neon Snare',23,1.22,42,16,260,7800,85,8,125,0,2,1],
 ['Wood Chamber',18,1.4,46,9,130,5800,66,6,95,5,1,0],
 ['Midnight Keys',32,4.3,74,34,160,6300,88,48,122,27,0,0],
 ['Glass Atrium',27,3.7,81,20,210,17800,68,16,132,10,0,2],
 ['Stone Choir',36,7.5,90,65,180,8200,82,20,120,18,3,1],
 ['Slow Orbit',45,11,98,90,320,6700,95,74,145,24,3,0],
 ['Infinite Blue',52,21,100,120,280,11500,100,39,135,35,3,2]
 ] if v else [
 ['Amber Reel',26,375,39,0,120,7400,31,13,105,8,0,0,4],
 ['Vocal Slap',18,102,8,0,220,4800,45,6,82,12,0,0,0],
 ['Glass Bounce',28,250,47,0,130,16000,0,0,110,10,1,2,3],
 ['Dub Spring',31,420,76,3,210,3900,55,28,105,20,0,1,5],
 ['Wide Guitars',23,26,12,0,150,9600,19,22,140,0,2,0,0],
 ['Shuffle Keys',26,310,42,14,200,9000,22,8,118,18,2,0,3],
 ['Triplet Run',20,180,38,0,290,13000,0,0,100,26,3,2,2],
 ['Faded Cassette',29,485,54,-4,240,4400,65,57,94,0,2,1,0],
 ['After Hours',31,600,63,0,215,8000,24,17,120,65,1,0,6],
 ['Crystal Rain',35,700,68,0,300,18000,0,4,135,30,3,2,7]]
 with open(name+'.h','w') as f:
  def arr(a):return json.dumps(a).replace('[','{').replace(']','}')
  print('Spec specs[] =',arr(d),';\nStringArray choices[] =',arr(choices),';\nStringArray titles =',arr([b[0] for b in bank]),';\nfloat bank[][13] =',arr([b[1:] for b in bank]).replace('0.', '0.') ,';',file=f)
 open(name+'.json','w').write(json.dumps([d,choices,bank]))
