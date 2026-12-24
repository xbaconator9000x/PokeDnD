set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
cp *.js fixture.cjs bundle.cjs shell.html android/* "$work/"
cd "$work"
node fixture.cjs
node bundle.cjs
mkdir assets classes
cp PokeDnD-NPC-Workshop.html assets/index.html
cat >>assets/index.html <<'JS'
<script>
window.addEventListener('load',()=>setTimeout(()=>{
console.log('Workshop opened with '+saved.members.length+' NPCs')
if(!saved.members.length){
 $('save').click()
 const b=canvas.getBoundingClientRect()
 canvas.dispatchEvent(new MouseEvent('click',{clientX:b.left+42,clientY:b.top+60}))
 if(project().actors.length!==1)throw Error('placement failed')
 if(!JSON.parse(localStorage.getItem(storeKey)).world.Practice)throw Error('storage failed')
 console.log('NPC_SAVED')
}else{
 $('roster').click()
 if(project().actors.length!==1)throw Error('lost actor')
 if(project().npcs[0].npc.frames.length!==16)throw Error('lost sprite')
 if(!sceneHeader().includes('ROWAN'))throw Error('missing header')
 console.log('NPC_ANDROID_PASS')
}
},300))
</script>
JS
sdk="$ANDROID_HOME/platforms/android-35/android.jar"
export PATH="$(ls -d "$ANDROID_HOME"/build-tools/* | sort -V | tail -1):$PATH"
aapt package -f -M AndroidManifest.xml -A assets -I "$sdk" -F app.apk
javac -source 8 -target 8 -classpath "$sdk" -d classes Workshop.java
d8 --min-api 26 --lib "$sdk" --output . classes/org/pokednd/test/*.class
zip -j app.apk classes.dex
zipalign -f 4 app.apk test.apk
keytool -genkeypair -keystore test.jks -keyalg RSA -alias test -storepass testing -keypass testing -dname CN=Test
apksigner sign --ks test.jks --ks-pass pass:testing test.apk
adb install test.apk
adb logcat -c
for marker in NPC_SAVED NPC_ANDROID_PASS; do
 adb logcat -c
 adb shell am start -W -n org.pokednd.test/.Workshop
 for i in {1..30}; do
  adb logcat -d -s NPCQA:I | grep "$marker" && break
  sleep 1
 done
 adb logcat -d -s NPCQA:I AndroidRuntime:E
 adb logcat -d -s NPCQA:I | grep "$marker"
 adb shell am force-stop org.pokednd.test
done
