"""android_apk.py: GunRun.apk, the Android app of Metal Slug 1, 2 and X (android/), from the libraries games12/build.py makes with SLUG_TARGET=android
(slug-private/android-arm64/out/libmslug.so, libmslug2.so, libmslugx.so: those that are there) and SDL 2's own (slug-private/sdk/android/SDL2: lib/libSDL2.so, and java/: SDL's Java files,
android-project/app/src/main/java of the same SDL release).

    SLUG_ANDROID_HOME=<Android SDK> python tools/android_apk.py [--out FILE]

It needs a JDK (javac, keytool) and the SDK's build-tools (aapt2, d8, zipalign, apksigner) and a platforms/android-NN folder. Signed with a key
of its own (slug-private/android-debug.keystore, made the first time). The app asks for the player's own sets
as it starts (android/src/local/gunrun/LauncherActivity.java). A library with the translated code is made from the player's ROMs: an APK with it
is for that player alone. Without it is only 1 (SLUG_INTERPRETED=1, games12/build.py)."""
import argparse,os,shutil,subprocess,sys,zipfile
from pathlib import Path
H=Path(__file__).resolve().parent;S=H.parent
sys.path.insert(0,str(H));os.environ.setdefault('SLUG_TARGET','android')
import slugbuild as B
A=S/'android';SDKDIR=B.X.folder(B.P);WORK=B.MADE/'apk'
def run(*c,**k):subprocess.run([str(x) for x in c],check=True,**k)
def newest(folder):return sorted(folder.iterdir(),key=lambda p:[int(x) if x.isdigit() else x for x in p.name.replace('-','.').split('.')])[-1]
def main():
    a=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter);a.add_argument('--out');a=a.parse_args()
    home=Path(os.environ.get('SLUG_ANDROID_HOME') or os.environ.get('ANDROID_HOME') or os.environ.get('ANDROID_SDK_ROOT') or sys.exit('SLUG_ANDROID_HOME: the Android SDK'))
    tools=newest(home/'build-tools');jar=newest(home/'platforms')/'android.jar'
    games=[f for f in(B.OUT/f'lib{g}.so' for g in('mslug','mslug2','mslugx')) if f.exists()] or sys.exit(f'no game in {B.OUT}: games12/build.py makes them');sdl=SDKDIR/'SDL2/lib/libSDL2.so';java=SDKDIR/'SDL2/java'
    for f in(sdl,java,jar):
        if not f.exists():sys.exit(f'missing: {f}')
    if WORK.exists():shutil.rmtree(WORK)
    (WORK/'classes').mkdir(parents=True);(WORK/'res/mipmap').mkdir(parents=True)
    # The icon: GunRun's logo on a dark square
    from PIL import Image
    logo=Image.open(S/'docs/logo.png').convert('RGBA');logo.thumbnail((176,176));icon=Image.new('RGBA',(192,192),(20,18,16,255))
    icon.alpha_composite(logo,((192-logo.width)//2,(192-logo.height)//2));icon.save(WORK/'res/mipmap/icon.png')
    shutil.copytree(A/'res',WORK/'res',dirs_exist_ok=True)
    base=WORK/'base.apk';run(tools/'aapt2','compile','--dir',WORK/'res','-o',WORK/'res.zip')
    run(tools/'aapt2','link','-I',jar,'--manifest',A/'AndroidManifest.xml','--java',WORK/'gen','--custom-package','local.gunrun',
        '-o',base,WORK/'res.zip','--min-sdk-version','29','--target-sdk-version','35')
    sources=[*sorted((WORK/'gen').rglob('*.java')),*sorted((A/'src').rglob('*.java')),*sorted(java.rglob('*.java'))]
    run('javac','-nowarn','-source','11','-target','11','-Xlint:-options','-encoding','UTF-8','-cp',jar,'-d',WORK/'classes',*sources)
    run(tools/'d8','--release','--min-api','29','--lib',jar,'--output',WORK,*sorted((WORK/'classes').rglob('*.class')))
    unsigned=WORK/'unsigned.apk';shutil.copy(base,unsigned)
    with zipfile.ZipFile(unsigned,'a') as z:
        z.write(WORK/'classes.dex','classes.dex')
        z.writestr('assets/games.txt',''.join(f.stem[3:]+'\n' for f in games))
        for so in(sdl,*games):z.write(so,f'lib/arm64-v8a/{so.name}',compress_type=zipfile.ZIP_STORED) # (stored and aligned: loaded from the APK as it is)
    aligned=WORK/'aligned.apk';run(tools/'zipalign','-f','-P','16','4',unsigned,aligned)
    key=B.P/'android-debug.keystore'
    if not key.exists():run('keytool','-genkeypair','-keystore',key,'-storepass','android','-keypass','android','-alias','gunrun','-keyalg','RSA','-keysize','2048','-validity','10000','-dname','CN=GunRun local build')
    out=Path(a.out) if a.out else B.OUT/'GunRun.apk'
    run(tools/'apksigner','sign','--ks',key,'--ks-pass','pass:android','--key-pass','pass:android','--out',out,aligned)
    print(f'{out}: {out.stat().st_size} bytes, '+' '.join(f.stem[3:] for f in games),flush=True)
if __name__=='__main__':main()
