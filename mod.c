#include <modtopia/modtopia.h>
MT_DECLARE_MOD()
static const MtHost *h;
static MtMod *m;
static uint64_t base;
static unsigned busy,epoch,armed,seen,resolver_armed,resolver_seen;
enum {PROMPT,DEX,SELECT,CANCEL,LOOKUP,LOCAL,FINISH,ACTOR,RESOLVE,LAND,COMMIT,SKIP_HELPER,ARRIVAL,FADE,PLAYER_MOVE,TRACK_READ,DIALOG,OUTGOING,INCOMING,REQUEST,RESULT,WAIT,COMMAND,N};
static const char *names[]={"prompt","dex","select","cancel","lookup","local_result","finish","actor","resolve","land","commit","skip_helper","arrival","fade","player_move","tracking_read","dialog","outgoing","incoming","request","result","wait","command"};
typedef struct {
    uint64_t profile,npc,runner,start,prompt_frame,script,stackpos,issued;
    int prompt,dex,selected,local,pending,active,prepared,committed;
    unsigned stages,custom,dimmed,species,area,fast,accepted;
    uint64_t queued,confirmed_ns,early_ui,last_cmd;
    unsigned wait_logged;
} Search;
static Search q;

static int rd(uint64_t p,void *v,size_t n){return p>=0x10000 && p<=UINT64_MAX-n && h->mem_read(p,v,n)==MT_OK;}
static uint64_t ptr(uint64_t p){uint64_t v=0;return rd(p,&v,8)?v:0;}
static int eq(uint64_t p,unsigned n,unsigned val){
    uint32_t v=0;return rd(p,&v,n)&&v==val;
}
static void logline(const char*s){h->log(m,MT_LOG_INFO,s);}
static int solo(void){
    uint64_t g=ptr(base+0x36e3c50);
    uint32_t perm=0; uint8_t flags=255;
    return g && q.area>0&&q.area<=30&&eq(g+48,1,q.area)&&rd(g+172,&perm,4)&&perm&&rd(g+176,&flags,1)&&!(flags&5)&&eq(g+17,1,0);
}
static uint64_t world(void){return ptr(base+0x36e3e70);}
static int stop(const char *why){logline(why);return 0;}
// Même ordre de filtrage que la recherche locale, avec limite en cas de liste incohérente.
static int valid(int during_travel){
    uint64_t w=world(),r=ptr(base+0x36e3e78);
    if(!w||!r||!q.species||q.species>1023)return stop("PKWARP missing_context");
    
    if(!q.profile||ptr(w+56)!=q.profile)return stop("PKWARP profile_changed");
    if(q.selected&&!eq(q.profile+47226,2,q.species)){
        // 3774 peut faire disparaître la recherche entre le lancement et le fondu.
        // Zéro est le marqueur natif démontré par les écritures 4fb580/4fb628.
        // Une autre cible ou un échec de lecture restent des motifs d'annulation.
        if(!during_travel||!eq(q.profile+47226,2,0))
            return stop("PKWARP tracking_changed");
    }
    if(!eq(r+139*4096+2144+(q.species+4)*32+12,1,q.area))return stop("PKWARP zone_mismatch");
    uint64_t node=ptr(w+18560+q.species*8);
    for(unsigned i=0;node && i<128;i++){
        uint64_t actor=0;
        if(!rd(node,&actor,8))return stop("PKWARP list_read_failed");
        if(actor){
            uint8_t state=0;uint16_t form=0;
            if(actor>UINT64_MAX-15468||!rd(actor+8177,&state,1)||
               !rd(actor+15466,&form,2))return stop("PKWARP actor_read_failed");
            if(state!=8 && !(form>=1024 && form<1046)){
                if(q.npc&&actor!=q.npc)return stop("PKWARP actor_changed");
                if(form!=q.species||!eq(actor+15464,2,q.species))return stop("PKWARP identity_mismatch");
                q.npc=actor;return 1;
            }
        }
        node=ptr(node+8);
    }
    return stop("PKWARP no_eligible_actor");
}
// Aucune écriture de sauvegarde ni de coordonnées. Le jeu produit la destination
// sur sa propre pile, la valide puis applique sa propre routine de déplacement.
static void reset(void){q=(Search){0};__atomic_store_n(&armed,0,__ATOMIC_RELEASE);}
static int clear(MtMod*mod,const MtEvent*e,void*u){
    (void)mod;(void)e;(void)u;
    __atomic_fetch_add(&epoch,1,__ATOMIC_SEQ_CST);return MT_EVENT_CONTINUE;
}
static int enabled(void){return h->config_bool(m,"test_native")==1&&solo();}
static int idle(void){return q.runner&&eq(q.runner+8,4,UINT32_MAX)&&eq(q.runner+12,4,UINT32_MAX);}
static int position(uint64_t p,float *v){
    if(!rd(p,v,16))return 0;
    for(int i=0;i<3;i++)if(!(v[i]>-102400.f&&v[i]<102400.f))return 0;
    return v[3]==1.f && (v[0]!=0.f||v[1]!=0.f||v[2]!=0.f);
}
static unsigned word(uint64_t p){uint32_t v=UINT32_MAX;return rd(p,&v,4)?v:UINT32_MAX;}
static int executable_layout(void){
    return ptr(base+0x35fa5d8)==base+0x36e3e70 &&
           ptr(base+0x35fb8d8)==base+0x3642348 &&
           ptr(base+0x3642790)==base+0x4fd1a0 &&
           ptr(base+0x35fc2f0)==base+0x3641fd8 &&
           ptr(base+0x3641fd8+25*8)==base+0x4df60c &&
           ptr(base+0x3642c88)==base+0x516d10 &&
           eq(base+0x516d10,4,0xd65f03c0);
}
static void travel(void){
    uint64_t empty=ptr(base+0x35f98a0);
    if(!enabled()||!valid(0)||!idle()||!eq(empty,2,0)||!executable_layout()){
        logline("PKWARP preflight_blocked");reset();return;
    }
    if(!eq(q.profile+10768,2,4097)&&!eq(q.profile+10768,2,4098)&&
       !eq(q.profile+10768,2,4099)&&!eq(q.profile+10768,2,4100)){
        logline("PKWARP player_key_invalid");reset();return;
    }
    q.pending=0;q.active=1;q.issued=h->frame();
    __atomic_store_n(&armed,0,__ATOMIC_RELEASE);
    MtCall call={.x={0,3774,empty,137,0,0,0,0}};
    logline("PKWARP native_request_3774_no_helper");
    int rc=h->call_guest(base+0x25c620,&call);
    if(rc!=MT_OK||!(call.x[0]&1)){logline("PKWARP event_rejected");reset();}
    else logline("PKWARP event_taken");
}
static int owned(uint64_t script){
    return q.active&&script&&q.runner&&ptr(script+56)==q.runner&&
        eq(q.runner+16,4,3774)&&eq(q.runner+6790,2,0)&&eq(q.runner+8192,1,0);
}
static int prepare(uint64_t script,uint64_t pos,uint64_t angle){
    if(!enabled()||!valid(1)||!executable_layout()||!owned(script))return 0;
    uint64_t owner=ptr(base+0x36e8008);
    if(!owner)return 0;
    // Exactement le tampon local et l'identifiant du joueur utilisés par le jeu.
    MtCall find={.x={script,pos,angle}};
    float src[4],dst[4];
    q.stackpos=pos;q.script=script;
    resolver_seen=0;
    int tracking_cleared=eq(q.profile+47226,2,0);
    logline(tracking_cleared?"PKWARP native_tracking_cleared":"PKWARP native_tracking_present");
    __atomic_store_n(&resolver_armed,1,__ATOMIC_RELEASE);
    int rc=h->call_guest(base+0x4df60c,&find);
    __atomic_store_n(&resolver_armed,0,__ATOMIC_RELEASE);
    if(tracking_cleared&&!resolver_seen)return stop("PKWARP resolver_tracking_hook_not_reached");
    if(rc!=MT_OK||!(find.x[0]&1)||!position(pos,src))
        return stop("PKWARP native_resolver_failed");
    logline("PKWARP native_position_found");
    MtCall adjust={.x={1,pos,pos,q.profile+10768,1}};
    if(h->call_guest(base+0x4a7be0,&adjust)!=MT_OK||!(adjust.x[0]&1)||!position(pos,dst))
        return stop("PKWARP native_landing_failed");
    float d=0;for(unsigned i=0;i<3;i++){float z=src[i]-dst[i];d+=z*z;}
    if(!(d<=250000.f)||!valid(1)||!solo()||ptr(base+0x36e8008)!=owner)
        return stop("PKWARP invalid_landing");
    q.prepared=1;q.stackpos=pos;q.script=script;
    logline("PKWARP landing_validated_on_native_stack");return 1;
}
#define R(n) h->reg_get(c,n)
// Le moteur a fini de développer les arguments dans une zone locale UTF-8
// de 4096 octets. Ne jamais toucher à la table partagée des messages.
static void dialog(MtHookCtx*c){
    uint64_t d=R(22),sp=R(MT_REG_SP),a=ptr(d+16);
    if(!q.prompt||q.selected||!enabled()||h->frame()-q.prompt_frame>=1800||
       !eq(d,4,67)||!eq(d+8,2,54)||ptr(d+24)!=1||!eq(a,4,2)||!eq(a+8,4,q.species))return;
    if(sp<65536||sp>UINT64_MAX-4240||R(29)!=sp+4240||R(24)!=sp){
        logline("PKWARP dialog_frame_rejected");return;
    }
    static const char question[]="Voulez-vous vous téléporter près de ce Pokémon ?";
    static const char prefix[]="Voulez-vous partir à la recherche de ";
    static const char replacement[]="Voulez-vous vous téléporter près de ";
    char buf[512],edited[576];
    if(!rd(sp+144,buf,sizeof buf)||!buf[0])return;
    unsigned len=0,j=0;
    while(len<sizeof buf&&buf[len])len++;
    if(len==sizeof buf)return;
    while(j<sizeof prefix-1&&buf[j]==prefix[j])j++;
    const char *msg=question;unsigned bytes=sizeof question;
    // Conserver la mise en valeur du nom par le moteur quand le préfixe correspond.
    if(j==sizeof prefix-1&&len>j){
        unsigned k=0;
        for(;k<sizeof replacement-1;k++)edited[k]=replacement[k];
        while(j<=len)edited[k++]=buf[j++];
        msg=edited;bytes=k;
    }
    if(h->mem_write(sp+144,msg,bytes)==MT_OK){
        if(!q.custom)logline("PKWARP custom_question_rendered");
        q.custom=1;
    }else logline("PKWARP dialog_write_failed");
}
// Même composant de fondu que b842c4 pour le joueur local (slot zéro).
static uint64_t screen(void){
    uint64_t root=ptr(ptr(base+0x35fa898));
    if(!root||ptr(root+32)<48)return 0;
    uint64_t rows=ptr(root+24),row=rows?ptr(rows+47*8):0;
    uint16_t count=0;
    if(!row||!rd(row+8,&count,2)||!count)return 0;
    uint64_t vec=ptr(row),items=ptr(vec);
    if(!vec||!items||!ptr(vec+8))return 0;
    return ptr(items);
}
static int fade_call(int out){
    MtCall call={.x={0,0,out?3:0,0,0}};
    uint32_t duration=out?0x3ee66666u:0x3f000000u;
    for(unsigned j=0;j<4;j++)call.v[0][j]=(uint8_t)(duration>>(8*j));
    return h->call_guest(base+(out?0xb842c4:0xb84034),&call)==MT_OK;
}
static void disarm_timer(void){
    q.early_ui=0;
    __atomic_store_n(&armed,0,__ATOMIC_RELEASE);
}
static void restore_screen(void){
    uint64_t ui=q.early_ui;
    disarm_timer();
    if(ui&&screen()==ui&&word(ui+164)<=1&&eq(ui+184,1,3)&&eq(ui+188,4,0x3ee66666u)){
        if(fade_call(0))logline("PKWARP fade_recovered");
    }
}
static void timed_fade(void){
    if(!q.active||!q.fast||!q.accepted||q.dimmed||q.committed){disarm_timer();return;}
    uint64_t elapsed=h->time_ns()-q.confirmed_ns;
    if(elapsed<2000000000ULL)return;
    if(elapsed>=12000000000ULL){restore_screen();return;}
    if(q.early_ui)return;
    if(elapsed>2500000000ULL||!enabled()||!valid(1)||!executable_layout()){
        disarm_timer();return;
    }
    uint64_t ui=screen();
    if(!ui)return;
    uint32_t state;
    if(!rd(ui+164,&state,4)||(state!=UINT32_MAX&&state!=3&&state!=4))return;
    disarm_timer();
    if(fade_call(1)&&screen()==ui&&word(ui+164)<=1){
        q.early_ui=ui;
        __atomic_store_n(&armed,2,__ATOMIC_RELEASE);
        logline("PKWARP timed_fade_started");
    }else logline("PKWARP native_fade_fallback");
}
static void transition(MtHookCtx*c,int out){
    if(!owned(R(19))||R(0)!=0||R(1)!=0||!solo())return;
    if(out&&q.fast)disarm_timer();
    if(out&&(q.dimmed||q.committed||!enabled()||R(2)!=19))return;
    if(!out&&!q.dimmed)return;
    uint32_t vec[4];
    if(h->vreg_get(c,0,vec)!=MT_OK)return;
    vec[0]=out?0x3ee66666u:0x3f000000u; // 0,45 puis 0,50 seconde
    if(h->vreg_set(c,0,vec)!=MT_OK){logline("PKWARP fade_duration_refused");return;}
    if(out){
        q.dimmed=1;
        if(h->reg_set(c,2,3)!=MT_OK)logline("PKWARP original_fade_style");
        logline("PKWARP fade_out_450ms");
    }else{
        q.dimmed=0;logline("PKWARP fade_in_500ms");
    }
}
// Journal ciblé des commandes du seul trajet détenu par le mod.
static void command_log(uint64_t script,uint64_t cmd){
    if(!owned(script)||!cmd||cmd==q.last_cmd)return;
    unsigned code=word(cmd);
    if(code>4096)return;
    q.last_cmd=cmd;
    char buf[96]="PKWARP travel_command code=";
    unsigned n=sizeof("PKWARP travel_command code=")-1; // longueur du préfixe
    static const char hex[]="0123456789abcdef";
    for(int i=7;i>=0;i--)buf[n++]=hex[(code>>(i*4))&15];
    buf[n]=0;logline(buf);
}
static void shorten_wait(MtHookCtx*c){
    // 47d044 est la commande d'attente numérique. Le moteur compare
    // s0 (temps écoulé) à s8 (durée demandée) à 47d0c8.
    // Ne toucher ni au watchdog, ni aux commandes de chargement.
    uint64_t script=R(19);
    if(!q.fast||!q.accepted||!owned(script)||!enabled()||
       q.dimmed||q.committed||!valid(1))return;
    uint32_t a[4],b[4];
    if(h->vreg_get(c,0,a)!=MT_OK||h->vreg_get(c,8,b)!=MT_OK)return;
    union {float f;uint32_t u;} elapsed={.u=a[0]},duration={.u=b[0]};
    if(!(elapsed.f>=0.f&&duration.f>elapsed.f&&duration.f<=10800.f))return;
    if(h->time_ns()-q.confirmed_ns<2000000000ULL)return;
    b[0]=a[0];
    if(h->vreg_set(c,8,b)==MT_OK){
        if(!q.wait_logged)logline("PKWARP pre_fade_wait_shortened");
        q.wait_logged=1;
    }
}
static int handle(MtHookCtx*c,unsigned i){
    uint64_t now=h->frame();
    if(q.active&&!q.committed&&now-q.issued>2400){reset();logline("PKWARP expired");}
    if(i==REQUEST){
        // Le jeu vient de poser le suivi. Conserver le même appel et son contexte.
        if(!q.selected||q.active||now!=q.start||!enabled()||
           R(0)||R(1)!=4211||R(3)!=131||!eq(R(2),2,0)||R(4)||R(5)||R(6)||R(7)||
           R(22)!=q.profile||(R(21)&65535)!=q.species||!valid(0)||!executable_layout())return MT_CONTINUE;
        uint16_t key=0;
        if(!rd(q.profile+10768,&key,2)||key<4097||key>4100)return MT_CONTINUE;
        if(h->reg_set(c,3,137)!=MT_OK)return MT_CONTINUE;
        if(h->reg_set(c,1,3774)!=MT_OK){h->reg_set(c,3,131);return MT_CONTINUE;}
        q.active=q.fast=1;q.issued=now;q.runner=0;
        logline("PKWARP direct_request");return MT_CONTINUE;
    }
    if(i==RESULT){
        if(q.fast&&!q.accepted){
            if(R(0)&1){
                q.accepted=1;
                __atomic_store_n(&armed,2,__ATOMIC_RELEASE);
            }
            else {reset();logline("PKWARP direct_rejected");}
        }
        return MT_CONTINUE;
    }
    if(q.fast&&q.accepted&&!q.runner&&(i==OUTGOING||i==ACTOR||i==WAIT||i==COMMAND)){
        uint64_t r=ptr(R(19)+56);
        if(r&&eq(r+16,4,3774)&&eq(r+6790,2,0)&&eq(r+8192,1,0)&&
           enabled()&&valid(1))q.runner=r;
    }
    if(i==COMMAND){
        if(q.fast&&q.accepted&&q.active)command_log(R(19),R(9));
        return MT_CONTINUE;
    }
    if(i==WAIT){shorten_wait(c);return MT_CONTINUE;}
    if(i==DIALOG){dialog(c);return MT_CONTINUE;}
    if(i==OUTGOING||i==INCOMING){transition(c,i==OUTGOING);return MT_CONTINUE;}
    if(i==PROMPT){
        if(q.active)return MT_CONTINUE;
        reset();
        uint64_t d=R(1),a=ptr(d+16);
        uint8_t area=0;
        uint64_t g=ptr(base+0x36e3c50);
        if(!g||!rd(g+48,&area,1))return MT_CONTINUE;
        q.area=area;
        if(enabled()&&R(0)==0&&eq(d,4,67)&&eq(d+8,2,54)&&ptr(d+24)==1&&
           eq(a,4,2)&&R(2)==1&&R(3)==1){
            q.species=word(a+8);q.profile=ptr(world()+56);
            if(!valid(0)){reset();return MT_CONTINUE;}
            q.prompt=1;q.prompt_frame=now;
            logline("PKWARP native_yes_no_local");
        }
        return MT_CONTINUE;
    }
    if(i>=ACTOR){
        if(!q.active)return MT_CONTINUE;
        if(i==ACTOR){
            uint64_t script=R(19),state=word(script+104);
            if(R(28)!=25||state>6)return MT_CONTINUE;
            if(!owned(script)){if(!q.committed&&state==0)logline("PKWARP actor_context_blocked");return MT_CONTINUE;}
            if(R(0)!=0||R(25)!=q.profile||ptr(world()+56)!=q.profile||R(20)!=0){
                if(state==0)logline("PKWARP actor_player_mismatch");
                return MT_CONTINUE;
            }
            if(!(q.stages&(1u<<state))){
                q.stages|=1u<<state;
                if(state==0)logline("PKWARP native_stage_0");
                else if(state==1)logline("PKWARP native_stage_1");
                else if(state==2)logline("PKWARP native_stage_2");
                else if(state==3)logline("PKWARP native_stage_3");
                else if(state==4)logline("PKWARP native_stage_4");
                else if(state==5)logline("PKWARP native_stage_5");
                else logline("PKWARP native_stage_6");
            }
            if(!q.committed){
                if(state!=0||now-q.issued>2400||!enabled())return MT_CONTINUE;
                if(R(26)!=R(29)-48||R(29)!=R(MT_REG_SP)+208){
                    logline("PKWARP actor_stack_mismatch");return MT_CONTINUE;
                }
                if(!prepare(script,R(26),R(29)-52)){
                    logline("PKWARP actor_prepare_blocked");return MT_CONTINUE;
                }
            }else if(q.script!=script||!solo())return MT_CONTINUE;
            // L'acteur est requis par un test interne du script. Réutilisation
            // du joueur uniquement, jamais d'un Pokémon possédant Téléport.
            if(h->reg_set(c,0,q.profile)==MT_OK&&state==0)
                logline("PKWARP helper_check_player_only");
            return MT_CONTINUE;
        }
        if(i==RESOLVE){
            if(q.prepared&&!q.committed&&R(30)==base+0x497db0&&
               R(0)==q.script&&R(1)==q.stackpos&&owned(R(0))){
                if(h->reg_set(c,0,1)==MT_OK){logline("PKWARP native_check_reused");return MT_HANDLED;}
            }
            return MT_CONTINUE;
        }
        if(i==LAND){
            if(q.prepared&&!q.committed&&R(30)==base+0x497dd0&&
               R(1)==q.stackpos&&R(2)==q.stackpos&&
               eq(R(3),2,word(q.profile+10768)&65535u)&&owned(q.script)){
                if(h->reg_set(c,0,1)==MT_OK){logline("PKWARP native_check_reused");return MT_HANDLED;}
            }
            return MT_CONTINUE;
        }
        if(i==COMMIT&&owned(R(19))&&q.prepared&&R(19)==q.script){
            q.committed=1;logline("PKWARP native_destination_committed");
        }
        if(i==PLAYER_MOVE&&owned(R(19))&&q.committed&&R(0)==q.profile)
            logline("PKWARP native_player_move");
        if(i==SKIP_HELPER&&owned(R(19))&&q.committed&&R(19)==q.script&&R(0)==q.profile){
            // L'appel natif précédent a déjà déplacé le joueur. Ne pas effectuer
            // le second déplacement destiné au Pokémon accompagnateur.
            uint64_t noop=ptr(base+0x3642c88);
            if(noop==base+0x516d10&&eq(noop,4,0xd65f03c0)&&h->reg_set(c,8,noop)==MT_OK)
                logline("PKWARP no_companion_moved");
        }
        if(i==FADE&&owned(R(19)))logline("PKWARP fade_in");
        if(i==ARRIVAL&&R(1)==q.runner&&eq(q.runner+16,4,3774)&&eq(R(0),2,0)){
            logline(q.committed?"PKWARP native_sequence_finished":"PKWARP native_sequence_without_destination");
            reset();
        }
        return MT_CONTINUE;
    }
    if(q.active)return MT_CONTINUE;
    if(!enabled()){reset();return MT_CONTINUE;}
    switch(i){
    case DEX:{
        uint64_t raw=R(0),list=R(10),index=R(8),dex=R(19);
        if(!q.prompt||!q.custom||now-q.prompt_frame>=1800||!raw||raw>1023||
           index>=1023||index>=ptr(dex+3392)||!list||list!=ptr(dex+3384)||
           !eq(list+index*2,2,raw)){reset();break;}
        // Même classement que le Pokédex (ba1390). Exclure les silhouettes.
        MtCall status={.x={raw,0}};
        if(h->call_guest(base+0xba0bb8,&status)!=MT_OK||status.x[0]>=2){
            logline("PKWARP dex_blocked");reset();break;
        }
        q.dex=1;q.start=now;break;
    }
    case SELECT:
        if(!q.dex||R(22)!=q.profile||now!=q.start||(R(21)&65535)!=q.species){reset();return MT_CONTINUE;}
        if(!q.custom){logline("PKWARP original_prompt_search_only");reset();return MT_CONTINUE;}
        q.confirmed_ns=h->time_ns();q.selected=1;q.profile=R(22);logline("PKWARP native_yes");break;
    case CANCEL:reset();break;
    case LOOKUP:
        if(!q.selected||now-q.start>20||!eq(R(22),2,q.species))return MT_CONTINUE;
        if(!R(0)||q.npc!=R(0)){reset();return MT_CONTINUE;}
        if(!valid(0)){reset();return MT_CONTINUE;}
        logline("PKWARP local_actor_verified");break;
    case LOCAL:
        if(!q.selected||now-q.start>120)return MT_CONTINUE;
        if((R(23)&65535)!=q.species||(uint32_t)R(0)!=0||!valid(0)){reset();return MT_CONTINUE;}
        q.runner=R(8);q.local=1;logline("PKWARP route_ok");break;
    case FINISH:
        if(!q.local)return MT_CONTINUE;
        q.local=0;
        if(now-q.start>1200||!q.runner||R(1)!=q.runner||R(22)!=q.profile||
           !eq(q.runner+16,4,4211)||!eq(q.runner+6164,4,0)||R(19)!=0||!valid(0)){
            reset();return MT_CONTINUE;
        }
        q.queued=now;q.pending=1;__atomic_store_n(&armed,1,__ATOMIC_RELEASE);
        logline("PKWARP wait_for_native_search_end");break;
    }
    return MT_CONTINUE;
}
static int tick(MtMod*mod,const MtEvent*e,void*u){
    (void)mod;(void)e;(void)u;
    if(!__atomic_load_n(&armed,__ATOMIC_ACQUIRE))return MT_EVENT_CONTINUE;
    if(__atomic_exchange_n(&busy,1,__ATOMIC_ACQUIRE))return MT_EVENT_CONTINUE;
    uint64_t now=h->frame();
    if(__atomic_load_n(&armed,__ATOMIC_ACQUIRE)==2){
        if(seen!=__atomic_load_n(&epoch,__ATOMIC_ACQUIRE))reset();
        else timed_fade();
    }else if(!q.pending||seen!=__atomic_load_n(&epoch,__ATOMIC_ACQUIRE)||!enabled()||
       now-q.queued>120||!q.runner)reset();
    else if(idle())travel();
    else {unsigned a=word(q.runner+8),b=word(q.runner+12);
        if((a!=UINT32_MAX&&(a<6||a>9))||(b!=UINT32_MAX&&(b<6||b>9)))reset();}
    __atomic_store_n(&busy,0,__ATOMIC_RELEASE);return MT_EVENT_CONTINUE;
}
// Hook imbriqué réservé au résolveur de notre propre appel :
 // 4df60c conserve le tampon de destination dans x19, sauvegardé par
 // 4c3ec0 à [x29+40]. Il ne faut jamais changer la cible d'un autre appel.
