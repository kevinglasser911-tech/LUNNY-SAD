'use strict';
const fs=require('node:fs'),assert=require('node:assert/strict');
const source=fs.readFileSync(process.argv[2],'utf8');
const start=source.indexOf('function versionParts('),end=source.indexOf("$('upload').onclick=",start);
assert.ok(start>=0&&end>start,'OTA script exists');
const fragment=source.slice(start,end);
const base='https://kevinglasser911-tech.github.io/LUNNY-SAD/';
const nodes={check:{},release:{},releaseBin:{style:{},removeAttribute(k){delete this[k]}}};
let data;
const manifest=v=>({version:v,builds:[{chipFamily:'ESP8266',parts:[{path:'firmware/lunny-sad-esp8266.bin',offset:0}]}]});
const load=new Function('$','fetch','AbortController','setTimeout','clearTimeout','controls','currentVersion',fragment+';return {versionedBin,compareVersion}');
const makeApi=version=>load(id=>nodes[id],async url=>{assert.equal(url,base+'manifest.json');return {ok:true,json:async()=>data}},AbortController,setTimeout,clearTimeout,()=>{},version);
const api=makeApi('19.0.3 beta');
async function main(){
 assert.equal(api.versionedBin('19.0.4 beta'),'lunny-sad-esp8266-v19.0.4-beta.bin');
 assert.equal(api.versionedBin('20.0'),'lunny-sad-esp8266-v20.0.bin');
 assert.equal(api.versionedBin('../bad'),null);
 for(const [version,name] of [['19.0.4 beta','lunny-sad-esp8266-v19.0.4-beta.bin'],['20.0','lunny-sad-esp8266-v20.0.bin']]){
  data=manifest(version);await nodes.check.onclick();assert.equal(nodes.releaseBin.href,base+'firmware/'+name);assert.equal(nodes.releaseBin.download,name);assert.equal(nodes.releaseBin.hidden,false);
 }
 data=manifest('19.0.3 beta');await nodes.check.onclick();assert.equal(nodes.releaseBin.hidden,true);assert.equal(nodes.releaseBin.href,undefined);
 data=manifest('20.0');data.builds[0].parts[0].path='bad.bin';await nodes.check.onclick();assert.equal(nodes.releaseBin.hidden,true);
 const beta=makeApi('19.0.9-beta');
 data=manifest('19.0.9');await nodes.check.onclick();
 assert.equal(beta.compareVersion('19.0.9','19.0.9-beta'),1);
 assert.equal(nodes.release.textContent,'Доступна новая версия · 19.0.9');
 assert.equal(nodes.releaseBin.download,'lunny-sad-esp8266-v19.0.9.bin');
 const stable=makeApi('19.0.9');await nodes.check.onclick();
 assert.equal(stable.compareVersion('19.0.9','19.0.9'),0);
 assert.equal(nodes.release.textContent,'У вас актуальная версия · 19.0.9');
 assert.equal(nodes.releaseBin.hidden,true);assert.equal(nodes.releaseBin.href,undefined);
 data=manifest('19.0.9 beta');await nodes.check.onclick();
 assert.equal(nodes.release.textContent,'На сайте более ранняя версия · 19.0.9 beta');
 assert.equal(nodes.releaseBin.hidden,true);
 const current=makeApi('19.0.10');data=manifest('19.0.10');await nodes.check.onclick();
 assert.equal(nodes.release.textContent,'У вас актуальная версия · 19.0.10');assert.equal(nodes.releaseBin.hidden,true);
 const previous=makeApi('19.0.9');await nodes.check.onclick();
 assert.equal(previous.compareVersion('19.0.10','19.0.9'),1);
 assert.equal(nodes.releaseBin.download,'lunny-sad-esp8266-v19.0.10.bin');
 console.log('OTA download names, beta-to-stable migration, current stable and no downgrade passed.');
}
main().catch(e=>{console.error(e);process.exitCode=1});
