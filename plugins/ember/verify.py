import subprocess,shlex
from pathlib import Path
d=Path('build/CMakeFiles')
args=sum([shlex.split(l.split(' = ',1)[1]) for l in (d/'Ember.dir/flags.make').read_text().splitlines() if l.startswith("CXX_")],[])
link=shlex.split((d/'Ember_Standalone.dir/link.txt').read_text())
subprocess.run(['clang++',*args,'-O1','Verify.cpp','-o','verify','build/Ember_artefacts/Release/libEmber_SharedCode.a','build/libEmberPanel.a',*link[link.index('-framework'):]],check=True)
