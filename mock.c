#include <modtopia/modtopia.h>
static MtHookFn fn[23];static void *arg[23];static MtEventFn tick,clearcb;
static uint64_t regv[36],now=1;
static int n,lines,enabled=1,online,zone=1,fail_landing,fail_resolver,fail_offer,skip_tracking_hook,bad_nested;
static unsigned species=46,raw=36,area=1;
static unsigned state=6,event=4211,phase,subject=0,tracking=46,attempts,prep,skipped,wrong;
#define B 0x7100000000ULL
#define W 0x100000ULL
#define P 0x200000ULL
#define NPC 0x300000ULL
#define RUN 0x400000ULL
#define CTX 0x500000ULL
#define ST 0x600000ULL
#define DESC 0x700000ULL
#define ROOT 0x800000ULL

char logs[200][100];
static void mock_log(MtMod*m,int l,const char*s){(void)m;(void)l;unsigned j=0;if(lines>=200)return;
    while(j<99&&s[j]){logs[lines][j]=s[j];j++;}logs[lines++][j]=0;}
static int hook(MtMod*m,const char*s,MtHookFn f,void*u){(void)m;(void)s;if(n>=23)return MT_ERR;fn[n]=f;arg[n++]=u;return MT_OK;}
static uint64_t reg(MtHookCtx*c,int i){(void)c;return regv[i];}
static int set(MtHookCtx*c,int i,uint64_t v){(void)c;regv[i]=v;return MT_OK;}
static uint64_t frame(void){return now;}
static uint64_t base(const char*s){(void)s;return B;}
static int config(MtMod*m,const char*s){(void)m;if(s[0]=='f'){wrong=90;return 0;}return enabled;}
static int sub(MtMod*m,const char*s,int p,MtEventFn f,void*u){(void)m;(void)p;(void)u;if(s[0]=='F')tick=f;else clearcb=f;return MT_OK;}
static unsigned writes,fade,mode,early,recovered,ui_state=UINT32_MAX;
static uint64_t nanos=10000000000ULL;
static uint64_t clock_ns(void){return nanos;}
static unsigned v0,v8,waitwrites;
static int vg(MtHookCtx*c,int i,void*v){for(int j=0;j<4;j++)((unsigned*)v)[j]=0;((unsigned*)v)[0]=i==0?v0:i==8?v8:0;return MT_OK;}
static int vs(MtHookCtx*c,int i,const void*v){if(i==8){v8=*(const unsigned*)v;waitwrites++;}else fade=*(const unsigned*)v;return MT_OK;}
static int wr(uint64_t a,const void*v,size_t k){
 const char *expected=mode==16?"Voulez-vous vous téléporter près de ce Pokémon ?":mode==21?"Voulez-vous vous téléporter près de Bulbizarre ?":mode==17?"Voulez-vous vous téléporter près de <orange>Florizarre</orange> ?":"Voulez-vous vous téléporter près de Florizarre ?";
 if(mode==18)return MT_ERR;
 if(a!=ST+144||!k||k>=512){wrong=6;return MT_ERR;}
 for(unsigned j=0;j<k;j++)if(((const char*)v)[j]!=expected[j]||(!expected[j]&&j!=k-1)){wrong=7;return MT_ERR;}
 if(((const char*)v)[k-1])wrong=8;
 writes++;return MT_OK;
}
static int mem(uint64_t a,void*out,size_t k){
 uint64_t v=0;
 if(a==ST+144&&k==512){
 const char *src=mode==21?"Voulez-vous partir à la recherche de Bulbizarre ?":mode==17?"Voulez-vous partir à la recherche de <orange>Florizarre</orange> ?":mode==16?"Search for Venusaur?":"Voulez-vous partir à la recherche de Florizarre ?";
 for(unsigned j=0;j<512;j++){((char*)out)[j]=src[j];if(!src[j])break;}return MT_OK;}
 if(a==ST+160&&k==16){float*d=out;d[0]=-5000;d[1]=4400;d[2]=prep==2?10400:10500;d[3]=1;return MT_OK;}
 if(a==ROOT+139*4096+2144+(species+4)*32+12)v=zone;
 else if(a==W+18560+species*8)v=mode==25?0:0xb00000;
 else switch(a){
 case 0xd00000+3384:v=0xe00000;break;
 case 0xd00000+3392:v=1;break;
 case 0xe00000:v=mode==26?0:raw;break;
 case B+0x35fa898:v=0x1100000;break;
 case 0x1100000:v=0x1200000;break;
 case 0x1200000+32:v=48;break;
 case 0x1200000+24:v=0x1300000;break;
 case 0x1300000+47*8:v=0x1400000;break;
 case 0x1400000+8:v=1;break;
 case 0x1400000:v=0x1500000;break;
 case 0x1500000:v=0x1600000;break;
 case 0x1500000+8:v=1;break;
 case 0x1600000:v=0x1700000;break;
 case 0x1700000+164:v=ui_state;break;
 case 0x1700000+184:v=3;break;
 case 0x1700000+188:v=0x3ee66666;break;
 case B+0x35fa5d8:v=B+0x36e3e70;break;
 case B+0x35fb8d8:v=B+0x3642348;break;
 case B+0x3642790:v=B+0x4fd1a0;break;
 case B+0x35fc2f0:v=B+0x3641fd8;break;
 case B+0x3641fd8+25*8:v=B+0x4df60c;break;
 case B+0x3642c88:v=B+0x516d10;break;
 case B+0x516d10:v=0xd65f03c0;break;
 case B+0x35f98a0:v=0x900000;break;
 case 0x900000:v=0;break;
 case B+0x36e8008:v=0x910000;break;
 case B+0x36e3c50:v=0xa00000;break;
 case 0xa00000+48:v=area;break;case 0xa00000+172:v=1;break;
 case 0xa00000+176:v=online;break;
 case 0xa00000+17:v=0;break;
 case B+0x36e3e70:v=W;break;
 case B+0x36e3e78:v=ROOT;break;

 case W+56:v=P;break;

 case 0xb00000:v=NPC;break;
 case NPC+8177:v=5;break;
 case NPC+15464:case NPC+15466:case 0xc00000:v=species;break;
 case P+47226:v=tracking;break;
 case ST+0x1020+40:v=ST+160;break;
 case P+10768:v=4097;break;
 case RUN+8:case RUN+12:v=state;break;
 case RUN+16:v=event;break;
 case RUN+6790:v=subject;break;
 case RUN+8192:case RUN+6164:v=0;break;
 case CTX+56:v=RUN;break;
 case CTX+104:v=phase;break;
 case DESC:v=67;break;
 case DESC+8:v=54;break;
 case DESC+16:v=DESC+40;break;
 case DESC+24:v=1;break;
 case DESC+40:v=2;break;
 case DESC+48:v=species;break;
 default:return MT_ERR_FAULT;
 }
 for(unsigned j=0;j<k;j++)((unsigned char*)out)[j]=(unsigned char)(v>>(8*j));
 return MT_OK;
}
static int invoke(uint64_t addr,MtCall*c){
 if(addr==B+0xb842c4||addr==B+0xb84034){
  int out=addr==B+0xb842c4;
  unsigned duration=0;
  for(int i=3;i>=0;i--)duration=duration*256+c->v[0][i];
  if(c->x[0]||c->x[1]||c->x[2]!=(out?3:0)||c->x[3]||c->x[4]||
     duration!=(out?0x3ee66666:0x3f000000))wrong=12;
  if(out){early++;if(mode==39)return MT_ERR;ui_state=0;}
  else {recovered++;ui_state=2;}
  return MT_OK;
 }
 if(addr==B+0xba0bb8){
  if(c->x[0]!=raw||c->x[1])wrong=9;
  c->x[0]=mode==23?2:mode==24?4:mode==22?1:0;
  return mode==27?MT_ERR:MT_OK;
 }
 if(addr==B+0x25c620){
  if(state!=UINT32_MAX||c->x[1]!=3774||c->x[2]!=0x900000||c->x[3]!=137)wrong=1;
  attempts++;c->x[0]=!fail_offer;event=3774;return MT_OK;
 }
 if(addr==B+0x4df60c){
  if(c->x[0]!=CTX||c->x[1]!=ST+160||c->x[2]!=ST+156)wrong=2;
  uint64_t saved[36];
  for(int j=0;j<36;j++)saved[j]=regv[j];
  regv[30]=B+0x4df654;regv[0]=0;regv[8]=W;regv[9]=P;regv[10]=47226;
  regv[29]=ST+0x1020;regv[31]=regv[29]-32;regv[1]=regv[29]+48;regv[21]=tracking;
  if(bad_nested){regv[30]=B+0x1000;fn[15](0,arg[15]);if(regv[21]!=tracking)wrong=5;regv[30]=B+0x4df654;}
  if(!skip_tracking_hook)fn[15](0,arg[15]);
  unsigned target=(unsigned)regv[21];
  for(int j=0;j<36;j++)regv[j]=saved[j];
  prep=1;c->x[0]=!fail_resolver&&target==species;return MT_OK;
 }
 if(addr==B+0x4a7be0){
  if(prep!=1||c->x[1]!=ST+160||c->x[2]!=ST+160||c->x[3]!=P+10768||c->x[4]!=1)wrong=3;
  prep=2;c->x[0]=!fail_landing;return MT_OK;
 }
 wrong=4;return MT_ERR;
}
static int fire(int i){return fn[i](0,arg[i]);}
static void prompt(void){regv[0]=0;regv[1]=DESC;regv[2]=regv[3]=1;fire(0);regv[22]=DESC;regv[31]=ST;regv[29]=ST+4240;regv[24]=ST;
 if(mode==19)regv[22]=0;
 fire(16);}
