from pathlib import Path
import hashlib,json,sys,zipfile,subprocess
src=Path(__file__).resolve().parents[1]
if len(sys.argv)!=3:raise SystemExit("Usage: python Package.py BUILD_DIR NEW_PACKAGE_DIR")
build,out=map(lambda x:Path(x).resolve(),sys.argv[1:])
def sha(b):return hashlib.sha256(b).hexdigest()
inputs={'soh.exe':build/'runtime/soh.exe','soh.o2r':build/'soh/soh.o2r'}
subprocess.run(['cmake','-DBINARY='+str(inputs['soh.exe']),'-DEXPECT=Public','-P',str(src/'soh/CMake/VerifyMoPolicy.cmake')],check=True)
if (build/'soh/MoBuildPolicy.txt').read_text()!='Public':raise ValueError('Public build required')
for n in ['README.md' ,'INSTALL.md','RELEASE-NOTES.md','CREDITS.md','KNOWN-ISSUES.md','UPGRADE.md','FEATURES.md','TROUBLESHOOTING.md','CHANGELOG.md']:
 inputs[n]=src/n
for n,h in json.loads((src/'build-support/notice-files.json').read_text()).items():
 p=src/'Notices'/n
 if p.parent!=src/'Notices' or sha(p.read_bytes())!=h:raise ValueError(n)
 inputs['Notices/'+n]=p
if any(p.is_symlink() or not p.is_file() for p in inputs.values()):raise ValueError('Missing or linked input')
if len(set(n.casefold() for n in inputs))!=len(inputs):raise ValueError('Name collision')
with zipfile.ZipFile(inputs['soh.o2r']) as z:
 if any("fipps" in n.lower() or "Dungeon Appears" in n for n in z.namelist()):raise ValueError("Unexpected private resource")
 if z.testzip() or len(z.namelist())!=1146 or 'fonts/PressStart2P-Regular.ttf' not in z.namelist():raise ValueError('Unexpected port archive')
out.mkdir(parents=True,exist_ok=False)
name='Mos-Custom-SoH-v0.5.0-Beta-Windows-x64.zip'
with zipfile.ZipFile(out/name,'x') as z:
 for n,p in sorted(inputs.items()):
  info=zipfile.ZipInfo(n,(2026,12,19,0,0,0))
  info.create_system=0
  z.writestr(info,p.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
with zipfile.ZipFile(out/name) as z:
 if any("fipps" in n.lower() or "Dungeon Appears" in n for n in z.namelist()):raise ValueError("Unexpected private resource")
 if z.testzip() or z.namelist()!=sorted(inputs) or any(z.read(n)!=p.read_bytes() for n,p in inputs.items()):raise ValueError('Package verification failed')
line=sha((out/name).read_bytes())+'  '+name
(out/'SHA256SUMS.txt').write_bytes((line+'\n').encode('ascii'))
print(line)