static int tracking_read(MtHookCtx*c){
    if(!__atomic_load_n(&resolver_armed,__ATOMIC_ACQUIRE))return MT_CONTINUE;
    if(R(30)!=base+0x4df654||R(0)!=0||R(8)!=world()||
       R(9)!=q.profile||R(10)!=47226||R(29)!=R(MT_REG_SP)+32||
       R(1)!=R(29)+48||ptr(R(29)+40)!=q.stackpos||
       !owned(q.script)||!valid(1))return MT_CONTINUE;
    if(R(21)==q.species){resolver_seen=1;return MT_CONTINUE;}
    if(R(21)!=0||!eq(q.profile+47226,2,0))return MT_CONTINUE;
    if(h->reg_set(c,21,q.species)==MT_OK){
        resolver_seen=1;
        logline("PKWARP remembered_target_supplied");
    }
    return MT_CONTINUE;
}
static int observe(MtHookCtx*c,void*u){
    unsigned i=(unsigned)((const char**)u-names);
    if(i==TRACK_READ)return tracking_read(c);
    if(__atomic_exchange_n(&busy,1,__ATOMIC_ACQUIRE))return MT_CONTINUE;
    unsigned e=__atomic_load_n(&epoch,__ATOMIC_SEQ_CST);
    if(e!=seen){reset();seen=e;}
    int rc=handle(c,i);
    __atomic_store_n(&busy,0,__ATOMIC_RELEASE);
    return rc;
}
MT_EXPORT int mod_init(const MtHost *host,MtMod *mod){
    const char*id="24b7f2793553d9d274609fdd0db4b90f";
    if(!host||!MT_HOST_HAS(host,time_ns)||!host->time_ns||!mod||!host->call_guest||!host->vreg_get||!host->vreg_set||!host->mem_write||!host->reg_set||
       !host->game_build_id||!host->module_base||!host->config_bool||!host->mem_read||
       !host->hook||!host->log||!host->reg_get||!host->frame||!host->subscribe)return MT_ERR;
    for(int i=0;i<32;i++)if(host->game_build_id[i]!=id[i])return MT_ERR;
    h=host;m=mod;base=h->module_base("main");if(!base)return MT_ERR;
    if(!executable_layout())logline("PKWARP layout_not_ready_at_init");
    if(h->subscribe(m,"FrameStart",100,tick,0)!=MT_OK||h->subscribe(m,"SaveLoaded",100,clear,0)!=MT_OK||h->subscribe(m,"AreaEntered",100,clear,0)!=MT_OK)return MT_ERR;
    for(unsigned i=0;i<N;i++)if(h->hook(m,names[i],observe,names+i)!=MT_OK)return MT_ERR;
    logline("PKWARP 1.0.0");return MT_OK;
}
