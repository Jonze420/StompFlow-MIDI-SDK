/* host test of the shared core + two linked engines cannot live in one file (statics), so link is tested by loopback */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>
typedef struct { const char *id,*name; float min,max,def; const char*unit; int steps; const char*const*choices; } tp;
#define MW_PARAM tp
static float VAL[256];
#define MW_GET(p) VAL[p]
#define MW_SET(p,v) (VAL[p]=(v))
#define MW_BIG
#include "mwave_core.h"
#include "mwave_link.h"
static float L[256],R[256],I[256];
static int bad; static double peak,sum; static int fails;
static void run(double sec,int in){ peak=sum=0; long n=(long)(sec*SR_/256); for(long i=0;i<n;i++){ for(int k=0;k<256;k++) I[k]=in?0.5f*sinf((i*256+k)*0.03f):0; mw_render(in?I:0,0,L,R,256,0); for(int k=0;k<256;k++){ if(!isfinite(L[k])||!isfinite(R[k])) bad++; double a=fabs(L[k]); if(a>peak)peak=a; sum+=L[k]*L[k]; } } sum=sqrt(sum/(n*256)); }
#define OK(c,...) do{ if(!(c)){fails++;printf("FAIL ");}else printf("ok   "); printf(__VA_ARGS__); printf("\n"); }while(0)
static unsigned char M[12000][3]; static int mn; static void outm(uint8_t a,uint8_t b,uint8_t c){ if(mn<12000){M[mn][0]=a;M[mn][1]=b;M[mn][2]=c;mn++;} }
int main(int c,char**v){ float sr=c>1?atof(v[1]):44100;
 for(int i=0;i<P_COUNT;i++)VAL[i]=PARAMS[i].def; mw_init(sr);
 double e=0; for(float x=-20;x<20;x+=.01f) e=fmax(e,fabs(mw_exp2(x)/exp2(x)-1)); OK(e<1e-5,"exp2 rel err %.1e",e);
 e=0; for(float x=-3;x<3;x+=.001f) e=fmax(e,fabs(mw_sin(x)-sin(2*M_PI*x))); OK(e<2e-3,"sin err %.1e",e);
 e=0; for(float x=.001f;x<20000;x*=1.01f) e=fmax(e,fabs(mw_log2(x)-log2(x))); OK(e<1e-4,"log2 err %.1e",e);
 run(.2,0); OK(peak<1e-6,"silent at rest: %.2e",peak);
 mw_key(60,.8f); run(.5,0); OK(peak>.05&&peak<=.951,"key sounds: peak %.3f rms %.3f",peak,sum); mw_key(60,0); run(8,0); run(.5,0); OK(sum<1e-4,"tail dies: %.1e",sum);
 for(int p=0;p<N_FACTORY+N_USER;p++){ mw_preset(p); mw_key(48,.9f); mw_key(55,.9f); run(.6,0); double pk=peak,s=sum; mw_key(48,0); mw_key(55,0); run(3,0); OK(pk>.03&&s>.008,"preset %2d %-16s peak %.3f rms %.3f",p,FACTORY[p].name,pk,s);} 
 mw_preset(0);
 srand(1); for(int t=0;t<400;t++){ for(int i=0;i<P_COUNT;i++) VAL[i]=PARAMS[i].min+(PARAMS[i].max-PARAMS[i].min)*(rand()%5==0?(rand()&1):rand()/(float)RAND_MAX); mw_run_want=rand()&1; mw_key(rand()%128,(rand()%128)/127.f); mw_key(rand()%128,(rand()%2)?.9f:0); mw_hit(rand()%6,1); if(rand()%4==0) mw_loop_cmd(1+rand()%3); mw_bend=rand()/(float)RAND_MAX*2-1; run(.08,1); if(peak>.951) fails++,printf("FAIL peak %f\n",peak);} OK(!bad,"random abuse: %d bad samples",bad);
 mw_panic_req++; mw_run_want=0; mw_loop_cmd(3); for(int i=0;i<P_COUNT;i++)VAL[i]=PARAMS[i].def; VAL[P_REVMIX]=0;VAL[P_DLYMIX]=0; run(12,0); run(.5,0); OK(sum<1e-4,"silent again: %.1e",sum);
 mw_run_want=1; run(4,0); OK(sum>.01,"sequencer plays rms %.3f step %d scene %d",sum,mw_step_now,mw_scene_now); mw_run_want=0; run(4,0); run(.3,0); OK(sum<1e-4,"stop silences: %.1e",sum);
 /* looper, free */ mw_key(60,1); mw_loop_cmd(1); run(1,0); mw_loop_cmd(1); mw_key(60,0); run(.1,0); uint32_t ln=mw_llen; OK(mw_lstate==LP_PLAY&&fabs(ln*(double)MW_LOOP_DIV/SR_-1)<.02,"loop len %.3fs",ln*(double)MW_LOOP_DIV/SR_); run(5,0); OK(sum>.01,"loop plays %.3f",sum); mw_loop_cmd(3); run(1,0); run(.2,0); OK(sum<1e-4,"loop cleared");
 /* looper, on the bar */ mw_run_want=1; run(.5,0); mw_loop_cmd(1); run(.5,0); OK(mw_lstate==LP_EMPTY&&mw_larm,"armed, waits for the bar"); run(1.9,0); OK(mw_lstate==LP_REC,"recording"); mw_loop_cmd(1); run(2.1,0); double want=240.0/VAL[P_TEMPO]; OK(mw_lstate==LP_PLAY,"closed"); double got=mw_llen*(double)MW_LOOP_DIV/SR_; OK(fabs(got/want-floor(got/want+.5))<.005&&got>0,"loop is whole bars: %.4f s",got); mw_loop_cmd(3); mw_run_want=0; run(1,0);
 /* arp */ VAL[P_TEMPO]=120; VAL[P_ARP]=1; mw_key(60,1); mw_key(64,1); int seen=0,last=-1; for(int i=0;i<(int)(2*SR_/256);i++){ run(257/SR_,0); if(arp_last!=last){last=arp_last;seen++;} } OK(seen>=14&&seen<=18,"arp: %d notes in 2 s (16 expected)",seen); mw_key(60,0); mw_key(64,0); run(5,0); run(.2,0); OK(sum<1e-4,"arp stops");VAL[P_ARP]=0;
 VAL[P_HOLD]=1; mw_key(60,1); mw_key(60,0); run(1,0); OK(sum>.01,"hold keeps it"); mw_key(62,1); mw_key(62,0); run(.1,0); int act=0; for(int i=0;i<MW_VOICES;i++) act+=mw_v[i].stage&&mw_v[i].stage!=3; OK(act==1,"hold swaps: %d held",act); VAL[P_HOLD]=0; run(6,0); run(.2,0); OK(sum<1e-4,"hold off releases");
 /* layers, gate, retrig, rate, tools */
 VAL[P_DRUMON]=1; VAL[P_OSC1]=VAL[P_OSC2]=VAL[P_SUB]=VAL[P_NOISE]=0; mw_key(48,1); run(.3,0); double none=sum; mw_key(48,0); run(1,0); VAL[P_ACID]=1; mw_key(48,1); run(.25,0); double ac=sum; run(1,0); run(.2,0); OK(none<1e-4&&ac>.01&&sum<ac*.02,"303 layer: %.4f, a second later %.5f",ac,sum); mw_key(48,0); VAL[P_ACID]=0; run(1,0);
 VAL[P_PAD]=1; mw_key(48,1); run(.05,0); double p0=sum; run(.5,0); double p1=sum; mw_key(48,0); run(.2,0); double p2=sum; run(3,0); run(.1,0); OK(p1>p0*1.5&&p2>p1*.1&&sum<1e-4,"pad swells %.4f -> %.4f, rings on %.4f, ends %.1e",p0,p1,p2,sum); VAL[P_PAD]=0; for(int i=0;i<P_COUNT;i++)VAL[i]=PARAMS[i].def; VAL[P_REVMIX]=VAL[P_DLYMIX]=0;
 VAL[P_EGATE]=0; VAL[P_VOICING]=0; VAL[P_DECAY]=.5f; mw_key(60,1); mw_key(60,0); run(.1,0); double g0=sum; run(2,0); run(.1,0); OK(g0>.01&&sum<1e-4,"gate mode off: a tap plays its decay out: %.3f",g0); mw_key(60,1); run(2,0); run(.1,0); OK(sum<1e-4,"and a held key ends too"); mw_key(60,0); VAL[P_EGATE]=1;
 for(int d=0;d<3;d++){ VAL[P_SDIV]=d; mw_run_want=1; int st=-9,n=0; long fr=(long)(SR_*4/256); for(long i=0;i<fr;i++){ run(257/SR_,0); if(mw_step_now!=st){st=mw_step_now;n++;} } mw_run_want=0; run(.1,0); double exp=4*VAL[P_TEMPO]/60*(d==0?2:d==1?4:8); OK(fabs(n-exp)<2,"rate div %s: %d steps in 4 s (%.0f expected)",C_SDIV[d],n,exp);} VAL[P_SDIV]=1;
 mw_scenes_default(); int on=0; mw_tool(0,T_EUCLID); for(int i=0;i<16;i++) on+=mw_sc[0].flags[i]&1; OK(on==7,"euclid: %d of 16",on); int a0=mw_sc[0].note[3],f0=mw_sc[0].flags[3]; mw_tool(0,T_ROTL); OK(mw_sc[0].note[2]==a0&&mw_sc[0].flags[2]==f0,"rotate"); mw_tool(0,T_ROTR); OK(mw_sc[0].note[3]==a0,"and back"); mw_tool(0,T_MARKOV); mw_tool(0,T_808); OK(mw_sc[0].drum[0][6]==2&&mw_sc[0].drum[5][15]==0,"808 kit"); mw_tool(0,T_CLEAR); mw_tool(0,T_NODRUMS); run(3,0); mw_run_want=1; run(2,0); OK(sum<1e-4,"cleared is silent %.1e",sum); mw_run_want=0; mw_scenes_default();
 for(int i=0;i<40;i++){ mw_randomize(); mw_key(50,1); run(.1,0); if(peak>.951||bad)fails++; mw_key(50,0);} OK(!bad,"40 randomized sounds stay in range"); mw_panic_req++; run(6,0);
 for(int i=0;i<P_COUNT;i++)VAL[i]=PARAMS[i].def;
 /* link: dump, scramble, take it back */
 lk_known(); mn=0; while(lk_poll(outm)){} lk_known(); mn=0; for(int i=0;i<40;i++)lk_poll(outm); OK(mn==0,"nothing to say when nothing changed (%d)",mn);
 for(int i=0;i<P_COUNT;i++) if(lk_shared(i)) VAL[i]=mw_from01(i,(float)(rand()%1000)/999.f); mw_sc[2].note[5]=77; mw_sc[2].flags[5]=5; mw_sc[1].drum[3][9]=2; mw_scene_sel=2;
 float keep[256]; memcpy(keep,VAL,sizeof keep); lk_push=1; mn=0; int idle=0,calls=0; while(idle<12){ if(!lk_poll(outm)) idle++; else idle=0; calls++; } int msgs=mn;
 for(int i=0;i<P_COUNT;i++) if(lk_shared(i)) VAL[i]=PARAMS[i].def; mw_sc[2].note[5]=1; mw_sc[2].flags[5]=0; mw_sc[1].drum[3][9]=0; mw_scene_sel=0; lk_known();
 for(int i=0;i<mn;i++) lk_recv(M[i][0],M[i][1],M[i][2]); double we=0; int wi=0; for(int i=0;i<P_COUNT;i++) if(lk_shared(i)){ double d=fabs(mw_to01(i,VAL[i])-mw_to01(i,keep[i])); if(d>we)we=d,wi=i; }
 OK(we<2e-4&&mw_sc[2].note[5]==77&&mw_sc[2].flags[5]==5&&mw_sc[1].drum[3][9]==2&&mw_scene_sel==2,"full dump arrives: %d messages, worst %.1e (%s)",msgs,we,PARAMS[wi].id);
 mn=0; for(int i=0;i<40;i++) lk_poll(outm); OK(mn==0,"no echo after receiving (%d)",mn);
 VAL[P_CUTOFF]=777; mn=0; for(int i=0;i<12;i++) lk_poll(outm); OK(mn==6,"one knob = one value (%d messages)",mn);
 for(int i=0;i<P_COUNT;i++)VAL[i]=PARAMS[i].def; VAL[P_DIST]=40; VAL[P_ACID]=VAL[P_PAD]=1; VAL[P_VOICING]=0; mw_run_want=1; for(int i=0;i<8;i++) mw_key(48+3*i,1); clock_t t=clock(); run(20,0); printf("cpu: %.2f%% of one core here, all voices + drums + pedals\n",100.0*(clock()-t)/CLOCKS_PER_SEC/20);
 printf("rev used %ld of %d\n",(long)(mw_ab[MW_FXCH-1][MW_APS-1]+mw_an[MW_FXCH-1][MW_APS-1]-mw_rv),(int)MW_REV_N);
 printf(fails?"%d FAILED\n":"all passed\n",fails); return fails; }
