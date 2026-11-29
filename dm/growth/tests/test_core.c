#include "../dm_growth_core.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static gg_character character(void){gg_character c={.valid=1,.class_id=1,.mode=3,.level=18,.skill_points=1,.stat_points=5,.base_known=1,.base_stats={10,25,10,35},.total_stats={110,25,10,35}};for(int i=0;i<GG_MAX_SKILLS;i++)c.add_block[i]=-1;return c;}
int main(void){
 char tooltip[128];gg_tooltip_plain("\xee\x81\xbe" "4Second\n\xee\x81\xbe" "0First",tooltip,sizeof tooltip);assert(!strcmp(tooltip,"First\nSecond"));char tiny[5];gg_tooltip_plain("中文",tiny,sizeof tiny);assert(!strcmp(tiny,"中"));
 gg_inventory inv={.covered=1u<<GG_BAG};inv.rune[GG_BAG][6]=1;inv.rune[GG_BAG][3]=3;
 gg_goal goals[3]={{.key=10,.rune_count=2,.rune={6,4}},{.key=11,.rune_count=4,.rune={6,9,8,10}}};gg_allocation a;
 assert(gg_allocate_runes(goals,2,&inv,&a)==GG_OK);assert(!a.known);assert(a.assigned[0][6]==1&&a.missing[1][6]==1&&a.free[6]==0);
 inv.rune[GG_SHARED][4]=99;assert(gg_allocate_runes(goals,2,&inv,&a)==GG_OK);assert(a.missing[0][4]==1); /* unknown scope must not masquerade as known */
 int can;assert(gg_recipe_available(3,3,4,1,&a,&can)==GG_OK&&can);assert(a.free[3]==3);assert(gg_recipe_available(6,3,7,1,&a,&can)==GG_UNKNOWN&&!can);
 goals[2]=goals[0];assert(gg_allocate_runes(goals,3,&inv,&a)==GG_INVALID);goals[0].done=1;assert(gg_allocate_runes(goals,2,&inv,&a)==GG_OK&&a.assigned[1][6]==1);
 inv.covered=(1u<<GG_SCOPES)-1;assert(gg_allocate_runes(goals,2,&inv,&a)==GG_OK&&a.known);
 const gg_skill skills[]={{.id=43,.class_id=1,.level=6,.cap=20,.prerequisites={-1,-1,-1}},{.id=54,.class_id=1,.level=18,.cap=20,.prerequisites={43,-1,-1}}};
 const gg_skill_step steps[]={{54,1,18,0}};gg_route route={.id=1,.class_id=1,.required_mode=1,.base={10,25,10,35},.step_count=1,.steps=steps};gg_character c=character();
 gg_skill_advice sk=gg_recommend_skill(&route,skills,2,&c);assert(sk.skill==43&&sk.target==1&&sk.reason==GG_OK);
 c.skills[43]=1;sk=gg_recommend_skill(&route,skills,2,&c);assert(sk.skill==54&&sk.reason==GG_OK);
 c.skills[54]=1;assert(gg_skill_allowed(&skills[1],&c)==GG_LEVEL);c.level=19;assert(gg_skill_allowed(&skills[1],&c)==GG_OK);
 c.skill_points=0;assert(gg_skill_allowed(&skills[1],&c)==GG_NO_POINTS);c.skill_points=1;c.class_id=2;assert(gg_recommend_skill(&route,skills,2,&c).reason==GG_WRONG_CLASS);
 c=character();int req[4]={12,25,10,35};gg_stat_advice st=gg_recommend_stats(&route,&c,req);assert(st.next==0&&st.target[0]==12&&st.target[2]==13&&st.remaining==5);assert(c.base_stats[0]==10); /* equipment +100 does not satisfy base target */
 c.stat_points=0;st=gg_recommend_stats(&route,&c,req);assert(st.next==-1&&st.reason==GG_NO_POINTS);c.base_known=0;assert(gg_recommend_stats(&route,&c,req).reason==GG_UNKNOWN);
 assert(gg_confirmation_valid(3,3,10,10));assert(!gg_confirmation_valid(3,4,10,10));assert(!gg_confirmation_valid(3,3,10,11));
 puts("PASS: inventory coverage, priority reservation, recipes, duplicate IDs, prerequisites, point budgets, equipment separation, stale confirmations");return 0;
}