static void search(void){
 now++;regv[0]=raw;regv[19]=0xd00000;regv[10]=0xe00000;regv[8]=0;fire(1);
 regv[21]=mode==28?species+1:species;regv[22]=P;fire(2);
 if(mode>=20){
  regv[0]=0;regv[1]=4211;regv[2]=0x900000;regv[3]=131;fire(19);
  if(regv[1]==3774){if(regv[3]!=137)wrong=10;attempts++;event=3774;}
  else if(regv[1]!=4211||regv[3]!=131)wrong=11;
  regv[0]=mode!=29;fire(20);return;
 }
 now++;regv[22]=0xc00000;regv[0]=NPC;fire(4);
 now++;regv[23]=species;regv[0]=0;regv[8]=RUN;fire(5);
 now+=60;regv[1]=RUN;regv[22]=P;regv[19]=0;fire(6);
 state=UINT32_MAX;tick(0,0,0);
}
static void actor(void){
 regv[0]=0;regv[19]=CTX;regv[25]=P;regv[26]=ST+160;regv[28]=25;regv[29]=ST+208;regv[31]=ST;regv[20]=0;fire(7);
}
typedef int (*Init)(const MtHost*,MtMod*);
__attribute__((sysv_abi)) int run(Init init,int scenario){
 static MtHost h={.size=sizeof(MtHost),.api_version=12,.game_build_id="24b7f2793553d9d274609fdd0db4b90f",
 .time_ns=clock_ns,.mem_write=wr,.vreg_get=vg,.vreg_set=vs,.log=mock_log,.hook=hook,.reg_get=reg,.reg_set=set,.mem_read=mem,.module_base=base,.frame=frame,
 .config_bool=config,.subscribe=sub,.call_guest=invoke};
 mode=scenario;
 if(mode==21){species=28;raw=14;}
 if(mode==22){species=45;raw=35;area=zone=2;}
 if(mode==30)species=0;
 if(mode==31)species=1024;
 if(mode==32)species=1023;
 if(mode==33)area=zone=0;
 tracking=species;
 if(init(&h,(MtMod*)1)!=MT_OK||n!=23)return 1;
 if(scenario==1){prompt();return attempts?2:0;} // Non / absent answer
 if(scenario==2)online=1;
 if(scenario==3)zone=2;
 if(scenario==4)enabled=0;
 if(scenario==5)fail_resolver=1;
 if(scenario==6)fail_landing=1;
 if(scenario==7)fail_offer=1;
 if(scenario!=8)prompt();
 search();
 if(mode>=41){
   regv[19]=CTX;v0=0x42f00000;v8=0x43f00000; // 120 / 480 ticks
   nanos+=1999999999ULL;now+=119;fire(21);
   if(waitwrites||v8!=0x43f00000)return 46;
   nanos++;now++;
   if(mode==42)subject=12;
   if(mode==43)event=4211;
   if(mode==44)tracking=47;
   if(mode==45)v8=0x7fc00000;
   if(mode==46)online=1;
   if(mode==47)clearcb(0,0,0);
   fire(21);
   if(mode!=41)return waitwrites||wrong?47:0;
   if(waitwrites!=1||v8!=v0||wrong)return 48;
   v8=0x43f00000;tick(0,0,0);
   if(early!=1)return 49;
   regv[0]=regv[1]=0;regv[2]=19;regv[19]=CTX;fire(17);
   if(fade!=0x3ee66666)return 50;
   fire(21);if(waitwrites!=1||wrong)return 51;
   return 0;
 }
 if(mode>=34){
   if(mode==35)clearcb(0,0,0);
   if(mode==36)tracking=47;
   if(mode==37)ui_state=2;
   if(mode==40)ui_state=4;
   nanos+=1999999999ULL;now+=mode==40?59:119;tick(0,0,0);
   if(early||wrong)return 41;
   nanos++;now++;tick(0,0,0);tick(0,0,0);
   if(mode>=35&&mode<=37)return early||wrong?42:0;
   if(early!=1||wrong)return 43;
   if(mode==38){
     nanos+=10000000000ULL;ui_state=1;tick(0,0,0);tick(0,0,0);
     return recovered!=1||wrong?44:0;
   }
 }
 if((mode>=23&&mode<=28)||mode==30||mode==31||mode==33)return attempts||wrong?33:0;
 if(scenario==18||scenario==19)return attempts||writes||wrong?18:0;
 if((scenario>=2&&scenario<=4)||scenario==8)return attempts?3:0;
 if(attempts!=1||wrong||writes!=1)return 4;
 regv[0]=regv[1]=0;regv[2]=19;regv[19]=CTX;
 subject=123;fire(17);if(fade||regv[2]!=19)return 20;
 subject=0;fire(17);if(scenario==7||mode==29)return fade?23:0;if(fade!=0x3ee66666||regv[2]!=3)return 21;
 if(mode>=34){nanos+=12000000000ULL;tick(0,0,0);if(recovered||early!=1)return 45;}
 if(scenario==9)subject=0x200f;
 if(scenario>=10)tracking=0;
 if(scenario==11)tracking=47;
 if(scenario==12)skip_tracking_hook=1;
 if(scenario==13)fail_resolver=1;
 if(scenario==14)bad_nested=1;
 if(scenario==15)fail_landing=1;
 actor();
 if(scenario==5||scenario==6||scenario==7||scenario==9||scenario==11||scenario==12||scenario==13||scenario==15)
  return regv[0]!=0||wrong?5:0;
 if(regv[0]!=P||prep!=2||wrong)return 6;
 regv[0]=CTX;regv[1]=ST+160;regv[30]=B+0x497db0;
 if(fire(8)!=MT_HANDLED||regv[0]!=1)return 7;
 regv[1]=regv[2]=ST+160;regv[3]=P+10768;regv[30]=B+0x497dd0;
 if(fire(9)!=MT_HANDLED||regv[0]!=1)return 8;
 regv[19]=CTX;fire(10);phase=1;actor();if(regv[0]!=P)return 9;
 regv[0]=P;fire(14);fire(11);if(regv[8]!=B+0x516d10)return 10;
 regv[0]=regv[1]=0;fire(18);if(fade!=0x3f000000)return 22;
 regv[1]=RUN;regv[0]=0x900000;fire(12);
 tracking=species;event=4211;phase=0;
 prompt();search();return attempts!=2||wrong?11:0;
}
