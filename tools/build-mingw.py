"""Offline native Windows build for MinGW-w64/w64devkit if CMake is unavailable.
Run from any directory: python tools/build-mingw.py [game|verify|preview|cast|encode|all].
Build products (never installed automatically) are written to build/native/classic.
CMakeLists.txt remains the standard project definition."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import os, subprocess, sys
root=Path(__file__).resolve().parents[1]
def main():
 target=sys.argv[1] if len(sys.argv)>1 else 'all'
 if target not in ('game','verify','preview','cast','encode','all'): raise SystemExit('game|verify|preview|cast|encode|all')
 os.chdir(root); build=root/'build'/'native'/'classic'; build.mkdir(parents=True,exist_ok=True)
 gl=root/'third_party'/'glfw-3.4'
 def run(cmd): subprocess.run([str(s) for s in cmd],check=True)
 tasks=[]; objs={}; h=max(p.stat().st_mtime_ns for p in (root/'src').glob('*.hpp'))
 def compile(src,cmd,stamp=0):
  src=Path(src); obj=build/(src.stem+'.o'); objs[(str(src))]=obj
  if not obj.exists() or obj.stat().st_mtime_ns<max(src.stat().st_mtime_ns,stamp): tasks.append([*cmd,'-c',src,'-o',obj])
  return obj
 common=['g++','-std=c++17','-O2','-Isrc','-I'+str(gl/'include'),'-finput-charset=UTF-8','-fexec-charset=UTF-8']
 base=[compile(src,common,h) for src in sorted(Path('src').glob('*.cpp')) if src.name not in {'main.cpp','avatars.cpp'}]
 products=[]
 if target in ('game','all'):
  c=['context','init','input','monitor','platform','vulkan','window','egl_context','osmesa_context','null_init','null_monitor','null_window','null_joystick','win32_module','win32_time','win32_thread','win32_init','win32_joystick','win32_monitor','win32_window','wgl_context']
  go=[compile(gl/'src'/(n+'.c'),['gcc','-std=gnu99','-D_GLFW_WIN32','-O2','-I'+str(gl/'include')]) for n in c]
  a=compile('src/main.cpp',common,h);resource=build/'app-resource.o';run(['windres','-I','resources','resources/app.rc','-o',resource])
  products.append(('WickAndWhistle',base+go+[a,resource],['-mwindows','-lopengl32','-lgdi32','-lshell32','-lwinmm']))
 if target in ('verify','all'): products.append(('wick-verify',base+[compile('tools/verify-main.cpp',common,h)],['-lwinmm']))
 if target in ('cast','all'): products.append(('wick-cast',base+[compile('tools/cast-main.cpp',common,h)],['-lwinmm']))
 if target in ('preview','all'): products.append(('wick-preview',base+[compile('tools/preview-main.cpp',common,h)],['-lwinmm']))
 if target in ('encode','all'): products.append(('wick-encode',[compile('tools/encode-preview.cpp',common,h)],['-lmfreadwrite','-lmfplat','-lmfuuid','-lole32']))
 with ThreadPoolExecutor(max_workers=4) as executor: list(executor.map(run,tasks))
 helptext=subprocess.run(['g++','-Q','--help=target'],capture_output=True,text=True,errors='ignore').stdout
 crt=['-mcrtdll=ucrt'] if '-mcrtdll=' in helptext else []
 for name,objects,libs in products:
  dest=build/(name+'.exe');run(['g++',*crt,'-static','-static-libgcc','-static-libstdc++','-s',*objects,*libs,'-o',dest]);print(dest)
if __name__=='__main__':main()
