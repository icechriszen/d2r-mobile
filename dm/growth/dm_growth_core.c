#include "dm_growth_core.h"
#include <limits.h>
#include <string.h>
static const gg_skill *lookup(const gg_skill *s,size_t n,int id){for(size_t i=0;i<n;i++)if(s[i].id==id)return &s[i];return NULL;}
int gg_skill_allowed(const gg_skill *s,const gg_character *c){
 if(!s||!c||!c->valid||s->id<0||s->id>=GG_MAX_SKILLS)return GG_INVALID;
 if(s->class_id!=c->class_id)return GG_WRONG_CLASS;
 if(c->skill_points<=0)return GG_NO_POINTS;
 int learned=c->skills[s->id];if(learned<0||s->cap<=0)return GG_INVALID;
 if(learned>=s->cap)return GG_CAP;
 if(c->level<s->level+learned)return GG_LEVEL;
 for(int i=0;i<3;i++){int p=s->prerequisites[i];if(p>=GG_MAX_SKILLS)return GG_INVALID;if(p>=0&&c->skills[p]<1)return GG_PREREQUISITE;}
 if(c->add_block[s->id]>0)return c->add_block[s->id];
 return GG_OK;
}
/* Follow prerequisite edges with a visited set; bad generated data cannot recurse forever. */
static int prerequisite(const gg_skill *s,size_t n,int id,const gg_character *c,unsigned char seen[GG_MAX_SKILLS]){
 if(id<0||id>=GG_MAX_SKILLS||seen[id])return -1;seen[id]=1;
 const gg_skill *x=lookup(s,n,id);if(!x)return -1;
 for(int i=0;i<3;i++){int p=x->prerequisites[i];if(p<0)continue;if(p>=GG_MAX_SKILLS)return -1;if(c->skills[p]<1)return prerequisite(s,n,p,c,seen);}
 return id;
}
gg_skill_advice gg_recommend_skill(const gg_route *r,const gg_skill *s,size_t n,const gg_character *c){
 gg_skill_advice a={.skill=-1,.reason=GG_INVALID};
 if(!r||!c||!c->valid||!r->steps||r->step_count>GG_MAX_STEPS)return a;
 if(r->class_id!=c->class_id){a.reason=GG_WRONG_CLASS;return a;}
 if(c->mode<r->required_mode){a.reason=GG_VERSION;return a;}
 a.reason=GG_COMPLETE;a.available=c->skill_points;
 for(size_t i=0;i<r->step_count;i++){
  const gg_skill_step *step=&r->steps[i];const gg_skill *sk=lookup(s,n,step->skill);
  if(!sk||sk->id<0||sk->id>=GG_MAX_SKILLS||step->target<=0||step->target>sk->cap||sk->class_id!=c->class_id){a.reason=GG_INVALID;return a;}
  if((step->through_level&&c->level>step->through_level)||c->skills[sk->id]>=step->target)continue;
  if(c->level<step->from_level){if(a.reason==GG_COMPLETE)a.reason=GG_LEVEL;continue;}
  unsigned char seen[GG_MAX_SKILLS]={0};int id=prerequisite(s,n,sk->id,c,seen);const gg_skill *next=lookup(s,n,id);
  if(!next){a.reason=GG_INVALID;return a;}
  int why=gg_skill_allowed(next,c);
  /* If a high-priority step is level-locked, consider other useful legal steps. */
  if(why==GG_LEVEL||why==GG_CAP){a.reason=why;continue;}
  a.skill=id;a.target=id==sk->id?step->target:1;a.learned=c->skills[id];a.reason=why;a.available=c->skill_points;return a;
 }
 return a;
}
gg_stat_advice gg_recommend_stats(const gg_route *r,const gg_character *c,const int requirements[4]){
 gg_stat_advice a={.next=-1,.reason=GG_INVALID};if(!r||!c||!c->valid||!requirements)return a;
 if(r->class_id!=c->class_id){a.reason=GG_WRONG_CLASS;return a;}
 if(c->mode<r->required_mode){a.reason=GG_VERSION;return a;}
 if(!c->base_known){a.reason=GG_UNKNOWN;return a;}
 if(c->stat_points<0||c->stat_points>10000)return a;
 a.remaining=c->stat_points;
 for(int i=0;i<4;i++){
  if(c->base_stats[i]<r->base[i]||c->base_stats[i]>1000000||requirements[i]<0||requirements[i]>10000)return a;
  a.required[i]=requirements[i]>r->base[i]?requirements[i]:r->base[i];a.target[i]=c->base_stats[i];
 }
 int remaining=c->stat_points;const int order[4]={0,1,3,2};
 for(int j=0;j<4;j++){int i=order[j],need=a.required[i]-c->base_stats[i];if(need<0)need=0;int give=need<remaining?need:remaining;a.target[i]+=give;remaining-=give;if(give&&a.next<0)a.next=i;}
 a.target[2]+=remaining;if(remaining&&a.next<0)a.next=2;
 a.reason=c->stat_points>0?GG_OK:GG_NO_POINTS;return a;
}
int gg_allocate_runes(const gg_goal *goals,size_t n,const gg_inventory *v,gg_allocation *a){
 if(!v||!a||(!goals&&n)||n>GG_MAX_GOALS)return GG_INVALID;memset(a,0,sizeof *a);
 if((v->covered|v->observed)&~((1u<<GG_SCOPES)-1))return GG_INVALID;
 a->known=v->covered==((1u<<GG_SCOPES)-1);
 for(int scope=0;scope<GG_SCOPES;scope++)if((v->covered|v->observed)&(1u<<scope))for(int r=0;r<GG_RUNES;r++){
  if(v->rune[scope][r]<0||v->rune[scope][r]>1000000||a->free[r]>INT_MAX-v->rune[scope][r])return GG_INVALID;a->free[r]+=v->rune[scope][r];
 }
 for(size_t g=0;g<n;g++){
  if(goals[g].rune_count<0||goals[g].rune_count>6)return GG_INVALID;
  for(size_t h=0;h<g;h++)if(goals[h].key==goals[g].key)return GG_INVALID;
  if(goals[g].done)continue;
  for(int k=0;k<goals[g].rune_count;k++){int r=goals[g].rune[k];if(r<0||r>=GG_RUNES)return GG_INVALID;if(a->free[r]>0){a->free[r]--;a->assigned[g][r]++;}else a->missing[g][r]++;}
 }
 return GG_OK;
}
int gg_recipe_available(int input,int need,int output,int amount,const gg_allocation *a,int *can_make){
 if(!a||!can_make||input<0||input>=GG_RUNES||output<0||output>=GG_RUNES||need<1||need>100||amount<1||input==output)return GG_INVALID;
 *can_make=a->free[input]>=need;return *can_make?GG_OK:a->known?GG_NO_POINTS:GG_UNKNOWN;
}
int gg_confirmation_valid(uint64_t expected,uint64_t actual,int id,int now){return expected==actual&&id==now&&id>=0;}

