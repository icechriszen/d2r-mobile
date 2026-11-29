/* Independent leveling-plan documents. Never reads or writes v1/index.json or save ZIPs. */
import type { Env } from './index';
type Device = { id: string; name: string };
export type GoalDocument = {
  schema: 1; game: '3.3.94012'; catalog: 1; profile: string;
  character: { name: string; classId: number; mode: number; hardcore: boolean };
  route: string | null; stage: number; reminders: boolean;
  goals: { id: string; done: boolean }[];
};
type Revision = { id: string; parent: string | null; device: Device; createdAt: number; document: GoalDocument };
type Index = { head: Revision | null; history: Revision[]; conflicts: Revision[];
  operations: Record<string, { fingerprint: string; revision: Omit<Revision,'document'>; conflict: boolean }> };
const LIMIT=32768, DAY=86400000;
const hex=(x:unknown,n:number):x is string=>typeof x==='string'&&new RegExp(`^[0-9a-f]{${n}}$`).test(x);
const object=(x:unknown):x is Record<string,unknown>=>!!x&&typeof x==='object'&&!Array.isArray(x);
const keys=(x:Record<string,unknown>,allowed:string[])=>Object.keys(x).length===allowed.length&&Object.keys(x).every(k=>allowed.includes(k));
const reply=(body:unknown,status=200)=>new Response(JSON.stringify(body),{status,headers:{'Content-Type':'application/json','Cache-Control':'no-store'}});
class Invalid extends Error{}
function must(ok:unknown):asserts ok {if(!ok)throw new Invalid();}
async function digest(s:string){return [...new Uint8Array(await crypto.subtle.digest('SHA-256',new TextEncoder().encode(s)))].map(x=>x.toString(16).padStart(2,'0')).join('');}
const routeClasses:Record<string,number>={'amazon-bow':0,'sorceress-fire-orb':1,'necromancer-summons':2,'paladin-holy-freeze':3,'barbarian-swords':4,'druid-summons':5,'assassin-traps':6,'warlock-demons':7};
const itemIds=new Set(['stealth','lore','spirit','steel','malice','leaf','zephyr','melody','harmony','strength','kings-grace','ancients-pledge','rhyme','smoke','vipermagi']);
export async function validateGoals(value:unknown,profile:string):Promise<GoalDocument>{
 must(object(value)&&keys(value,['schema','game','catalog','profile','character','route','stage','reminders','goals']));
 must(value.schema===1&&value.game==='3.3.94012'&&value.catalog===1&&value.profile===profile&&hex(profile,64));
 const c=value.character;
 must(object(c)&&keys(c,['name','classId','mode','hardcore']));
 must(typeof c.name==='string'&&c.name.length>0&&new TextEncoder().encode(c.name).length<=63&&!/[\x00-\x1f\x7f/\\]/.test(c.name));
 must(Number.isInteger(c.classId)&&(c.classId as number)>=0&&(c.classId as number)<8&&Number.isInteger(c.mode)&&[1,2,3].includes(c.mode as number)&&typeof c.hardcore==='boolean');
 must(c.classId!==7||c.mode===3);
 must(await digest(`${c.classId}:${c.mode}:${c.hardcore?1:0}:${c.name.normalize('NFC').toLocaleLowerCase('en-US')}`)===profile);
 must(value.route===null||(typeof value.route==='string'&&Object.hasOwn(routeClasses,value.route)&&routeClasses[value.route]===c.classId&&(c.mode as number)>1));
 must(Number.isInteger(value.stage)&&(value.stage as number)>=0&&(value.stage as number)<=3&&typeof value.reminders==='boolean');
 must(Array.isArray(value.goals)&&value.goals.length<=16);const seen=new Set<string>();
 for(const g of value.goals){must(object(g)&&keys(g,['id','done'])&&typeof g.id==='string'&&itemIds.has(g.id)&&typeof g.done==='boolean'&&!seen.has(g.id));seen.add(g.id);}
 // Normalize key order for idempotency. Character names keep their original spelling.
 return {schema:1,game:'3.3.94012',catalog:1,profile,character:{name:c.name,classId:c.classId as number,mode:c.mode as number,hardcore:c.hardcore},route:value.route as string|null,stage:value.stage as number,reminders:value.reminders,goals:value.goals.map(g=>({id:g.id,done:g.done}))};
}
async function readBody(req:Request){
 if(Number(req.headers.get('Content-Length'))>LIMIT)throw new Invalid();
 const reader=req.body?.getReader();must(reader);const parts:Uint8Array[]=[];let length=0;
 for(;;){const r=await reader.read();if(r.done)break;length+=r.value.length;if(length>LIMIT){await reader.cancel();throw new Invalid();}parts.push(r.value);}
 const bytes=new Uint8Array(length);let at=0;for(const p of parts){bytes.set(p,at);at+=p.length;}return JSON.parse(new TextDecoder('utf-8',{fatal:true}).decode(bytes));
}
export async function goalsRequest(req:Request,env:Env,device:Device):Promise<Response|null>{
 const u=new URL(req.url),m=u.pathname.match(/^\/v1\/goals\/([a-f0-9]{64})(?:\/(commit|resolve|history))?$/);if(!m)return null;
 const profile=m[1],action=m[2],key=`v1/goals/${profile}/index.json`;
 const read=async()=>{const o=await env.SAVES.get(key);return {etag:o?.etag,value:o?await o.json<Index>():{head:null,history:[],conflicts:[],operations:{}} as Index};};
 if(req.method==='GET'&&!action){const {value}=await read();return reply({schema:1,game:'3.3.94012',catalog:1,head:value.head,conflicts:value.conflicts});}
 if(req.method==='GET'&&action==='history'){
  const offset=Number(u.searchParams.get('offset')||0);if(!Number.isSafeInteger(offset)||offset<0)return reply({error:'invalid_offset'},400);
  const {value}=await read(),items=value.history.slice(offset,offset+50);return reply({items,conflicts:value.conflicts,next:offset+items.length<value.history.length?offset+items.length:null});
 }
 if(req.method!=='POST'||!['commit','resolve'].includes(action))return reply({error:'not_found'},404);
 let body:any,document:GoalDocument;
 try {body=await readBody(req);must(object(body)&&hex(body.operation,32)&&(body.base===null||hex(body.base,32)));must(Object.keys(body).every(k=>['operation','base','document','resolves'].includes(k)));document=await validateGoals(body.document,profile);must(body.resolves===undefined||(Array.isArray(body.resolves)&&body.resolves.length<=100&&body.resolves.every((x:unknown)=>hex(x,32))));}
 catch{return reply({error:'invalid_goal_document'},422);}
 const fingerprint=await digest(JSON.stringify({action,base:body.base,document,resolves:body.resolves??[]}));
 for(let attempt=0;attempt<12;attempt++){
  const {value,etag}=await read(),previous=value.operations[body.operation];
  if(previous){if(previous.fingerprint!==fingerprint)return reply({error:'operation_reused'},409);const replay={...previous.revision,document};return previous.conflict?reply({error:'conflict',conflict:replay,head:value.head},409):reply({revision:replay},200);}
  if(Object.keys(value.operations).length>=10000)return reply({error:'goal_maintenance_required'},507);
  if(action==='resolve'&&(value.head?.id??null)!==body.base)return reply({error:'head_changed',head:value.head},409);
  if(action==='resolve'&&(body.resolves??[]).some((id:string)=>!value.conflicts.some(r=>r.id===id)))return reply({error:'conflict_changed',head:value.head},409);
  const revision:Revision={id:body.operation,parent:body.base,device,createdAt:Date.now(),document};
  const conflict=(value.head?.id??null)!==body.base;
  if(conflict&&value.conflicts.length>=100)return reply({error:'too_many_unresolved_goals'},507);
  const {document:unusedDocument,...receipt}=revision;void unusedDocument;
  value.operations[body.operation]={fingerprint,revision:receipt,conflict};
  if(conflict)value.conflicts.push(revision);
  else {value.head=revision;value.history.unshift(revision);if(action==='resolve'){
    const ids=new Set(body.resolves??[]);value.history.push(...value.conflicts.filter(r=>ids.has(r.id)));value.conflicts=value.conflicts.filter(r=>!ids.has(r.id));
   }
   value.history.sort((a,b)=>b.createdAt-a.createdAt);value.history=value.history.filter((r,i)=>i<50||r.createdAt>Date.now()-30*DAY);
  }
  const result=await env.SAVES.put(key,JSON.stringify(value),{onlyIf:etag?{etagMatches:etag}:{etagDoesNotMatch:'*'},httpMetadata:{contentType:'application/json'}});
  if(result)return conflict?reply({error:'conflict',conflict:revision,head:value.head},409):reply({revision},201);
 }
 return reply({error:'busy_retry'},503);
}
