#include "../generated/catalog.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 assert(GG_ROUTE_COUNT==8&&GG_SKILL_COUNT==240&&GG_ITEM_COUNT==15);
 for(size_t r=0;r<GG_ROUTE_COUNT;r++){
  const gg_route *route=&gg_routes[r].rule;gg_character c={.valid=1,.class_id=route->class_id,.mode=3,.base_known=1};int earned=0;
  for(int k=0;k<4;k++)c.base_stats[k]=c.total_stats[k]=route->base[k];for(int k=0;k<GG_MAX_SKILLS;k++)c.add_block[k]=-1;
  for(int level=1;level<=80;level++){
   c.level=level;if(level>1){c.skill_points++;earned++;c.stat_points+=5;}
   /* Synthetic quest budgets exercise existing progress; not a claim about quest completion at these levels. */
   if(level==31||level==51||level==71){c.skill_points+=4;earned+=4;c.stat_points+=5;}
   for(int tries=0;c.skill_points&&tries<GG_MAX_STEPS;tries++){
    gg_skill_advice sk=gg_recommend_skill(route,gg_skills,GG_SKILL_COUNT,&c);
    if(sk.reason==GG_LEVEL||sk.skill<0)break;
    assert(sk.reason==GG_OK&&sk.skill<GG_MAX_SKILLS);
    const gg_skill *rule=NULL;for(size_t k=0;k<GG_SKILL_COUNT;k++)if(gg_skills[k].id==sk.skill)rule=&gg_skills[k];
    assert(rule&&gg_skill_allowed(rule,&c)==GG_OK);c.skills[sk.skill]++;c.skill_points--;
   }
   int total=0;for(int k=0;k<GG_MAX_SKILLS;k++)total+=c.skills[k];assert(total+c.skill_points==earned);
   int req[4];memcpy(req,route->base,sizeof req);
   for(int g=0;g<gg_routes[r].goal_count;g++){const gg_item_data *item=&gg_items[gg_routes[r].goals[g]];if(item->level>level)continue;if(item->strength>req[0])req[0]=item->strength;if(item->dexterity>req[1])req[1]=item->dexterity;}
   gg_stat_advice st=gg_recommend_stats(route,&c,req);assert(st.reason==GG_OK||st.reason==GG_NO_POINTS);
   int gained=0;for(int k=0;k<4;k++){assert(st.target[k]>=c.base_stats[k]);gained+=st.target[k]-c.base_stats[k];c.base_stats[k]=st.target[k];}assert(gained==c.stat_points);c.stat_points=0;
  }
  for(int extra=0;extra<=12;extra+=12)for(int level=18;level<=80;level+=31){
   gg_character fresh={.valid=1,.class_id=route->class_id,.mode=3,.level=1,.skill_points=extra};int targets[GG_MAX_SKILLS],spent=0;
   fresh.skills[0]=9;assert(gg_stage_targets(route,gg_skills,GG_SKILL_COUNT,&fresh,level,targets)==GG_OK);
   for(size_t k=0;k<GG_SKILL_COUNT;k++){const gg_skill *skill=&gg_skills[k];int t=targets[skill->id];spent+=t;if(t){assert(skill->class_id==route->class_id);assert(t<=skill->cap);assert(level>=skill->level+t-1);for(int j=0;j<3;j++)if(skill->prerequisites[j]>=0)assert(targets[skill->prerequisites[j]]>0);}}
   assert(spent<=level-1+extra);
  }
  gg_skill_plan_entry sequence[200];size_t count=0;assert(gg_skill_timeline(route,gg_skills,GG_SKILL_COUNT,80,sequence,200,&count)==GG_OK);
  gg_character replay={.valid=1,.class_id=route->class_id,.mode=route->required_mode};int previous_level=1,spent=0;
  for(int k=0;k<GG_MAX_SKILLS;k++)replay.add_block[k]=-1;
  for(size_t i=0;i<count;i++){gg_skill_plan_entry e=sequence[i];assert(e.level>=previous_level&&e.level<=80);replay.skill_points+=e.level-previous_level;replay.level=e.level;previous_level=e.level;
   if(e.skill<0){assert(e.rank==replay.skill_points);continue;}
   const gg_skill *rule=NULL;for(size_t k=0;k<GG_SKILL_COUNT;k++)if(gg_skills[k].id==e.skill)rule=&gg_skills[k];
   assert(rule&&gg_skill_allowed(rule,&replay)==GG_OK);assert(e.rank==replay.skills[e.skill]+1);replay.skills[e.skill]++;replay.skill_points--;spent++;
  }assert(spent+replay.skill_points==79);size_t short_count;assert(gg_skill_timeline(route,gg_skills,GG_SKILL_COUNT,80,sequence,1,&short_count)==GG_INVALID);
  gg_character stats_only={.valid=1,.base_known=1,.class_id=route->class_id,.mode=3,.level=18,.skill_points=17,.stat_points=85};
  memcpy(stats_only.base_stats,route->base,sizeof route->base);stats_only.skills[0]=9; /* General abilities must not count as earned skill points. */int sk_extra=-1,st_extra=-1;
  assert(gg_point_budget(route,gg_skills,GG_SKILL_COUNT,&stats_only,&sk_extra,&st_extra)==GG_OK&&sk_extra==0&&st_extra==0);
  stats_only.skill_points+=1;stats_only.stat_points+=5;
  assert(gg_point_budget(route,gg_skills,GG_SKILL_COUNT,&stats_only,&sk_extra,&st_extra)==GG_OK&&sk_extra==1&&st_extra==5);
  int req[4]={43,35,0,0};gg_stat_advice stage=gg_stage_stats(route,&stats_only,req,35);assert(stage.reason==GG_OK);
  int total=0;for(int i=0;i<4;i++)total+=stage.target[i]-route->base[i];assert(total==5*34+5);
  assert(gg_stage_stats(route,&stats_only,req,10).reason==GG_INVALID);
  stats_only.base_stats[0]--;assert(gg_point_budget(route,gg_skills,GG_SKILL_COUNT,&stats_only,&sk_extra,&st_extra)==GG_UNKNOWN);
  printf("PASS route %s: 1–80 legal allocation, earned/spent budgets conserved; unspent skills=%d\n",gg_routes[r].id,c.skill_points);
 }
 return 0;
}
