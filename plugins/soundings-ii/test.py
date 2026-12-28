from pathlib import Path
import subprocess,concurrent.futures
def run(n):
 flags=' '.join(x.split(' = ')[1] for x in Path('build/CMakeFiles/'+n+'.dir/flags.make').read_text().splitlines() if x.startswith('CXX_'))
 libs=Path('build/CMakeFiles/'+n+'_AU.dir/link.txt').read_text().split('.mm.o"  ')[-1]
 subprocess.run('cd build && clang++ '+flags+' ../check.cpp '+libs.strip()+' -o '+n+'Test && ./'+n+'Test >'+n+'.log',shell=True,check=True)
list(concurrent.futures.ThreadPoolExecutor().map(run,['MoonHallII','TideEchoII']))
