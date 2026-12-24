#include <cstring>
#include <vector>
#include <cassert>
#include <fstream>
#include "../src/face.h"
using namespace lounge;
std::vector<std::pair<string,Params>> events;
void record(const char* action,const Params& args){events.emplace_back(action,args);}
int main(){
  Dial d;
  d.sample(3.50, true);assert(!d.warningVisible && d.battery==2);
  d.sample(4.73);assert(d.battery==Dial::SUPPLY_5V && !d.low());
  d.sample(3.50);assert(d.low() && d.warningVisible);
  d.sample(4.74);assert(!d.warningVisible && !d.low());
  d.sample(3.92);assert(d.battery==3);
  d.connection(true);
  d.send=record;
  for(auto &s:d.st)s="off";
  for(int field=APPLE_TITLE;field<TOTAL;field++)d.st[field].clear();
  d.st[INTENT]=routes[0];d.st[LEVEL]="0.17";d.st[MUTED]="False";d.st[TEMPERATURE]="18.3";
  d.st[TV_INPUT]=d.st[PJ_INPUT]="Apple TV";
  d.tick(1000,13,16);
  static uint16_t p[360*360];
  Face face{p};
  std::ofstream out("art/generated/screens.bin",std::ios::binary);
  auto show=[&](Page page){d.page=page;face.render(d);out.write((char*)p,sizeof p);};
  show(HOME);
  for(int n=0;n<4;n++){d.focus=n;show(MODES);}
  d.st[RECEIVER]=d.st[SCREEN]=d.st[EPSON]="on";d.st[APPLE]="playing";d.st[COLOR_MODE]="Cinema";
  d.st[NIGHT]="on";
  show(HOME);show(SOUND);show(VOLUME);
  for(int n=0;n<4;n++){d.room=n;show(ROOM);}
  d.adjust=2;show(FAN);d.st[LIGHT]="on";show(CEILING);d.adjust=45;d.room=2;show(DIM);show(STOP);
  d.st[APPLE]="off";show(CLOCK);d.st[PS5]="on";d.st[PJ_INPUT]=d.st[TV_INPUT]="PlayStation 5";show(HOME);
  d.room=3;d.hue=2;show(HUE);d.st[TV]="on";d.room=3;show(ROOM);
  Dial orig=d;
  for(int lang=0;lang<3;lang++){
    d=orig;d.st[TV]="off";d.language=lang;
    if(!lang)d.sample(4.73);
    show(SETTINGS);show(CHOICE);d.setting=1;show(CHOICE);d.setting=2;show(CHOICE);
    d.st[COLOR_MODE]="Bright Cinema";show(HOME);show(SOUND);
    d.adjust=2;show(FAN);show(CEILING);show(STOP);
    d.room=1;show(ROOM);d.room=3;show(ROOM);d.hue=0;show(HUE);
    d.focus=2;show(MODES);d.style=1;show(CLOCK);
    d.st[EPSON]=d.st[SCREEN]=d.st[RECEIVER]="off";show(HOME);
    d.sample(3.57);show(HOME);d.tick(5000,12,0);show(HOME);
    d.style=0;show(CLOCK);
    d.tap(180,182);d.tap(240,49);assert(d.page==SETTINGS);
    d.tap(180,107);assert(d.page==CHOICE);
    d.turn(1,5100);assert(d.language==lang && d.choice==(lang+1)%3);
    d.tap(180,107+(lang+1)%3*72);assert(d.page==SETTINGS && d.language==(lang+1)%3);
    d.tap(180,149);d.tap(180,215);assert(d.style==1);
    d.tap(180,207);assert(d.setting==VOLUME_STEP && d.choice==1);
    d.tap(180,251);assert(d.stepIndex==2 && d.page==SETTINGS);
    d.tap(180,265);assert(d.page==TIMERS && d.setting==SHOW_CLOCK);
    d.tap(180,107);d.tap(180,91);assert(d.delayIndex==0 && d.page==TIMERS);
    d.tap(180,251);assert(d.choice==2 && d.setting==DEEP_DELAY);
    d.tap(180,149);assert(d.sleepIndex==1 && d.page==TIMERS);
    d.turn(1,5300);assert(d.setting==SHOW_CLOCK);
    d.tap(180,40);assert(d.setting==TIMER_MENU && d.page==SETTINGS);
    Dial restored;restored.restore(d.preferences(),d.tuning());
    assert(restored.stepIndex==2 && restored.sleepIndex==1);
    assert(restored.language==(lang+1)%3 && restored.style==1 && restored.delayIndex==0);
    d.tap(180,40);assert(d.page==HOME);
    d.sample(3.91);d.tick(36000,12,0);assert(d.page==CLOCK);
    d.connection(false);d.tap(180,49);assert(d.page==SETTINGS);
    d.tap(180,107);d.turn(1,37000);d.tap(180,45);assert(d.language==(lang+1)%3);
    d.tap(180,45);assert(d.page==HOME && events.empty());
  }
  d=orig;
  d.st[TV]="off";d.st[APPLE]="playing";d.st[APPLE_FEATURES]="450487";
  d.st[APPLE_TITLE]="Interstellar";d.st[APPLE_INFO]="Apple TV+";
  show(CLOCK);
  d.st[APPLE]="paused";d.st[SONOS]="playing";d.st[SONOS_FEATURES]="8321599";
  d.st[SONOS_INFO]="AirPlay";d.st[SONOS_TITLE]="Midnight City";d.st[SONOS_ARTIST]="M83";
  d.st[SONOS_ALBUM]="Hurry Up, We're Dreaming";d.st[SONOS_SHUFFLE]="on";d.st[SONOS_REPEAT]="all";
  assert(d.media()==APPLE);
  d.st[SCREEN]=d.st[EPSON]="off";assert(d.media()==SONOS);show(CLOCK);
  d.st[SONOS_TITLE]="Пісня, яка має неймовірно довгу назву";d.st[SONOS_ARTIST]="Океан Ельзи";
  d.st[SONOS_ALBUM]="Земля";d.st[SONOS_REPEAT]="one";show(CLOCK);
  d.st[SONOS]="paused";d.st[SONOS_FEATURES]="16384";show(CLOCK);
  d.st[SONOS]="playing";d.st[SONOS_FEATURES]="8321599";
  d.tap(84,223);assert(events.back().first=="media_player.media_previous_track" && events.back().second.at("entity_id")==player);
  d.tap(276,223);assert(events.back().first=="media_player.media_next_track");
  d.tap(123,293);assert(events.back().second.at("shuffle")=="false");
  d.tap(237,293);assert(events.back().second.at("repeat")=="off");
  d.tap(180,223);assert(events.back().first=="media_player.media_pause");
  d.st[TV]="on";d.tap(180,223);assert(events.back().first=="media_player.media_play" && events.back().second.at("entity_id")==applePlayer);
  events.clear();d.st[TV]="off";d.down(180,223,4500);d.set(APPLE,"playing");d.release(4600);assert(events.empty());
  d.st[APPLE]="off";d.st[SONOS_INFO]="TV";assert(d.media()==TOTAL);
  d=orig;d.st[TV]="off";d.hue=allLights;d.room=3;show(HUE);d.room=2;show(HUE);
  for(int n=4;n<7;n++){d.room=n;show(ROOM);d.tap(180,140);assert(events.back().second.at("entity_id")==switches[n-4]);}
  d.setting=TIMER_MENU;show(SETTINGS);d.setting=SCREEN_OFF;show(CHOICE);d.setting=SHOW_CLOCK;show(CHOICE);
  for(int k:{2,3}){
    d.room=k;d.go(ROOM);d.tap(180,145);assert(d.page==HUE && d.hue==allLights);
    d.tap(180,145);assert(d.page==DIM);
    events.clear();d.turn(1,5000);d.turn(1,5030);assert(events.empty());d.tick(5150,14,55);
    assert(events.size()==4);
    for(int j=0;j<4;j++)assert(events[j].second.at("entity_id")== (k==3?accents[j]:walls[j]) && events[j].second.at("brightness_pct")=="10");
    show(DIM);
    events.clear();d.turn(1,5200);d.st[TV]="on";d.tick(5350,14,55);
    assert(events.size()==(k==3?0:4));d.st[TV]="off";
  }
  events.clear();
  for(int b:{-2,0,1,2,4}){
    Dial t=orig;t.go(HOME);t.battery=b;t.delayIndex=0;t.offIndex=0;
    t.tick(11000,16,0);assert((t.page==CLOCK)==(b<0 || b>1));
    t.tick(31000,16,0);assert(t.stage==(b<0||b>=2?DARK:DOZE));
    t.tick(50000,16,0);assert(t.stage==DOZE);
    t.down(180,150,51000);t.release(51100);assert(t.stage==LIT && t.page==HOME && events.empty());
    t.tick(600000,16,0);assert(t.stage==(b==-2?DOZE:DEEP));
  }
  Dial t=orig;t.sample(3.9);t.go(HOME);t.tick(80000,17,0);t.turn(1,80001);assert(t.stage==LIT && t.want==-1);
  t.updating=true;t.tick(900000,17,0);assert(t.stage==LIT);
  t.restore(16);assert(t.delayIndex==2 && t.offIndex==2);
  d=orig;
  d.tap(180,290);assert(d.page==ROOM && events.empty());
  d.go(DIM);d.tap(180,290);assert(events.empty());
  d.st[TV]="off";d.go(HOME);
  for(int i=0;i<4;i++){
    Dial t=d;t.go(HOME);t.st[RECEIVER]=t.st[EPSON]=t.st[SCREEN]="off";
    t.tap(180,290);assert(t.page==MODES);t.turn(i,2000);events.clear();
    t.tap(180,287);assert(events.size()==1&&events.back().first==routeScript&&events.back().second.at("route")==routes[i]);
    t.tap(180,287);assert(events.size()==1);
  }
  d.openModes();d.turn(-2,2000);d.tap(180,280);assert(events.back().first==moveScript&&events.back().second.at("display")=="TV");
  d.pending=-1;d.go(HOME);events.clear();d.down(180,152,3000);d.motion(295,146);d.release(3200);assert(d.page==ROOM&&events.empty());
  d.room=0;d.tap(180,155);assert(d.page==FAN);
  d.turn(1,3300);d.turn(1,3400);assert(events.empty());
  d.tap(180,280);assert(events.back().second.at("percentage")=="66");
  d.go(HOME);d.turn(1,4000);d.turn(1,4080);d.tick(4220,13,16);
  assert(events.back().second.at("volume_level")=="0.20");
  d.tick(6000,13,16);assert(d.page==HOME);
  d.tap(240,284);assert(d.page==STOP);d.tap(120,250);assert(d.page==HOME);
  d.tap(240,284);d.tap(240,252);assert(events.back().first==stopScript);
  d.pending=-1;
  for(int i=0;i<4;i++){
    d.go(FAN);d.st[MOTOR]=i==0?"on":"off";d.st[SPEED]="33";d.adjust=i;
    d.tap(180,284);assert(events.back().first==fanScript && events.back().second.at("percentage")==std::to_string(i==3?100:i*33));
    d.go(HUE);d.room=3;d.hue=i;d.tap(175,147);assert(d.page==DIM);
    d.turn(1,7200);d.tick(7350,14,16);assert(events.back().first=="light.turn_on"&&events.back().second.at("entity_id")==accents[i]);
  }
  d.go(SOUND);d.tap(241,224);assert(events.back().second.at("color_mode")=="Dynamic");
  d.tap(110,110);assert(events.back().second.at("entity_id")==night);
  d.tap(241,110);assert(events.back().second.at("entity_id")==speech);
  d.tap(110,225);assert(events.back().second.at("is_volume_muted")=="true");
  d.go(CEILING);d.tap(110,110);assert(events.back().second.at("entity_id")==ceiling);
  d.go(HOME);d.st[LEVEL]="0.65";events.clear();d.turn(1,7400);d.tick(7600,13,16);assert(events.empty());
  d.connection(false);events.clear();d.tap(180,285);d.turn(1,7500);d.tick(9000,13,16);assert(events.empty());

  for(int mode=0;mode<3;mode++){
    Dial v;v.connection(true);v.send=record;v.set(LEVEL,"0.30");v.stepIndex=mode;
    for(int i=0;i<10;i++)v.turn(1,1000+i*10);
    assert(v.shownLevel()==40+5*mode);
    for(int i=0;i<10;i++)v.turn(-1,1150+i*10);
    assert(v.shownLevel()==30);
    v.turn(-1,1300);v.turn(-1,1310);v.tick(1400,0,0);
    assert(v.shownLevel()==28-mode && events.size()==1);
    events.clear();
  }
  Dial burst;burst.connection(true);burst.send=record;burst.set(LEVEL,"0.20");
  for(int i=0;i<12;i++){
    burst.turn(1,1000+i*50);burst.tick(1000+i*50,0,0);
    if(i==6)burst.set(LEVEL,"0.27");
  }
  assert(!events.empty() && events.size()<=3);
  burst.tick(1700,0,0);
  assert(events.back().second.at("volume_level")=="0.38");
  events.clear();
  burst.set(LEVEL,"0.38");burst.tick(2200,0,0);
  burst.set(LEVEL,"0.33");burst.tick(2300,0,0);
  assert(burst.shownLevel()==38 && events.empty());
  burst.tick(3100,0,0);
  assert(burst.shownLevel()==38 && events.empty());
  burst.set(LEVEL,"0.38");burst.tick(3150,0,0);assert(burst.want==-1);
  burst.set(LEVEL,"0.24");assert(burst.shownLevel()==24);
  burst.turn(1,5000);burst.tick(5100,0,0);assert(burst.shownLevel()==25);
  burst.tick(9200,0,0);assert(burst.shownLevel()==24 && events.size()==1);
  events.clear();
  burst.stepIndex=2;burst.set(LEVEL,"0.64");burst.turn(1,9300);burst.tick(9400,0,0);
  assert(events.back().second.at("volume_level")=="0.65");
  burst.connection(false);assert(!burst.queued && burst.want<0);
  burst.connection(true);burst.set(LEVEL,"0.01");burst.turn(-1,9600);burst.tick(9800,0,0);
  assert(events.back().second.at("volume_level")=="0.00");
  events.clear();
  for(int i=0;i<4;i++){
    Dial timer;timer.battery=4;timer.offIndex=0;timer.sleepIndex=i;
    uint32_t due=45000+ui::sleepMs[i];
    timer.tick(due-1,12,0);assert(timer.stage==DOZE);
    timer.tick(due,12,0);assert(timer.stage==DEEP);
    timer.stage=LIT;timer.battery=2;
    timer.tick(35000+std::min<uint32_t>(ui::sleepMs[i],120000),12,0);assert(timer.stage==DEEP);
  }

  // An RTC preview is never a source of actionable state.
  Dial source;
  source.connection(true);
  source.set(RECEIVER,"on");source.set(TV,"on");source.set(TV_INPUT,"PS5");
  source.set(LEVEL,"0.17");source.set(MUTED,"True");
  auto saved=source.snapshot();
  assert(saved.valid && saved.scene==1 && saved.active && saved.muted && saved.volume==17);
  Dial wake;
  wake.send=record;wake.resume(saved,100);
  assert(wake.previewing() && !wake.ready(RECEIVER) && wake.live()==-1 && wake.level()==-1);
  face.render(wake);
  wake.turn(1,200);assert(!wake.delta && wake.page==HOME);
  wake.tap(241,284);assert(wake.page==HOME);
  wake.turn(1,500);wake.turn(1,600);wake.tick(1000,0,0);
  assert(wake.shownLevel()==20 && wake.page==VOLUME && events.empty());
  face.render(wake);
  wake.connection(true);wake.tick(1100,0,0);assert(events.empty());
  wake.set(LEVEL,"0.31");wake.tick(1200,0,0);wake.tick(1300,0,0);
  assert(events.size()==1 && events[0].second.at("volume_level")=="0.34");
  wake.set(RECEIVER,"off");wake.tick(1400,0,0);
  assert(!wake.waking && !wake.previewing());
  events.clear();
  for(int mode=0;mode<6;mode++){
    Dial t;t.send=record;t.resume(saved,0);
    for(int i=0;i<16;i++)t.turn(mode==4?-1:1,500+i);
    assert(std::abs(t.delta)==8);
    if(mode==0)t.tick(Dial::wakeWindow,0,0);
    if(mode==1){t.connection(true);t.connection(false);}
    t.connection(true);t.set(RECEIVER,"on");
    t.set(LEVEL,mode==2?"0.66":mode==3?"0.63":mode==4?"0.03":"unavailable");
    t.tick(11000*(mode==0)+900,0,0);
    if(mode==3 || mode==4){
      assert(events.size()==1 && events[0].second.at("volume_level")==(mode==3?"0.65":"0.00"));
      events.clear();
    }else assert(events.empty());
    t.tick(12000,0,0);t.set(LEVEL,"0.25");t.tick(12100,0,0);
    assert(events.empty() && !t.delta && !t.waking);
  }
  Dial cancelled;cancelled.send=record;cancelled.resume(saved,0);
  cancelled.turn(-1,500);cancelled.turn(1,510);
  cancelled.connection(true);cancelled.set(LEVEL,"0.31");cancelled.tick(700,0,0);
  assert(events.empty());
  for(int lang=0;lang<3;lang++){
    d=orig;d.language=lang;d.setting=VOLUME_STEP;show(SETTINGS);
    d.choice=d.stepIndex;show(CHOICE);
    d.setting=DEEP_DELAY;show(TIMERS);
    d.choice=d.sleepIndex;show(CHOICE);
  }
}
