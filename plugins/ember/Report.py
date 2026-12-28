import array,csv,math
from pathlib import Path
audio=array.array('f',Path('build/compare.raw').read_bytes())
size=48000*8
with open('build/matched.raw','wb') as out:
 for offset in range(0,len(audio),size):
  section=audio[offset:offset+size]
  scale=.09/math.sqrt(sum(v*v for v in section)/size)
  array.array('f',(v*scale for v in section)).tofile(out)
rows=list(csv.DictReader(open('Response.csv')))
out=['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="590" viewBox="0 0 1080 590"><rect width="100%" height="100%" fill="#191c20"/><g font-family="Helvetica,Arial,sans-serif" fill="#f1e9da">']
def label(x,y,t,size=15,color='#f1e9da'):
 out.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}">{t}</text>')
label(34,43,'EMBER   /   Filter response',27)
label(34,74,'Sine inputs   •   880 Hz cutoff   •   72% resonance   •   fundamental gain in dB   •   FX bypassed',17)
for i,(model,color) in enumerate(zip(['Ladder','OTA','3320'],['#ff995f','#92d7c6','#ebcc75'])):
 x=60+350*i
 label(x,125,model,21,color)
 for db in range(-60,21,10):
  y=234-db*4
  label(x-32,y+5,str(db),12)
  out.append(f'<path d="M{x} {y}h284" stroke="#41454a"/>')
 for k in (0,2,4,6,7):
  u=x+k*40
  label(u-9,500,str(55*2**k),12)
  if k==4:out.append(f'<path d="M{u} 154v320" stroke="#888" stroke-dasharray="3 6"/>')
 for level,dash in [('0.05','none'),('0.50','7 3'),('1.50','2 3')]:
  points=[]
  for r in rows:
   if r['filter']==model and r['resonance']=='0.72' and r['input_peak']==level:
    points.append(f"{x+40*math.log2(int(r['hz'])/55):.1f},{234-4*float(r['fundamental_gain_dB']):.1f}")
  out.append(f'<polyline points="{" ".join(points)}" stroke="{color}" fill="none" stroke-width="2.5" stroke-dasharray="{dash}"/>')
label(34,550,'Frequency in Hz    /    Input peak     ━━━   0.05          – – –   0.50          · · · ·   1.50',17)
label(34,575,'Measured in the software model at 96 kHz. Lines connect test frequencies. These are not hardware measurements.',13)
Path('Response.svg').write_text(''.join(out)+'</g></svg>')
