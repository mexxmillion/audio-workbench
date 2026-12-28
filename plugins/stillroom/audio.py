import array,wave,os,subprocess
import shutil
shutil.copy('dry.raw','build/input.raw')
subprocess.run(['python3','test.py'],check=True)
a=array.array('f',open('build/listen.raw','rb').read());peak=max(map(abs,a))
with wave.open('build/StillRoom.wav','wb') as w:
 w.setparams((2,2,48000,0,'NONE','NONE'));w.writeframes(array.array('h',(int(x*27000/peak) for x in a)).tobytes())
