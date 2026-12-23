// Runs SaunaControl against a pretend control box: ON/OFF steps, HEATING lights late, the timer blinks and wraps.
// Run test/run.sh.
#include "SaunaControl.h"

uint32_t NOW=1000; Ser Serial; PanelDecoder P;
// pretend control box
bool on = false, lit = false, hot = false, gone = false, dead = false, asleep = false;
int timer = 90, target = 120, onoff = 0;
uint32_t setAt = 0, setTempAt = 0, minAt = 0, heatedMs = 0;
// how its held arrows behave
int debounceMs = 60, repeatAfter = 800, repeatStart = 200, repeatFast = 50;
bool tempWraps = false;
// what the firmware is pressing
int key = 0;
uint32_t downAt = 0, upAt = 0, freeAt = 0, busyTo = 0, nextRepeat = 0;
bool counted = false, watching = false;
int readsHeld = 0, wrapped = 0, falseReady = 0;
ButtonHold hold;

bool pressing() { return NOW < busyTo; }
bool start(int k, int reads) {
  if (pressing() || gone) return false;
  bool arrow = k != KEY_ON_OFF && k != KEY_EXTERIOR && k != KEY_INTERIOR;
  int idle = arrow ? 2 : 5;
  key = k; counted = false; readsHeld = reads;
  downAt = NOW + idle * 20; upAt = downAt + reads * 20; freeAt = upAt + idle * 20; busyTo = freeAt + (arrow ? 60 : 500);
  if (k == KEY_ON_OFF) onoff++;
  return true;
}
bool pressButton(int k, int reads) { return start(k, reads); }
bool holdButton(int k, int from, int to, int s) { if (!start(k, 600)) return false; hold.start(from, to, s, NOW); return watching = true; }
void releaseHold() { if (watching) { watching = false; upAt = NOW; freeAt = NOW + 40; busyTo = freeAt + 60; } }
void boxKey(int k) {
  if (dead) return;
  if (asleep) { if (k == KEY_ON_OFF) asleep = false; return; }
  if (k == KEY_ON_OFF) { on = !on; if (on) minAt = NOW; }
  if (k == KEY_TIME_UP) { if (timer == 90) wrapped++; timer = timer == 90 ? 0 : timer + 1; setAt = NOW; }
  if (k == KEY_TIME_DOWN) { timer = timer ? timer - 1 : 90; setAt = NOW; }
  if (k == KEY_TEMP_UP) { target = target < 158 ? target + 1 : tempWraps ? 67 : 158; setTempAt = NOW; }
  if (k == KEY_TEMP_DOWN) { target = target > 67 ? target - 1 : tempWraps ? 158 : 67; setTempAt = NOW; }
}
const uint8_t T[] = {0x3F, 0x0C, 0x4F, 0x5D, 0x4D, 0x75, 0x77, 0x1C, 0x7F, 0x7D};
const uint8_t D[] = {0x7E, 0x12, 0x5D, 0x57, 0x33, 0x67, 0x6F, 0x52, 0x7F, 0x77};
void step() {
  NOW += 10;
  if (key && NOW >= downAt && NOW < upAt) {
    if (key == KEY_TEMP_UP || key == KEY_TEMP_DOWN) P.held(key, NOW);
    uint32_t held = NOW - downAt;
    if (!counted && held >= (uint32_t)debounceMs) { counted = true; boxKey(key); nextRepeat = downAt + repeatAfter; }
    if (repeatAfter && key != KEY_ON_OFF && counted && NOW >= nextRepeat) { boxKey(key); nextRepeat = NOW + (held > 2500 ? repeatFast : repeatStart); }
  }
  if (key && NOW >= freeAt) { P.pressed(key); P.released(key, 150); key = 0; watching = false; }
  if (on && NOW - minAt >= 60000) { minAt += 60000; if (--timer <= 0) { timer = 0; on = false; } }
  bool want = on && !hot;
  static uint32_t ch = 0;
  if (want != lit) { if (!ch) ch = NOW; if (NOW - ch >= (want ? 600u : 200u)) { lit = want; ch = 0; } } else ch = 0;
  if (on) heatedMs += 10;
  bool arrowDown = key && NOW >= downAt && NOW < upAt;
  if (!gone && NOW % 100 == 0) {
    uint8_t d[14] = {};
    if (asleep) P.display(d, NOW);
    else {
    d[0] = 0x50 | (lit ? 4 : 0);
    bool st = setTempAt && NOW - setTempAt < 5000, sm = setAt && NOW - setAt < 5000;
    bool bt = st && !arrowDown && ((NOW - setTempAt) / 500) % 2, bm = sm && !arrowDown && ((NOW - setAt) / 500) % 2;
    int t = st ? target : 57;
    if (!bt) { d[2] = t >= 100 ? 0x12 : 0; d[4] = D[t / 10 % 10]; d[6] = D[t % 10]; }
    if (!bm) { d[8] = T[timer / 10]; d[10] = T[timer % 10]; }
    P.display(d, NOW);
    if (watching && hold.done(key == KEY_TEMP_UP || key == KEY_TEMP_DOWN ? tempIn(d) : timerIn(d), NOW)) releaseHold();
    }
  } else if (watching && NOW % 20 == 0 && hold.done(BLANK, NOW)) releaseHold();
  if (gone && P.seen && NOW - P.lastMs > 2000) P.lost();
  sauna.follow(P);
  controlSauna(P);
  if (sauna.currentC > 20) falseReady++;
}
void wait(double s){for(int i=0;i<s*100;i++)step();}
int bad=0;void ck(const char*w,bool ok){printf("%s  %s\n",ok?"PASS":"FAIL",w);bad+=!ok;}
void reset(){sauna.stop();wait(20);if(on){boxKey(KEY_ON_OFF);P.pressed(KEY_ON_OFF);}wait(5);timer=90;target=120;setAt=0;setTempAt=0;wait(8);onoff=0;heatedMs=0;}
int main(){wait(5);
 falseReady=0;ck("nothing pressed on its own",onoff==0&&!on);
 sauna.stop();wait(5);ck("off when already off presses nothing",onoff==0&&!on);
 sauna.start();wait(5);ck("heat on: one press, heating",on&&onoff==1&&sauna.sessionOn&&sauna.startedHere);
 sauna.start();wait(5);ck("on again while on: no press",on&&onoff==1);
 sauna.stop();wait(6);ck("heat off: one press, off",!on&&onoff==2&&!sauna.sessionOn);
 reset();sauna.start();wait(5);hot=true;wait(5);ck("at target: still a session",sauna.sessionOn&&!sauna.heatersOn);sauna.stop();wait(8);ck("off while heaters are cycled off",!on);hot=false;
 reset();P.sessionOn=true;wait(1);sauna.stop();wait(12);ck("off with a wrong guess: ends up off",!on);
 reset();sauna.start();wait(0.3);sauna.stop();wait(12);ck("on then off right away: ends up off",!on);
 reset();dead=true;sauna.start();wait(10);ck("box ignores it: one try, tile goes off",onoff==1&&sauna.heatWant<0&&!sauna.sessionOn);dead=false;
 reset();sauna.timerGoal=45;uint32_t t=NOW;while(sauna.timerGoal>0&&NOW-t<200000)step();printf("      90 to 45 took %.0f s\n",(NOW-t)/1000.0);wait(8);ck("timer set to 45",timer==45&&sauna.timerMin==45);
 sauna.timerGoal=60;wait(60);ck("timer up to 60",timer==60);
 reset();sauna.start();wait(5);wait(31*60);ck("topped up at 30 min",timer>85&&on);wait(85*60);ck("still on at 1:56",on);wait(6*60);ck("off by about 2 hours",!on);printf("      heat was on %.1f min, %d ON/OFF presses\n",heatedMs/60000.0,onoff);
 wait(30*60);ck("stays off after",!on);
 reset();boxKey(KEY_ON_OFF);wait(5);timer=70;wait(15*60);ck("started at the panel: timer left alone",timer<=56&&on);sauna.stop();wait(8);ck("started at the panel: can be turned off",!on);
 reset();gone=true;wait(5);sauna.start();wait(5);ck("no signal: start is dropped",onoff==0);gone=false;wait(10);ck("and doesn't go out later",!on&&onoff==0);

 reset();asleep=true;wait(2);onoff=0;sauna.wakeWant=true;wait(8);ck("light from fully off: one press, awake, no heat",!asleep&&!on&&onoff==1);sauna.wakeWant=true;wait(8);ck("already awake: no press",!on&&onoff==1);
 reset();asleep=true;wait(2);onoff=0;sauna.start();wait(12);ck("heat from fully off: wakes, then heats",on&&onoff==2&&sauna.sessionOn&&sauna.startedHere);sauna.stop();wait(8);ck("and it turns off again",!on);
 reset();sauna.start();wait(40);ck("target is 157 after heat on",target==157&&on);sauna.stop();wait(8);
 reset();sauna.start();wait(4);sauna.stop();wait(6);ck("heat off while the target is being set",!on&&!sauna.targetWant);wait(10);
 struct{const char*n;int deb,after,s,f;bool w;}B[]={{"slow repeat",60,800,250,250,false},{"typical",60,800,200,50,false},{"very fast",60,500,100,20,true},{"no repeat",60,0,0,0,false},{"needs a longer press",110,800,200,50,true}};
 for(auto&b:B){debounceMs=b.deb;repeatAfter=b.after;repeatStart=b.s;repeatFast=b.f;tempWraps=b.w;
  int from[]={90,20,60,5,88,30},to[]={20,90,90,85,90,33};bool ok=true;double tot=0,worst=0;wrapped=0;
  for(int i=0;i<6;i++){reset();timer=from[i];wait(3);sauna.timerGoal=to[i];uint32_t t0=NOW;while(sauna.timerGoal>0&&NOW-t0<200000)step();double d=(NOW-t0)/1000.0;tot+=d;worst=max(worst,d);wait(7);ok=ok&&timer==to[i];}
  int tt[]={67,100,158,157,140};double tw=0;
  for(int x:tt){reset();target=x;sauna.start();wait(3);uint32_t t0=NOW;while(sauna.targetWant&&NOW-t0<200000)step();tw=max(tw,(NOW-t0)/1000.0);ok=ok&&target==157&&on;sauna.stop();wait(12);}
  char m[160];snprintf(m,160,"%s: every goal reached (timer worst %.0f s, target worst %.0f s, %d wraps)",b.n,worst,tw,wrapped);ck(m,ok&&!on);}
 ck("the target never showed up as the temperature",falseReady==0);
 struct{float h,s;const char*n;}K[]={{0,0,"white"},{30,35,"white"},{220,15,"white"},{0,100,"red"},{350,90,"red"},{28,100,"orange"},{55,100,"yellow"},{130,80,"green"},{230,100,"blue"},{275,100,"purple"},{305,90,"purple"}};
 bool colors=true;for(auto&k:K)colors=colors&&!strcmp(INTERIOR[nearestInterior(k.h,k.s)].name,k.n);ck("picked colors go to the closest one",colors);
 printf(bad?"%d FAILED\n":"ALL PASSED\n",bad);return bad;}
