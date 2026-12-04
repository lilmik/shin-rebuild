"""Stage local mobile assets and pinned dependencies. Never upload the output."""
import argparse, hashlib, shutil, urllib.request, zipfile, tarfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--platform',choices=['android','harmony'],required=True);p.add_argument('--assets',type=Path,default=(ROOT/'assets' if (ROOT/'assets/RESOURCE.RES').exists() else ROOT/'build/flac_assets'));args=p.parse_args()
deps=ROOT/'build/portable-deps';deps.mkdir(parents=True,exist_ok=True)
def download(url,directory,archive):
 target=deps/directory
 if (target/'CMakeLists.txt').exists():return
 file=deps/archive
 urllib.request.urlretrieve(url,file)
 if archive.endswith('.zip'):
  with zipfile.ZipFile(file) as z:
   for n in z.namelist():
    if not (deps/n).resolve().is_relative_to(deps.resolve()):raise ValueError('Invalid dependency archive')
   z.extractall(deps)
 else:
  with tarfile.open(file) as t:
   for m in t.getmembers():
    if m.issym() or m.islnk() or not (deps/m.name).resolve().is_relative_to(deps.resolve()):raise ValueError('Invalid dependency archive')
   t.extractall(deps)
download('https://github.com/libsdl-org/SDL/releases/download/release-2.30.11/SDL2-2.30.11.tar.gz','SDL2-2.30.11','SDL2-2.30.11.tar.gz')
download('https://github.com/libsdl-org/SDL_mixer/releases/download/release-2.8.1/SDL2_mixer-2.8.1.tar.gz','SDL2_mixer-2.8.1','SDL2_mixer-2.8.1.tar.gz')
if args.platform=='harmony':
 for repo,sha,prefix in [('SDL','eec85ef0cb0a608378b7042d780343dc5a973e5d','SDL'),('sdl2-compat','0cc83e9ad87e0f7881914862661da24c8c457eef','sdl2-compat')]:
  download(f'https://codeload.github.com/libsdl-org/{repo}/zip/{sha}',f'{prefix}-{sha}',f'{prefix}-{sha}.zip')
if not (args.assets/'RESOURCE.RES').is_file():raise SystemExit('A complete local asset folder is required (--assets PATH).')
target=ROOT/'build/mobile-assets/assets'
target.mkdir(parents=True,exist_ok=True)
# Copy only runtime files, never source, scripts, saves or credentials.
for name in ['RESOURCE.RES','_inmm.ini']:
 if (args.assets/name).exists():shutil.copy2(args.assets/name,target/name)
for name in ['RESOURCE','bgm','overrides']:
 shutil.copytree(args.assets/name,target/name,dirs_exist_ok=True)
lines=[]
for file in sorted(target.rglob('*')):
 if file.is_file() and file.name!='manifest.txt':lines.append(f'{hashlib.sha256(file.read_bytes()).hexdigest()} {file.stat().st_size} {file.relative_to(target).as_posix()}')
(target/'manifest.txt').write_bytes(('\n'.join(lines)+'\n').encode())
licenses=ROOT/'build/mobile-assets/licenses';licenses.mkdir(exist_ok=True)
shutil.copy2(ROOT/'LICENSE',licenses/'SHIN-GPL-3.0.txt')
for name,folder in [('SDL2','SDL2-2.30.11'),('SDL2_mixer','SDL2_mixer-2.8.1')]:shutil.copy2(deps/folder/'LICENSE.txt',licenses/f'{name}.txt')
decoder=(ROOT/'src/third_party/dr_flac.h').read_text(encoding='utf-8');i=decoder.rfind('ALTERNATIVE A');(licenses/'dr_flac.txt').write_text(decoder[i:] if i>=0 else 'dr_flac: public domain or MIT-0',encoding='utf-8')
(licenses/'NOTICE.txt').write_text('SHIN reconstruction: GPL-3.0. GPU xBRZ shader: libretro glsl-shaders/xbrz/shaders/xbrz-freescale.glsl (original notices retained in source). Original assets are not relicensed. Corresponding source project: https://github.com/lilmik/shin-rebuild',encoding='utf-8')
if args.platform=='harmony':
 shutil.copytree(target,ROOT/'platforms/harmony/entry/src/main/resources/rawfile/assets',dirs_exist_ok=True)
 shutil.copytree(licenses,ROOT/'platforms/harmony/entry/src/main/resources/rawfile/licenses',dirs_exist_ok=True)
 for name,folder in [('SDL3','SDL-eec85ef0cb0a608378b7042d780343dc5a973e5d'),('sdl2-compat','sdl2-compat-0cc83e9ad87e0f7881914862661da24c8c457eef')]:shutil.copy2(deps/folder/'LICENSE.txt',ROOT/'platforms/harmony/entry/src/main/resources/rawfile/licenses'/f'{name}.txt')
print(f'{args.platform}: {len(lines)} runtime assets staged; source is excluded.')