int gg_stage_targets(const gg_route *r,const gg_skill *skills,size_t count,const gg_character *current,int level,int targets[GG_MAX_SKILLS]){
 if(!r||!skills||!current||!targets||level<1||level>99||current->skill_points<0||current->skill_points>10000)return GG_INVALID;
 int extra=current->skill_points-(current->level-1);for(size_t i=0;i<count;i++)if(skills[i].class_id==current->class_id){int id=skills[i].id;if(id<0||id>=GG_MAX_SKILLS||current->skills[id]<0||current->skills[id]>1000)return GG_INVALID;extra+=current->skills[id];}
 if(extra<0||extra>10000)return GG_UNKNOWN;
 gg_character plan={.valid=1,.class_id=current->class_id,.mode=current->mode};for(int i=0;i<GG_MAX_SKILLS;i++)plan.add_block[i]=-1;
 for(int lev=1;lev<=level;lev++){
  plan.level=lev;if(lev>1)plan.skill_points++;if(lev==level)plan.skill_points+=extra;
  for(int guard=0;plan.skill_points&&guard<10000;guard++){gg_skill_advice a=gg_recommend_skill(r,skills,count,&plan);if(a.reason!=GG_OK)break;plan.skills[a.skill]++;plan.skill_points--;}
 }
 memcpy(targets,plan.skills,sizeof plan.skills);return GG_OK;
}

