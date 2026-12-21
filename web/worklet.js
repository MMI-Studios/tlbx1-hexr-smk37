// SPDX-License-Identifier: GPL-3.0-only
const COUNT=6;
class HexRProcessor extends AudioWorkletProcessor {
 constructor(options){super();this.e=new WebAssembly.Instance(options.processorOptions.module,{}).exports;this.e.af_init();this.frames=0;this.port.onmessage=event=>this.command(event.data);this.port.postMessage({type:'font',data:new Uint8Array(this.e.memory.buffer,this.e.ac_display_font(),480).slice()});this.meter=0;this.port.postMessage({type:'meta',presets:Array.from({length:this.e.vf_preset_count()},(_,i)=>this.cstr(this.e.vf_preset_name(i))),labels:Array.from({length:COUNT},(_,i)=>this.label(i)),ranges:Array.from({length:COUNT},(_,i)=>[this.e.vf_meta(i,0),this.e.vf_meta(i,1),this.e.vf_meta(i,2)?1:0])});this.snapshot();}
 label(p){let a=this.e.vf_label(p),s='';const m=new Uint8Array(this.e.memory.buffer);while(m[a])s+=String.fromCharCode(m[a++]);return s;}
 cstr(a){let s='';const m=new Uint8Array(this.e.memory.buffer);while(m[a])s+=String.fromCharCode(m[a++]);return s;}
 project(){
  const e=this.e;
  return {format:'hexr',version:1,bytes:Array.from(new Uint8Array(e.memory.buffer,e.hx_project(),e.hx_project_size()))};
 }
 command(c){const e=this.e;try{const[type,...a]=c;if(type==='setting')e.vf_set_setting(...a);else if(type==='param')e.vf_set(...a);else if(type==='preset')e.af_patch_load(a[0]);else if(type==='patch-save')e.af_patch_save(a[0]);else if(type==='patch-slots')a[0].forEach((mask,bank)=>e.af_patch_slots_bank(bank,mask));else if(type==='patch-result'){if(e.af_patch_pending()&&e.af_patch_request_id()===a[0]){const bytes=a[2];let ok=!!a[1];if(bytes){if(!(bytes instanceof Uint8Array)||bytes.length>2304)ok=false;else new Uint8Array(e.memory.buffer,e.af_patch_buffer(),bytes.length).set(bytes);}e.af_patch_complete(a[0],ok?1:0,bytes?.length||0);}}else if(['button','pad','key','encoder','fader','wheel','midi'].includes(type))e['af_'+type](...a);else if(type==='sustain')e.af_midi(0xb0,64,a[0]?127:0);else if(type==='panic')e.af_release();else if(type==='save')this.port.postMessage({type:'project',data:this.project()});else if(type==='load'){if(e.af_patch_pending())throw Error('Wait for patch storage to finish before importing.');let p=a[0];
  if(p?.format!=='hexr'||p.version!==1||!Array.isArray(p.bytes)||p.bytes.length!==e.hx_project_size()||
     !Array.from(p.bytes).every(b=>Number.isInteger(b)&&b>=0&&b<=255))throw Error('Invalid HexR project');
  new Uint8Array(e.memory.buffer,e.hx_project(),p.bytes.length).set(p.bytes);
  if(!e.hx_import())throw Error('Invalid pattern or song');
 }this.snapshot();}catch(error){this.port.postMessage({type:'error',error:String(error)});}}
 snapshot(){const e=this.e;this.patchRequest();e.af_draw();const view=e.af_control_get(0);
 const labels=({0:['SAMPLE','LEVEL','ATTACK','DECAY','RELEASE','CUTOFF','TUNE','CHANNEL'],
 1:e.af_control_get(3)||e.af_control_get(11)?['NOTE','INST','VEL','PAN','FX1','VALUE','FX2','VALUE']:['CHANNEL','ROW','INST','PATTERN','TEMPO','SONG','LENGTH','PLAY PAT'],
 3:[['MASTER'],['TEMPO'],['PATTERN','SONG','LENGTH','ORDER','PLAY PAT'],['MIDI OUT','EXT CLOCK']][e.af_control_get(6)],
 4:['DRIVE','CHORUS','DELAY','REVERB','LEVEL','PAN'],6:['CH1','CH2','CH3','CH4'],
 })[view]||[];
 this.port.postMessage({type:'state',state:{sim:{recording:!!e.af_control_get(7),patchDirty:e.af_patch_dirty(),patchStatus:e.af_patch_status(),patchSelection:e.af_patch_selection(),master:e.vf_setting(5),hold:e.vf_setting(1),preset:e.vf_preset_loaded(),params:Array.from({length:COUNT},(_,i)=>e.vf_get(i))},ui:{view,step_page:e.af_control_get(2),shift:e.af_control_get(3),lane:0},playing:!!e.af_control_get(4),position:e.af_control_get(5),display:new Uint8Array(e.memory.buffer,e.ac_display_data(),e.ac_display_count()*56).slice(),padLights:e.af_pad_lights(0),buttonLights:e.af_button_lights(),visual:new Int16Array(e.memory.buffer,e.af_visual_data(),256).slice(),spectrum:new Uint16Array(e.memory.buffer,e.af_visual_bins(),32).slice(),knobLabels:labels,faderLabels:['CH1','CH2','CH3','CH4'],faderValues:[0,1,2,3].map(i=>e.af_control_get(13+i)*1.27),fadersEnabled:true}});}
 patchRequest(){
  const e=this.e,op=e.af_patch_pending(),id=e.af_patch_request_id();
  if(!op||id===this.patchRequestId)return;
  this.patchRequestId=id;
  this.port.postMessage({type:'patch-storage',id,op,slot:e.af_patch_slot(),data:op===2?new Uint8Array(e.memory.buffer,e.af_patch_buffer(),e.af_patch_bytes()).slice():null});
 }
 process(_in,outputs){const out=outputs[0];this.e.af_render(out[0].length);const data=new Float32Array(this.e.memory.buffer,this.e.af_output(),out[0].length*2);for(let i=0;i<out[0].length;i++){out[0][i]=data[i*2];if(out[1])out[1][i]=data[i*2+1];}for(let i=0;i<out[0].length*2;i++)this.meter+=data[i]*data[i];this.frames+=out[0].length;if(this.frames>=2205){this.port.postMessage({type:'meter',rms:Math.sqrt(this.meter/(this.frames*2))});this.meter=0;this.frames=0;this.snapshot();}return true;}
}
registerProcessor('hexr',HexRProcessor);
