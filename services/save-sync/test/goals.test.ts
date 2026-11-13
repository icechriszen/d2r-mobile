import test from 'node:test';import assert from 'node:assert/strict';
import {environment,call,id} from './helpers';import {sha} from '../src/index';
const json=async(r:Response):Promise<any>=>r.json();
const doc=async()=>({schema:1,game:'3.3.94012',catalog:1,profile:await sha('1:3:0:hero'),character:{name:'hero',classId:1,mode:3,hardcore:false},route:'sorceress-fire-orb',stage:0,reminders:true,goals:[{id:'stealth',done:false}]});
test('goals are isolated from saves, authenticated, idempotent and versioned',async()=>{
 const {env,token,bucket}=await environment(),document=await doc(),path='/v1/goals/'+document.profile;
 assert.equal((await call(env,'invalid','GET',path)).status,401);
 const op={operation:id(),base:null,document};const first=await call(env,token,'POST',path+'/commit',op);assert.equal(first.status,201);const rev=(await json(first)).revision;
 assert.equal((await call(env,token,'POST',path+'/commit',op)).status,200);
 assert.equal((await call(env,token,'POST',path+'/commit',{...op,document:{...document,stage:1}})).status,409);
 assert.equal(bucket.objects.has('v1/index.json'),false);assert.equal((await json(await call(env,token,'GET','/v1/status'))).head,null);
 assert.equal((await json(await call(env,token,'GET',path))).head.id,rev.id);
});
test('two offline goal edits conflict; stale choice fails and explicit resolution preserves both',async()=>{
 const {env,token}=await environment(),document=await doc(),path='/v1/goals/'+document.profile;
 const a={operation:id(),base:null,document};const b={operation:id(),base:null,document:{...document,stage:1}};
 const responses=await Promise.all([call(env,token,'POST',path+'/commit',a),call(env,token,'POST',path+'/commit',b)]);assert.deepEqual(responses.map(r=>r.status).sort(),[201,409]);
 const state=await json(await call(env,token,'GET',path));assert.equal(state.conflicts.length,1);
 assert.equal((await call(env,token,'POST',path+'/resolve',{operation:id(),base:null,document})).status,409);
 const chosen=state.conflicts[0];assert.equal((await call(env,token,'POST',path+'/resolve',{operation:id(),base:state.head.id,document:chosen.document,resolves:[chosen.id]})).status,201);
 const history=await json(await call(env,token,'GET',path+'/history'));assert.equal(history.conflicts.length,0);assert(history.items.some((r:any)=>r.id===chosen.id));assert(history.items.some((r:any)=>r.id===state.head.id));
});
test('reject unknown schema, foreign class, duplicate IDs, secret fields and mismatched character identity',async()=>{
 const {env,token}=await environment(),document=await doc(),path='/v1/goals/'+document.profile;
 for(const change of [{schema:2},{route:'warlock-demons'},{goals:[...document.goals,...document.goals]},{token:'must-not-be-stored'},{character:{...document.character,name:'../hero'}},{goals:[{id:'unknown',done:false}]}])assert.equal((await call(env,token,'POST',path+'/commit',{operation:id(),base:null,document:{...document,...change}})).status,422);
});