int gg_point_budget(const gg_route *r,const gg_skill *skills,size_t count,const gg_character *c,int *skill_extra,int *stat_extra){
 if(!r||!skills||!count||!c||!skill_extra||!stat_extra||!c->valid||!c->base_known||r->class_id!=c->class_id||c->level<1||c->level>99||c->skill_points<0||c->skill_points>10000||c->stat_points<0||c->stat_points>10000)return GG_UNKNOWN;
 int sk=c->skill_points-(c->level-1),st=c->stat_points-5*(c->level-1);
 for(size_t i=0;i<count;i++)if(skills[i].class_id==c->class_id){int id=skills[i].id;if(id<0||id>=GG_MAX_SKILLS||c->skills[id]<0||c->skills[id]>1000)return GG_UNKNOWN;sk+=c->skills[id];}
 for(int i=0;i<4;i++){if(c->base_stats[i]<r->base[i]||c->base_stats[i]>1000000)return GG_UNKNOWN;st+=c->base_stats[i]-r->base[i];}
 if(sk<0||sk>10000||st<0||st>10000)return GG_UNKNOWN;*skill_extra=sk;*stat_extra=st;return GG_OK;
}
gg_stat_advice gg_stage_stats(const gg_route *r,const gg_character *c,const int requirements[4],int level){
 gg_stat_advice invalid={.next=-1,.reason=GG_INVALID};if(!c||level<c->level||level>99||level<1)return invalid;
 gg_character forecast=*c;forecast.stat_points+=5*(level-c->level);return gg_recommend_stats(r,&forecast,requirements);
}

void gg_tooltip_plain(const char *source,char *out,size_t size){
 if(!out||!size)return;out[0]=0;if(!source)return;size_t length=strlen(source),end=length,n=0;
 while(end&&n+1<size){size_t start=end;while(start&&source[start-1]!='\n')start--;if(n&&n+1<size)out[n++]='\n';
  for(size_t i=start;i<end;){
   const unsigned char *s=(const unsigned char*)source+i;size_t left=end-i;
   if(left>=4&&((s[0]==0xee&&s[1]==0x81&&s[2]==0xbe)||(s[0]==0xc3&&s[1]==0xbf&&s[2]=='c'))){i+=4;continue;}
   if(left>=3&&s[0]==0xff&&s[1]=='c'){i+=3;continue;}
   int bytes=s[0]<0x80?1:(s[0]&0xe0)==0xc0?2:(s[0]&0xf0)==0xe0?3:4;if((size_t)bytes>left||n+(size_t)bytes>=size)break;
   memcpy(out+n,s,(size_t)bytes);n+=(size_t)bytes;i+=(size_t)bytes;
  }end=start?start-1:0;
 }out[n]=0;
}

int gg_skill_timeline(const gg_route *r,const gg_skill *skills,size_t count,int level,gg_skill_plan_entry *out,size_t cap,size_t *written){
 if(!r||!skills||!count||!out||!written||level<1||level>99)return GG_INVALID;
 *written=0;gg_character plan={.valid=1,.class_id=r->class_id,.mode=r->required_mode};
 for(int i=0;i<GG_MAX_SKILLS;i++)plan.add_block[i]=-1;
 for(int lev=2;lev<=level;lev++){
  plan.level=lev;plan.skill_points++;int used=0;
  while(plan.skill_points){gg_skill_advice a=gg_recommend_skill(r,skills,count,&plan);if(a.reason!=GG_OK)break;
   if(*written>=cap)return GG_INVALID;plan.skills[a.skill]++;plan.skill_points--;used++;
   out[(*written)++]=(gg_skill_plan_entry){lev,a.skill,plan.skills[a.skill]};
  }
  if(!used){if(*written>=cap)return GG_INVALID;out[(*written)++]=(gg_skill_plan_entry){lev,-1,plan.skill_points};}
 }
 return GG_OK;
}
