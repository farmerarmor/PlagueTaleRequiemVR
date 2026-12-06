"""Build an allowlisted Windows release from this checkout's compiled binaries."""
from pathlib import Path
import argparse,configparser,hashlib,json,re,struct,subprocess,zipfile
ap=argparse.ArgumentParser();ap.add_argument('--version',default='0.1.0');ap.add_argument('--build-dir',type=Path);ap.add_argument('--output-dir',type=Path);args=ap.parse_args()
if not re.fullmatch(r'\d+\.\d+\.\d+(?:-[A-Za-z0-9.]+)?',args.version):raise SystemExit('Invalid version')
root=Path(__file__).resolve().parents[1];build=(args.build_dir or root/'build').resolve();dist=(args.output_dir or root/'dist').resolve();stem='PlagueTaleRequiemVR-'+args.version+'-win64';stage=dist/stem;stage.mkdir(parents=True,exist_ok=True)
def sha(data):return hashlib.sha256(data).hexdigest()
def exports(data):
 pe=struct.unpack_from('<I',data,0x3c)[0]
 assert data[:2]==b'MZ' and data[pe:pe+4]==b'PE\0\0','Invalid PE'
 machine,count=struct.unpack_from('<HH',data,pe+4);opt=pe+24;size=struct.unpack_from('<H',data,pe+20)[0]
 assert machine==0x8664 and struct.unpack_from('<H',data,opt)[0]==0x20b,'x64 required'
 sections=[struct.unpack_from('<IIII',data,opt+size+i*40+8) for i in range(count)]
 def raw(rva):
  for virtual,address,n,offset in sections:
   if address<=rva<address+max(virtual,n):return offset+rva-address
  if rva<struct.unpack_from('<I',data,opt+60)[0]:return rva
  raise ValueError('PE RVA outside sections')
 def string(rva):
  at=raw(rva);end=data.index(b'\0',at,at+512);return data[at:end].decode('ascii')
 directory=struct.unpack_from('<I',data,opt+112)[0]
 if not directory:return set()
 table=raw(directory);n,names=struct.unpack_from('<II',data,table+24)[0],struct.unpack_from('<I',data,table+32)[0]
 assert n<4096
 return {string(struct.unpack_from('<I',data,raw(names)+4*i)[0]) for i in range(n)}
def no_local_paths(data,name):
 for local in (root, root.parent, build, Path.home()):
  for fragment in (str(local), str(local).replace('\\','/')):
   assert fragment.encode() not in data and fragment.encode('utf-16le') not in data,'Local workspace path in '+name
 # CodeView PDB references must contain a filename, not a local directory.
 for match in re.finditer(b'RSDS',data):
  at=match.start()+24
  if at<len(data):
   path=data[at:data.find(b'\0',at)]
   if path.endswith(b'.pdb'):assert b'\\' not in path and b'/' not in path,'Absolute PDB reference in '+name
sources={
 'RequiemVRFirstPerson214.dll':build/'bin/RequiemVRFirstPerson214.dll',
 'RequiemVRHunter158.dll':build/'bin/RequiemVRHunter158.dll',
 'RequiemVRBootstrap.dll':build/'bin/RequiemVRBootstrap88.dll',
 'RequiemVRLauncher.exe':build/'bin/RequiemVRLauncher215.exe',
 'RequiemVR.ini':root/'package/RequiemVR.ini',
 'RequiemVR-README.md':root/'README.md',
 'RequiemVR-Licenses/Project-LICENSE.txt':root/'LICENSE',
 'RequiemVR-Licenses/MinHook-LICENSE.txt':root/'vendor/minhook/LICENSE.txt',
 'RequiemVR-Licenses/OpenXR-Loader-LICENSE.txt':root/'vendor/openxr-sdk/LICENSE',
 'RequiemVR-Licenses/THIRD_PARTY.md':root/'THIRD_PARTY.md'}
payload={name:path.read_bytes() for name,path in sources.items()};payload['shader-hunter-held.txt']=b''
for name,required in [('RequiemVRFirstPerson214.dll',{'RequiemVRState','RequiemRequestStop'}),('RequiemVRHunter158.dll',{'RequiemVRState','RequiemRequestStop'}),('RequiemVRBootstrap.dll',{'RequiemBootstrapInfo'})]:
 assert required<=exports(payload[name]),'Missing exported protocol in '+name
for name in payload:
 if name.endswith(('.dll','.exe')):exports(payload[name]);no_local_paths(payload[name],name)
config=configparser.ConfigParser();config.read_string(payload['RequiemVR.ini'].decode('utf-8-sig'))
for section,key,value in [('Effects','DisableMistParticles','1'),('Debug','ShaderHunter','0'),('Camera','BodyFollowsHead','0'),('Startup','AutoStartVR','1'),('Rendering','EnableDLSS','1'),('Rendering','UseHeadsetResolution','1'),('Performance','EventFrameWake','1')]:assert config.get(section,key)==value,(section,key)
assert not config.has_section('Diagnostics') and not config.has_option('Performance','CachedDrawState')
r=subprocess.run(['git','-c','safe.directory='+str(root),'-C',str(root),'rev-parse','HEAD'],capture_output=True,text=True)
revision=r.stdout.strip() if r.returncode==0 else 'uncommitted'
lock=json.loads((root/'dependencies.json').read_text());payload['RequiemVR-BUILD.json']=(json.dumps({'version':args.version,'source_commit':revision,'openxr_revision':lock['openxr']['commit'],'supported_game_sha256':'B01CFED8348A46F83EE1B818D686014FD369A9635FD97691BA4545ED5D798B57','production':'Core214 / launcher215; marked mist disabled by default'},indent=2)+'\n').encode()
files={name:sha(data) for name,data in payload.items()};payload['RequiemVR-SHA256.txt']=''.join(f'{value}  {name}\n' for name,value in sorted(files.items())).encode('ascii')
existing={f.relative_to(stage).as_posix() for f in stage.rglob('*') if f.is_file()};assert existing-{'RequiemVRLauncher.log'}<=set(payload),'Unexpected file in release stage'
for name,data in payload.items():f=stage/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(data)
archive=dist/(stem+'.zip')
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for name,data in sorted(payload.items()):z.writestr(name,data)
with zipfile.ZipFile(archive) as z:
 assert set(z.namelist())==set(payload)
 for name,data in payload.items():assert z.read(name)==data
checksum=sha(archive.read_bytes());(dist/(archive.name+'.sha256')).write_text(checksum+'  '+archive.name+'\n',encoding='ascii')
report={'archive':archive.name,'sha256':checksum,'source_commit':revision,'members':len(payload),'files':files,'exports_checked':True,'defaults_checked':True,'local_paths_checked':True,'zip_checked':True};(dist/'release-verification.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print(json.dumps({key:report[key] for key in ('archive','sha256','source_commit','members','zip_checked')},indent=2))
