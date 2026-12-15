"""Assemble a local macOS Universal app with locally owned game assets.
Legacy helper for unsigned asset directories. Modern CI bundles are complete.
"""
import argparse,io,json,stat,struct,zipfile,hashlib
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--artifact',type=Path,required=True);p.add_argument('--assets',type=Path,required=True);p.add_argument('--source',type=Path,required=True);p.add_argument('--output',type=Path,required=True);args=p.parse_args()
outer=zipfile.ZipFile(args.artifact)
if not any('.app/Contents/MacOS/SHIN' in n for n in outer.namelist()):
 candidates=[n for n in outer.namelist() if n.endswith('.zip')]
 if len(candidates)!=1:raise ValueError('Expected one macOS application archive')
 appzip=zipfile.ZipFile(io.BytesIO(outer.read(candidates[0])))
else:appzip=outer
exe=next(n for n in appzip.namelist() if n.endswith('.app/Contents/MacOS/SHIN'))
data=appzip.read(exe);magic,count=struct.unpack_from('>II',data)
if magic not in (0xcafebabe,0xcafebabf) or count>16:raise ValueError('Expected universal Mach-O')
arch=[]
for i in range(count):
 if magic==0xcafebabe:cpu,sub,offset,size,align=struct.unpack_from('>IIIII',data,8+i*20)
 else:cpu,sub,offset,size,align,reserved=struct.unpack_from('>IIQQII',data,8+i*32)
 if offset+size>len(data) or data[offset:offset+4]!=b'\xcf\xfa\xed\xfe':raise ValueError('Invalid Mach-O slice')
 if struct.unpack_from('<I',data,offset+4)[0]!=cpu:raise ValueError('Slice architecture mismatch')
 arch.append(cpu)
if not {0x01000007,0x0100000c}.issubset(arch):raise ValueError('Both Intel and Apple Silicon required')
app=exe.split('/Contents/')[0];prefix=app+'/Contents/Resources/assets/'
if prefix+"RESOURCE.RES" in appzip.namelist():
 raise SystemExit("Assets already bundled. Use the signed CI application directly.")
readme="""macOS Universal 0.3.36 — 蜡笔小新1-重构版
已验证同时包含 arm64 与 x86_64。解压后运行 SHIN.app，macOS 11.0及以上。
随包提供运行素材，源码许可不涵盖游戏素材。
应用采用临时本地签名，未进行Developer ID签名和Apple公证，首次运行可能需要在系统设置中允许。
F10切换显示效果，F11全屏，方向键/空格/Enter操作，F6退出小游戏。部分Mac键盘需要Fn。
命令行调试：SHIN.app/Contents/MacOS/SHIN --fresh-start --boss-stage 7
保存和日志位于SDL的用户应用数据目录（通常~/Library/Application Support/libaichuan/shin-rebuild/）。
已在GitHub Actions完成双架构构建、lipo校验、二进制签名验证和--help启动检查。尚未在真实Intel/Apple Silicon Mac上完整运行关卡或验证声画。
包内不附带源码；许可证保留在应用内部，游戏原版素材不受源码GPL许可证重新授权。
"""
manifest={'architectures':['x86_64','arm64'],'executable_sha256':hashlib.sha256(data).hexdigest(),'assets_archive_sha256':hashlib.sha256((args.assets/'RESOURCE.RES').read_bytes()).hexdigest(),'runtime_assets_included':True}
def add(z,name,content):
 info=zipfile.ZipInfo(name);info.create_system=3;info.external_attr=(stat.S_IFREG|0o644)<<16;info.compress_type=zipfile.ZIP_DEFLATED;z.writestr(info,content)
with zipfile.ZipFile(args.output,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=1) as z:
 for info in appzip.infolist():
  if info.filename==prefix+'README.txt':continue
  z.writestr(info,appzip.read(info.filename))
 for file in args.assets.rglob('*'):
  if file.is_file():add(z,prefix+file.relative_to(args.assets).as_posix(),file.read_bytes())
 add(z,'README_中文.txt',readme.encode('utf-8'));add(z,'BUILD_MANIFEST.json',json.dumps(manifest,indent=2).encode())
print(json.dumps(manifest));print(args.output)
