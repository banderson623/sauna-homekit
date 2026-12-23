// Runs SaunaControl against a pretend control box: ON/OFF steps, HEATING lights late, the timer blinks and wraps.
// Run test/run.sh.
#include "SaunaControl.h"
uint32_t NOW=1000; Ser Serial; PanelDecoder P;
// pretend control box
bool on=false,lit=false,hot=false;int timer=90;uint32_t onAt=0,setAt=0,minAt=0,busyTo=0;int pend=0;uint32_t doneAt=0;bool gone=false;int onoff=0,heatedMs=0;bool dead=false;
bool pressing(){return NOW<busyTo;}
bool pressButton(int k,int r){if(pressing()||gone)return false;bool t=k==KEY_TIME_UP||k==KEY_TIME_DOWN;pend=k;doneAt=NOW+(r+10)*21;busyTo=doneAt+(t?120:500);if(k==KEY_ON_OFF)onoff++;return true;}
void boxKey(int k){if(dead)return;if(k==KEY_ON_OFF){on=!on;onAt=NOW;if(on)minAt=NOW;}if(k==KEY_TIME_UP){timer=timer==90?0:timer+1;setAt=NOW;}if(k==KEY_TIME_DOWN){timer=timer?timer-1:90;setAt=NOW;}}
const uint8_t T[]={0x3F,0x0C,0x4F,0x5D,0x4D,0x75,0x77,0x1C,0x7F,0x7D};
void step(){NOW+=10;if(pend&&NOW>=doneAt){boxKey(pend);P.pressed(pend);P.released(pend,150);pend=0;}
  if(on&&NOW-minAt>=60000){minAt+=60000;if(--timer<=0){timer=0;on=false;}}
  bool want=on&&!hot;static uint32_t ch=0;if(want!=lit){if(!ch)ch=NOW;if(NOW-ch>=(want?600u:200u)){lit=want;ch=0;}}else ch=0;
  if(on)heatedMs+=10;
  if(!gone&&NOW%100==0){uint8_t d[14]={};d[0]=0x50|(lit?4:0);d[4]=0x67;d[6]=0x52;bool bl=setAt&&NOW-setAt<5000&&((NOW-setAt)/500)%2;if(!bl){d[8]=T[timer/10];d[10]=T[timer%10];}P.display(d,NOW);}
  if(gone&&P.seen&&NOW-P.lastMs>2000)P.lost();
  sauna.follow(P);controlSauna(P);}
void wait(double s){for(int i=0;i<s*100;i++)step();}
int bad=0;void ck(const char*w,bool ok){printf("%s  %s\n",ok?"PASS":"FAIL",w);bad+=!ok;}
void reset(){sauna.stop();wait(20);if(on){boxKey(KEY_ON_OFF);P.pressed(KEY_ON_OFF);}wait(5);timer=90;setAt=0;wait(8);onoff=0;heatedMs=0;}
int main(){wait(5);
 ck("nothing pressed on its own",onoff==0&&!on);
 sauna.stop();wait(5);ck("off when already off presses nothing",onoff==0&&!on);
 sauna.start();wait(5);ck("heat on: one press, heating",on&&onoff==1&&sauna.sessionOn&&sauna.startedHere);
 sauna.start();wait(5);ck("on again while on: no press",on&&onoff==1);
 sauna.stop();wait(6);ck("heat off: one press, off",!on&&onoff==2&&!sauna.sessionOn);
 reset();sauna.start();wait(5);hot=true;wait(5);ck("at target: still a session",sauna.sessionOn&&!sauna.heatersOn);sauna.stop();wait(8);ck("off while heaters are cycled off",!on);hot=false;
 reset();P.sessionOn=true;wait(1);sauna.stop();wait(12);ck("off with a wrong guess: ends up off",!on);
 reset();sauna.start();wait(0.3);sauna.stop();wait(12);ck("on then off right away: ends up off",!on);
 reset();dead=true;sauna.start();wait(10);ck("box ignores it: one try, tile goes off",onoff==1&&sauna.heatWant<0&&!sauna.sessionOn);dead=false;
 reset();sauna.setTimer(45);uint32_t t=NOW;while(sauna.timerGoal>0&&NOW-t<200000)step();printf("      90 to 45 took %.0f s\n",(NOW-t)/1000.0);wait(8);ck("timer set to 45",timer==45&&sauna.timerMin==45);
 sauna.setTimer(60);wait(60);ck("timer up to 60",timer==60);
 reset();sauna.start();wait(5);wait(31*60);ck("topped up at 30 min",timer>85&&on);wait(85*60);ck("still on at 1:56",on);wait(6*60);ck("off by about 2 hours",!on);printf("      heat was on %.1f min, %d ON/OFF presses\n",heatedMs/60000.0,onoff);
 wait(30*60);ck("stays off after",!on);
 reset();boxKey(KEY_ON_OFF);wait(5);timer=70;wait(15*60);ck("started at the panel: timer left alone",timer<=56&&on);sauna.setTimer(90);wait(40);ck("started at the panel: more time refused",timer<60);sauna.stop();wait(8);ck("started at the panel: can be turned off",!on);
 reset();gone=true;wait(5);sauna.start();wait(5);ck("no signal: start is dropped",onoff==0);gone=false;wait(10);ck("and doesn't go out later",!on&&onoff==0);
 printf(bad?"%d FAILED\n":"ALL PASSED\n",bad);return bad;}
