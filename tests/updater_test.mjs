import assert from 'node:assert/strict';
import {APP_OUTPUT,LOADER_PORT} from '../vendor/melodee/web/installer/fm1ota.js';
for(const engine of ['Animate','Void-Seed','FMMI','MonoMI','SynDRM','Tape-Deck','HexR']){
 const port='TLBX-1 '+engine+' SMK37';
 assert(APP_OUTPUT.test(port));
 assert(!APP_OUTPUT.test(port+' Update'));
 assert(LOADER_PORT.test(port+' Update'));
}
assert(!APP_OUTPUT.test('Unrelated MIDI'));
assert(!LOADER_PORT.test('TLBX-1 HexR SMK37'));
console.log('HexR updater port filters passed');
if(process.argv.includes('--package')){
 const {readFile}=await import('node:fs/promises');
 const {parsePackage}=await import('../vendor/melodee/web/installer/smk37-update.js');
 const meta=JSON.parse(await readFile(new URL('../web/update-release.json',import.meta.url)));
 const bytes=new Uint8Array(await readFile(new URL('../build/smk/hexr-update.bin',import.meta.url)));
 const pkg=await parsePackage(bytes,meta.sha256);
 assert.equal(pkg.product,'SMK-37_988');
 const {version}=JSON.parse(await readFile(new URL('../package.json',import.meta.url)));
 assert.equal(pkg.version,'HexR '+version);
 assert.equal(pkg.format,2);
 assert.equal(bytes.length,meta.bytes);
 bytes[2048]^=1;
 await assert.rejects(parsePackage(bytes,meta.sha256),/checksum/);
 console.log('Verified portable packet and corrupt payload rejection');
}
