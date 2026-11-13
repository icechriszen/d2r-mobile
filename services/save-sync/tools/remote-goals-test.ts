/* Live protocol test: only writes a fresh, randomly named goal profile on the
 * explicitly pinned test Worker. Never commits, restores or uploads game saves. */
import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
import {createHash,randomBytes} from 'node:crypto';
const c=JSON.parse(await readFile(process.argv[2],'utf8'));
const origin=process.env.DM_TEST_WORKER_ORIGIN;
assert.ok(origin && new URL(origin).protocol==='https:' && new URL(origin).origin===origin);
assert.equal(c.test,true);assert.equal(c.url,origin);
const id=()=>randomBytes(16).toString('hex');
const name='GoalTest'+randomBytes(6).toString('hex');
const profile=createHash('sha256').update('1:3:0:'+name.toLowerCase()).digest('hex');
const path='/v1/goals/'+profile;
const doc={schema:1,game:'3.3.94012',catalog:1,profile,character:{name,classId:1,mode:3,hardcore:false},route:'sorceress-fire-orb',stage:0,reminders:true,goals:[{id:'stealth',done:false}]};
async function call(route:string,method='GET',body?:unknown,token=c.token){
 const r=await fetch(c.url+route,{method,signal:AbortSignal.timeout(30000),headers:{Authorization:'Bearer '+token,'Content-Type':'application/json'},body:body===undefined?undefined:JSON.stringify(body)});
 return {status:r.status,body:await r.json() as any};
}
assert.equal((await call(path,'GET',undefined,'invalid')).status,401);
assert.equal((await call(path)).body.head,null);
const ops=[{operation:id(),base:null,document:doc},{operation:id(),base:null,document:{...doc,stage:1}}];
const results=await Promise.all(ops.map(b=>call(path+'/commit','POST',b)));
assert.deepEqual(results.map(r=>r.status).sort(),[201,409]);
const winner=results.findIndex(r=>r.status===201),loser=1-winner;
assert.equal((await call(path+'/commit','POST',ops[winner])).status,200);
assert.equal((await call(path+'/commit','POST',ops[loser])).body.conflict.id,results[loser].body.conflict.id);
assert.equal((await call(path+'/commit','POST',{...ops[winner],document:{...doc,stage:3}})).status,409);
const state=(await call(path)).body;assert.equal(state.conflicts.length,1);
assert.equal((await call(path+'/resolve','POST',{operation:id(),base:null,document:doc})).status,409);
assert.equal((await call(path+'/resolve','POST',{operation:id(),base:state.head.id,document:state.conflicts[0].document,resolves:[state.conflicts[0].id]})).status,201);
const history=(await call(path+'/history')).body;
assert.equal(history.conflicts.length,0);assert.equal(history.items.length,3);
assert.ok(history.items.some((r:any)=>r.id===state.head.id));assert.ok(history.items.some((r:any)=>r.id===state.conflicts[0].id));
assert.equal((await call(path+'/commit','POST',{operation:id(),base:history.items[0].id,document:{...doc,schema:2}})).status,422);
console.log(JSON.stringify({result:'PASS',profile,checks:['authentication','concurrent real-R2 CAS','response-loss replay','conflict replay','operation reuse rejection','stale confirmation rejection','explicit resolution','both originals in history','unknown format rejection'],writes:'v1/goals/'+profile+'/index.json'},null,2));
