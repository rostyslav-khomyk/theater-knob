#pragma once
#include <algorithm>
#include <array>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include "atlas.h"
#include "strings_ui.h"

namespace lounge {
using namespace ink;
using std::string;
using Params=std::map<string,string>;
enum Stage { LIT, DARK, DOZE, DEEP };
enum Page { HOME, MODES, SOUND, ROOM, FAN, DIM, STOP, CLOCK, VOLUME, CEILING, HUE, SETTINGS, TIMERS, CHOICE };
enum Setting { LANGUAGE, FACE_STYLE, VOLUME_STEP, TIMER_MENU, SHOW_CLOCK, SCREEN_OFF, DEEP_DELAY };
enum Field {
  RECEIVER, INTENT, TV, SCREEN, TV_INPUT, PJ_INPUT, ROUTING, PRESENTING, SHUTTING,
  APPLE, PS5, EPSON, COLOR_MODE, SONOS, LEVEL, MUTED, NIGHT, VOICE, LIGHT,
  MOTOR, SPEED, TEMPERATURE, FAN_BUSY, KITCHEN, KITCHEN_TOP, SHOWCASE,
  LEFT, RIGHT, BLOCK, SNAIL, WALL_LU, WALL_LD, WALL_RU, WALL_RD,
  LEFT_PCT, RIGHT_PCT, BLOCK_PCT, SNAIL_PCT, WALL_LU_PCT, WALL_LD_PCT, WALL_RU_PCT, WALL_RD_PCT,
  APPLE_TITLE, APPLE_ARTIST, APPLE_ALBUM, APPLE_INFO, APPLE_FEATURES, APPLE_SHUFFLE, APPLE_REPEAT,
  SONOS_TITLE, SONOS_ARTIST, SONOS_ALBUM, SONOS_INFO, SONOS_FEATURES, SONOS_SHUFFLE, SONOS_REPEAT, TOTAL
};
constexpr const char* routes[]={"Apple TV → TV","PS5 → TV","Apple TV → Projector","PS5 → Projector"};
constexpr const char* player="media_player.sonos";
constexpr const char* accents[]={"light.hue_color_floor_1","light.hue_color_floor_1_2","light.hue_color_candle_1","light.hue_color_candle_1_2"};
constexpr const char* walls[]={"light.wall_light_left_up","light.wall_light_left_down","light.wall_light_right_up","light.wall_light_right_down"};
constexpr const char* switches[]={"switch.kitchen_light","switch.kitchen_ceiling_light","switch.dolls_showcase"};
constexpr const char* applePlayer="media_player.living_room_apple_tv";
constexpr int allLights=4,roomCount=7;
constexpr const char* ceiling="light.living_room_ceiling_light_2";
constexpr const char* night="switch.sonos_sonos_night_sound";
constexpr const char* speech="switch.sonos_sonos_speech_enhancement";
constexpr const char* projector="media_player.epson4k";
constexpr const char* fanScript="script.living_room_fan_set_percentage";
constexpr const char* routeScript="script.home_theater_set_matrix_route";
constexpr const char* moveScript="script.home_theater_set_presentation";
constexpr const char* stopScript="script.home_theater_shutdown";
inline bool valid(const string& s){
  return !s.empty() && s!="unknown" && s!="unavailable" && s!="None" && s!="none";
}
inline bool eq(const string& s,const char *a,const char *b){return s==a || s==b;}
inline int scaled(const string &s,float scale,int upper){
  char *end;
  float v=strtof(s.c_str(),&end);
  if(end==s.c_str() || *end || !std::isfinite(v) || v<0 || v*scale>upper+0.01f)return -1;
  return int(lroundf(v*scale));
}
// A display hint only. Never copy cached data into live Home Assistant fields.
struct SleepView {
  int8_t scene,volume;
  bool active,muted,valid;
};
struct Dial {
  std::array<string,TOTAL> st{};
  bool online=false,dirty=true,pressed=false,cancel=false;
  int sx=0,sy=0,ex=0,ey=0,focus=0,room=0,hue=allLights,adjust=0,hour=-1,minute=-1;
  // GPIO1 monitors the shared rail through R62/R63. A USB-range reading
  // says nothing about cell charge. Bars are coarse estimates on battery only.
  static constexpr int SUPPLY_5V=-2;
  int battery=-1;
  bool low() const {return battery==0 || battery==1;}
  uint32_t warningAt=0;
  bool warningVisible=false;
  // Store only confirmed choices. Names sent to Home Assistant stay canonical.
  Stage stage=LIT;
  bool updating=false;
  uint32_t lastInput=0,awakeAt=0;
  bool wakeGuard=false;
  int language=0,style=0,delayIndex=1,offIndex=1,setting=0,choice=0;
  uint8_t preferences() const {return 8 | language | (style<<2) | (delayIndex<<4) | (offIndex<<6);}
  int stepIndex=1,sleepIndex=2;
  uint8_t tuning() const {return stepIndex | (sleepIndex<<2);}
  void restore(uint8_t value,uint8_t tuningValue=9){
    // Separate byte keeps existing language and display preferences intact.
    stepIndex=(tuningValue&3)<3?(tuningValue&3):1;
    sleepIndex=(tuningValue>>2)&3;
    language=std::min<int>(value&3,2);
    style=(value>>2)&1;
    // Bit 3 marks the separate clock/blank timers. Older clocks used 30s/1m/5m.
    delayIndex=(value>>4)&3;
    if(value&8)offIndex=value>>6;
    else {
      offIndex=std::min(3,delayIndex+1);
      delayIndex=std::min(2,delayIndex+1);
    }
    dirty=true;
  }
  const char* tr(ui::Text t) const {return language==1?t.uk:language==2?t.ru:t.en;}
  const char* colorName() const {
    for(auto name:{ui::Cinema,ui::Dynamic,ui::Vivid,ui::BrightCinema,ui::Natural})
      if(st[COLOR_MODE]==name.en)return tr(name);
    return tr(ui::Projector);
  }
  bool settings() const {return page==SETTINGS || page==TIMERS || page==CHOICE;}
  int firstRow() const {return page==TIMERS?SHOW_CLOCK:LANGUAGE;}
  int count() const {
    if(page!=CHOICE)return page==TIMERS?3:4;
    return setting==FACE_STYLE?2:setting>=SHOW_CLOCK?4:3;
  }
  int row(int i) const {return count()==4?91+58*i:count()==3?107+72*i:143+72*i;}
  int& option(int i){
    switch(i){
      case FACE_STYLE:return style;
      case VOLUME_STEP:return stepIndex;
      case SHOW_CLOCK:return delayIndex;
      case SCREEN_OFF:return offIndex;
      case DEEP_DELAY:return sleepIndex;
      default:return language;
    }
  }
  const char* optionText(int i,int n) const {
    switch(i){
      case FACE_STYLE:return tr(n?ui::Digital:ui::Analog);
      case VOLUME_STEP:return tr(ui::steps[n]);
      case TIMER_MENU:return tr(ui::ScreenSleep);
      case SHOW_CLOCK:return tr(ui::delays[n]);
      case SCREEN_OFF:return tr(ui::blanks[n]);
      case DEEP_DELAY:return tr(ui::sleepTimes[n]);
      default:return ui::languages[n];
    }
  }
  void settingsTap(int x,int y){
    if(x<55 || x>305)return;
    int idx=0;
    while(idx<count() && std::abs(y-row(idx))>(count()==4?27:33))idx++;
    if(idx==count())return;
    if(page!=CHOICE){
      setting=firstRow()+idx;
      if(setting==TIMER_MENU){setting=SHOW_CLOCK;go(TIMERS);return;}
      choice=option(setting);go(CHOICE);
    }else{
      option(setting)=idx;
      if(setting==VOLUME_STEP)detents=0;
      // Preserve a visible clock interval when adjusting either deadline.
      if(setting==SHOW_CLOCK && delayIndex!=3)offIndex=std::max(offIndex,delayIndex);
      if(setting==SCREEN_OFF && delayIndex!=3)delayIndex=std::min(delayIndex,offIndex);
      go(setting>=SHOW_CLOCK?TIMERS:SETTINGS);
    }
  }
  void sample(float v,bool maskLow=false){
    int bars=!std::isfinite(v)||v<2.6f||v>5.6f ? -1 : v>4.35f ? SUPPLY_5V :
      v<3.48f ? 0 : v<3.69f ? 1 : v<3.81f ? 2 : v<4.02f ? 3 : 4;
    if(maskLow && bars>=0 && bars<=1){
      // Avoid false low-battery warnings from early Wi-Fi TX boot sag.
      if(battery<0){battery=2;dirty=true;}
      return;
    }
    if(bars>=0 && bars<=1 && !low()){warningAt=now;warningVisible=true;}
    if(bars<0 || bars>1)warningVisible=false;
    if(battery==SUPPLY_5V && bars>=0 && stage!=LIT)input(now);
    if(bars!=battery){battery=bars;dirty=true;}
  }
  void idle(){
    if(updating || pressed || stage==DEEP)return;
    uint32_t elapsed=now-lastInput;
    bool cell=battery>=0;
    uint32_t off=ui::blankMs[offIndex],clock=ui::idleMs[delayIndex];
    uint32_t light=15000,deep=ui::sleepMs[sleepIndex];
    if(cell && battery==2){off=std::min<uint32_t>(off,30000);clock=std::min<uint32_t>(clock,10000);light=5000;deep=std::min<uint32_t>(deep,120000);}
    if(low()){clock=0;off=battery?15000:8000;light=0;deep=battery?45000:0;}
    if(elapsed>=off && !busy() && !queued && !dimQueued){
      if(stage==LIT){stage=DARK;go(HOME);}
      if(elapsed>=off+light)stage=DOZE;
      if(cell && elapsed>=off+light+deep && now>=60000)stage=DEEP;
    }else if(stage==LIT && clock && elapsed>=clock && hour>=0 && online && !busy() && page==HOME){
      go(CLOCK);
    }
  }
  bool input(uint32_t time){
    lastInput=now=touched=time;
    if(stage!=LIT){
      stage=LIT;wakeGuard=true;awakeAt=now;pressed=false;go(media()!=TOTAL?CLOCK:HOME);
    }
    if(wakeGuard && now-awakeAt<320)return false;
    wakeGuard=false;
    return true;
  }
  int want=-1,pending=-1;
  SleepView preview{};
  bool waking=false;
  int delta=0,detents=0,volumeLow=0,volumeHigh=0;
  uint32_t sentAt=0,queuedAt=0;
  static constexpr uint32_t volumeInterval=180,volumeGesture=1550,confirmTimeout=4000;
  static int boundedVolume(int value,int change){
    return std::clamp(value+change,0,std::max(value,65));
  }
  int volumeChange(int direction){
    // Round the net gesture, not each click. Reversing retraces the same steps.
    if(now-lastTurn>volumeGesture)detents=0;
    int before=detents;
    detents+=direction;
    lastTurn=now;
    int halves=2+stepIndex;
    return detents*halves/2-before*halves/2;
  }
  void queueVolume(int target){
    if(want<0)volumeLow=volumeHigh=scaled(st[LEVEL],100,100);
    volumeLow=std::min(volumeLow,target);
    volumeHigh=std::max(volumeHigh,target);
    if(!queued)queuedAt=now;
    want=target;queued=true;
  }
  void reconcileVolume(){
    if(want<0 || queued)return;
    int reported=scaled(st[LEVEL],100,100);
    // A previous step can arrive even after the final acknowledgement.
    // Keep the target stable for the whole gesture; accept changes outside
    // that gesture's range as external once the dial stops.
    bool settled=now-lastTurn>=volumeGesture && now-sentAt>=400;
    bool external=reported<volumeLow || reported>volumeHigh;
    if((settled && (reported==want || external)) || now-sentAt>=confirmTimeout){
      want=-1;dirty=true;
    }
  }
  void flushVolume(){
    if(want<0)return;
    if(!freshVolume()){
      queued=false;want=-1;detents=0;dirty=true;
      return;
    }
    if(queued){
      // Coalesce a short burst, but keep sending during a sustained turn.
      if(now-sentAt<volumeInterval || (now-lastTurn<80 && now-queuedAt<volumeInterval))return;
      queued=false;sentAt=now;
      char value[12];snprintf(value,sizeof value,"%.2f",want*.01);
      call("media_player.volume_set",{{"entity_id",player},{"volume_level",value}});
      return;
    }
    // Ignore lagging reports during the burst. A failed send must not mask
    // real Sonos state indefinitely or replay a command.
    reconcileVolume();
  }
  static constexpr uint32_t wakeWindow=10000;
  SleepView snapshot() const {
    int route=live();
    return {int8_t(route>=0?route:saved()),int8_t(scaled(st[LEVEL],100,100)),
            active(),muted(),ready(RECEIVER) && !busy()};
  }
  void resume(SleepView savedView,uint32_t time){
    preview=savedView;
    awakeAt=time;
    wakeGuard=waking=dirty=true;
  }
  bool previewing() const {
    return waking && preview.valid && (!online || st[RECEIVER].empty());
  }
  bool freshVolume() const {return online && scaled(st[LEVEL],100,100)>=0;}
  int adjusted(int value) const {
    if(value<0)return -1;
    return boundedVolume(value,delta);
  }
  int shownLevel() const {
    if(freshVolume())return adjusted(level());
    return waking && preview.valid?adjusted(preview.volume):level();
  }
  void finishWake(){
    if(delta){detents=0;note(ui::NoSonos);}
    delta=0;waking=false;dirty=true;
  }
  Page page=HOME,previous=HOME;
  uint32_t animAt=0;
  bool animate=false;
  uint32_t now=0,touched=0,requested=0,lastTurn=0,bannerAt=0,lastCmd=0;
  bool queued=false;
  string banner;
  void (*send)(const char*,const Params&)=nullptr;
  bool on(Field f) const {return st[f]=="on";}
  bool ready(Field f) const {return online && eq(st[f],"on","off");}
  bool muted() const {return eq(st[MUTED],"True","true") || on(MUTED);}
  bool muteKnown() const {return muted() || eq(st[MUTED],"False","false") || st[MUTED]=="off";}
  bool playing() const {return st[APPLE]=="playing";}
  bool playback() const {return eq(st[APPLE],"playing","paused");}
  // Do not mistake the soundbar's TV input for independent music.
  Field media() const {
    if(!online)return TOTAL;
    if(playing())return APPLE;
    bool dark=st[TV]=="off" && st[SCREEN]=="off" && st[EPSON]=="off";
    if(dark && (eq(st[APPLE],"off","paused") || eq(st[APPLE],"idle","standby")) &&
       eq(st[SONOS],"playing","paused") && !eq(st[SONOS_INFO],"TV","TV Audio"))return SONOS;
    return playback()?APPLE:TOTAL;
  }
  Field pressedMedia=TOTAL;
  enum Track { TITLE, ARTIST, ALBUM, INFO, FEATURES, SHUFFLE, REPEAT };
  const string& meta(Track key) const {return st[int(media()==APPLE?APPLE_TITLE:SONOS_TITLE)+key];}
  bool can(Track key) const {
    if(media()==TOTAL)return false;
    const auto& s=meta(FEATURES);
    uint32_t mask=strtoul(s.c_str(),nullptr,10);
    if(key==SHUFFLE)return (mask&32768) && (eq(meta(key),"on","off") || eq(meta(key),"true","false") || eq(meta(key),"True","False"));
    if(key==REPEAT)return (mask&262144) && (eq(meta(key),"off","all") || meta(key)=="one");
    return false;
  }
  bool shuffled() const {return meta(SHUFFLE)=="on" || eq(meta(SHUFFLE),"True","true");}
  bool transport(int i) const {
    if(media()==TOTAL)return false;
    int mask=strtoul(meta(FEATURES).c_str(),nullptr,10);
    return mask & (i==0?16:i==2?32:st[media()]=="playing"?1:16384);
  }
  void mediaTap(int x,int y){
    Field src=media();
    if(src==TOTAL || y<184){go(HOME);return;}
    Params args={{"entity_id",src==APPLE?applePlayer:player}};
    if(y<=259){
      int i=x<138?0:x>222?2:1;
      if(std::abs(x-(84+96*i))>39 || !transport(i))return;
      const char* action=i==0?"media_player.media_previous_track":i==2?"media_player.media_next_track":
        st[src]=="playing"?"media_player.media_pause":"media_player.media_play";
      call(action,args);
    }else if(y>=268 && y<=327){
      if(std::abs(x-123)<34 && can(SHUFFLE)){
        args["shuffle"]=shuffled()?"false":"true";call("media_player.shuffle_set",args);
      }
      if(std::abs(x-237)<34 && can(REPEAT)){
        const auto &v=meta(REPEAT);
        args["repeat"]=v=="off"?"all":v=="all"?"one":"off";call("media_player.repeat_set",args);
      }
    }
  }
  int level() const {return want>=0?want:scaled(st[LEVEL],100,100);}
  int speed() const {return !ready(MOTOR)?-1:!on(MOTOR)?0:scaled(st[SPEED],.03f,3);}
  bool dimQueued=false;
  uint32_t dimTurn=0;
  bool dimming=false;
  int brightness(int index) const {
    int shift=room==3?0:4;
    if(index==allLights){
      int sum=0,count=0;
      for(int i=0;i<4;i++){
        int pct=brightness(i);
        if(pct<0)continue;
        sum+=pct;count++;
      }
      return count? (sum+count-1)/count : -1;
    }
    Field f=Field(LEFT+shift+index);
    if(!ready(f))return -1;
    if(!on(f))return 0;
    int pct=scaled(st[LEFT_PCT+shift+index],100.f/255,100);
    return pct<0?-1:std::max(1,pct);
  }
  bool lightLocked() const {return room==3 && hueLocked();}
  void applyLight(int value){
    dimQueued=false;
    if(!online || lightLocked() || page!=DIM)return;
    for(int i=0;i<4;i++){
      if(hue!=allLights && hue!=i)continue;
      if(brightness(i)<0)continue;
      const char* lamp=room==3?accents[i]:walls[i];
      if(value==0)call("light.turn_off",{{"entity_id",lamp}});
      else if(value<0)call("light.turn_on",{{"entity_id",lamp}});
      else call("light.turn_on",{{"entity_id",lamp},{"brightness_pct",std::to_string(value)}});
    }
  }
  bool hueLocked() const {return !ready(TV)||on(TV)||busy();}
  bool handoff() const {
    int current=live();
    return current>=0 && (current^focus)==2 && (focus%2?on(PS5):playback()||st[APPLE]=="idle")
        && st[TV_INPUT]==st[PJ_INPUT];
  }
  bool active() const {return on(RECEIVER)||on(TV)||on(SCREEN)||on(EPSON);}
  bool running() const {return on(ROUTING)||on(PRESENTING)||on(SHUTTING);}
  bool busy() const {return pending!=-1 || running();}
  bool cinemaReady() const {return online && on(EPSON) && valid(st[COLOR_MODE]);}
  int saved() const {
    for(int i=0;i<4;i++)if(st[INTENT]==routes[i])return i;
    return 0;
  }
  int live() const {
    if(!active())return -1;
    bool big=on(SCREEN)||(!on(TV)&&on(EPSON));
    const auto &src=st[big?PJ_INPUT:TV_INPUT];
    if(!eq(src,"Apple TV","PlayStation 5") && src!="PS5")return -1;
    return (big?2:0)+(src!="Apple TV");
  }
  void set(Field f,const string &s){
    if(st[f]==s)return;
    if(f==RECEIVER && previewing() && pressed)cancel=true;
    if(page==CLOCK && pressed && (f==APPLE || f==SONOS))cancel=true;
    st[f]=s;
    dirty=true;
  }
  void connection(bool up){
    if(up==online)return;
    if(previewing() && pressed)cancel=true;
    online=up;
    if(!up){
      if(waking)finishWake();
      for(auto &s:st)s.clear();
      pending=want=-1; detents=0; queued=dimQueued=dimming=false; pressed=false; if(!settings())page=HOME;
    }
    dirty=true;
  }
  void note(ui::Text text){banner=tr(text);bannerAt=now;dirty=true;}
  void go(Page dest){animate=false;page=dest;dirty=true;banner.clear();touched=now;}
  void back(){
    if(page==DIM && dimQueued)applyLight(adjust);
    if(page==CHOICE)go(setting>=SHOW_CLOCK?TIMERS:SETTINGS);
    else if(page==TIMERS){setting=TIMER_MENU;go(SETTINGS);}
    else if(page==DIM)go(HUE);
    else if(page==FAN||page==CEILING||page==HUE)go(ROOM);
    else if(page==VOLUME)go(previous);
    else go(HOME);
  }
  void call(const char *action,Params args={}){
    if(!online||!send){note(ui::Offline);return;}
    lastCmd=now;
    send(action,args);
    dirty=true;
  }
  void tick(uint32_t time,int h,int m){
    now=time;
    if(waking){
      if(now-awakeAt>=wakeWindow){
        finishWake();
      }else if(freshVolume()){
        // Rebase on the most recent report, even if Sonos changed while asleep.
        if(delta){
          int target=adjusted(level());
          if(target!=level())queueVolume(target);
          else note(delta>0?ui::Limit:ui::Minimum);
          delta=0;dirty=true;
        }
        if(!delta && !previewing())finishWake();
      }
    }
    if(warningVisible && now-warningAt>=3000){warningVisible=false;dirty=true;}
    if(hour!=h||minute!=m){hour=h;minute=m;dirty=true;}
    flushVolume();
    if(!banner.empty()&& now-bannerAt>2000){banner.clear();dirty=true;}
    if(pending!=-1){
      bool done=pending==4 ? !active() && ready(RECEIVER) : live()==pending;
      if(done&&!running()&&now-requested>1500){pending=-1;dirty=true;}
      else if(now-requested>90000){pending=-1;note(ui::TheaterCheck);}
    }
    if(lightLocked() && (page==DIM || page==HUE)){
      dimQueued=dimming=false;go(ROOM);cancel=true;
    }
    if(dimQueued && now-dimTurn>=110)applyLight(adjust);
    if(dimming && now-dimTurn>=950)dimming=false;
    if(page==DIM && !dimming && !dimQueued){
      int value=brightness(hue);
      if(value!=adjust){adjust=value;dirty=true;}
    }
    if(animate){dirty=true;if(now-animAt>=210)animate=false;}
    if(busy()&&now/250!=animAt/250){dirty=true;animAt=now;}
    if(pressed && now-touched>12000){pressed=false;cancel=true;dirty=true;}
    if(pressed)return;
    if(page==VOLUME && now-touched>volumeGesture)back();
    if(page==STOP && (!active() || now-touched>6000))go(HOME);
    if(page!=HOME && page!=CLOCK && now-touched>30000)go(HOME);
    idle();
  }
  void turn(int d,uint32_t time){
    if(!input(time))return;
    dirty=true;
    if(pressed){cancel=true;return;}
    if(page==ROOM||page==HUE||page==MODES){animate=true;animAt=now;}
    switch(page){
      case SETTINGS:case TIMERS:
        setting=firstRow()+(setting-firstRow()+d+count())%count();return;
      case CHOICE: choice=(choice+d+count())%count();return;
      case MODES: focus=(focus+d+4)%4;return;
      case HUE: hue=(hue+d+5)%5;return;
      case ROOM: room=(room+d+roomCount)%roomCount;return;
      case FAN: adjust=std::clamp(adjust+d,0,3);return;
      case DIM:{
        if(lightLocked() || brightness(hue)<0 || adjust<0){note(ui::Unavailable);return;}
        int next=std::clamp(adjust+5*d,0,100);
        if(next!=adjust){adjust=next;dimQueued=dimming=true;dimTurn=now;}
        return;
      }
      case STOP: case CEILING: return;
      case CLOCK:if(media()==TOTAL)go(HOME);break;
      default:break;
    }
    if(waking && now-awakeAt<wakeWindow && (delta || !freshVolume())){
      if(page!=VOLUME){previous=page;go(VOLUME);}
      delta=std::clamp(delta+volumeChange(d),-8,8);
      if(std::abs(delta)==8)detents=0;
      return;
    }
    if(!freshVolume()){note(ui::NoSonos);return;}
    if(page!=VOLUME){previous=page;go(VOLUME);}
    reconcileVolume();
    int v=level(),target=boundedVolume(v,volumeChange(d));
    if(target==v){detents=0;note(d>0?ui::Limit:ui::Minimum);return;}
    if(target==0 || target==65)detents=0;
    banner.clear();
    queueVolume(target);
  }
  void selectMode(){
    if(busy()||!ready(RECEIVER)||!ready(ROUTING)||!ready(SHUTTING)||!ready(PRESENTING)){
      note(online?ui::NotReady:ui::Offline);return;
    }
    int current=live();
    if(current==focus && (focus%2?on(PS5):playback())){go(HOME);return;}
    // A display-only handoff must not stop a running game or playback.
    bool move=handoff();
    pending=focus;requested=now;go(HOME);
    if(move)call(moveScript,{{"display",focus>=2?"Projector":"TV"}});
    else call(routeScript,{{"route",routes[focus]}});
  }
  void toggle(Field field,const char* entity){
    if(!ready(field)){note(ui::Unavailable);return;}
    call(field==LIGHT?"light.toggle":"switch.toggle",{{"entity_id",entity}});
  }
  void openModes(){focus=live()<0?saved():live();go(MODES);}
  void tap(int x,int y){
    bool mid=x>=98 && x<=262;
    if(page==CLOCK){mediaTap(x,y);return;}
    if(page==VOLUME){back();return;}
    if(page!=HOME && y<(settings()?65:72) && mid){back();return;}
    if(page==HOME && y<75 && x>=81 && x<=279){setting=0;go(SETTINGS);return;}
    if(settings()){settingsTap(x,y);return;}
    if(previewing())return;
    if(!online){note(ui::Offline);return;}
    if(page==HOME){
      if(y>82 && y<217 && !mid){go(x<98?ROOM:SOUND);return;}
      if(busy()){note(ui::Wait);return;}
      if(y>=75 && y<251 && mid){
        if(!busy() && (live()==0||live()==2) && playback())
          call("media_player.media_play_pause",{{"entity_id","media_player.living_room_apple_tv"}});
        else openModes();
      }else if(y>=251 && y<=327 && x>=73 && x<=287){
        if(active() && x>=217){if(!busy())go(STOP);else note(ui::Wait);}
        else if(!active() || x<=208)openModes();
      }
      return;
    }
    if(page==MODES||page==ROOM||page==HUE){
      if(y>=77 && y<214 && !mid){turn(x<98?-1:1,now);return;}
      if(!mid || y<77 || y>319)return;
      if(page==MODES){selectMode();return;}
      if(room==0){adjust=std::max(0,speed());go(FAN);}
      else if(room==1)go(CEILING);
      else if(room>=4)toggle(Field(KITCHEN+room-4),switches[room-4]);
      else if(lightLocked())note(on(TV)?ui::HueSync:ui::NotReady);
      else if(page==ROOM){hue=allLights;go(HUE);}
      else {
        const int value=brightness(hue);
        if(value<0){note(ui::Unavailable);return;}
        adjust=value;dimming=dimQueued=false;go(DIM);
      }
      return;
    }
    if(page==STOP){
      if(y>216 && y<294 && x>65 && x<295){
        if(x<180){back();return;}
        if(busy()||!ready(SHUTTING)){note(ui::Wait);return;}
        go(HOME);pending=4;requested=now;call(stopScript);
      }
      return;
    }
    if(page==FAN||page==DIM){
      if(y>=120 && y<=219 && !mid){turn(x<98?-1:1,now);return;}
      if(page==DIM){
        if(!mid || y<245 || y>321)return;
        if(lightLocked() || brightness(hue)<0){note(ui::Unavailable);return;}
        applyLight(adjust>0?0:-1);
        dimming=false;
        return;
      }
      if(y<245 || y>321 || !mid)return;
      if(!ready(MOTOR)||!ready(FAN_BUSY)||on(FAN_BUSY)){note(ui::FanWait);return;}
      if(speed()!=adjust)call(fanScript,{{"percentage",std::to_string(adjust==3?100:adjust*33)}});
      back();return;
    }
    if(x<48||x>312||y<75||y>289||std::abs(x-180)<7||std::abs(y-181)<5)return;
    int pos=(x>=180)+(y>=181)*2;
    if(page==SOUND){
      if(pos==0)toggle(NIGHT,night);
      if(pos==1)toggle(VOICE,speech);
      if(pos==2){
        if(!muteKnown()){note(ui::NoSonos);return;}
        call("media_player.volume_mute",{{"entity_id",player},{"is_volume_muted",muted()?"false":"true"}});
      }
      if(pos==3){
        if(!cinemaReady()){note(ui::NoProjector);return;}
        call("epson_projector_link.select_color_mode",{{"entity_id",projector},{"color_mode",st[COLOR_MODE]=="Cinema"?"Dynamic":"Cinema"}});
      }
    }else if(page==CEILING){
      if(pos==0){toggle(LIGHT,ceiling);return;}
      if(!on(LIGHT)){note(ui::LightOff);return;}
      const char *actions[]={"","script.living_room_fan_light_night_mode","script.living_room_fan_light_decrease_brightness","script.living_room_fan_light_increase_brightness"};
      call(actions[pos]);note(ui::Sent);
    }
  }
  void down(int x,int y,uint32_t time){
    if(!input(time))return;
    pressedMedia=media();sx=ex=x;sy=ey=y;pressed=true;cancel=false;dirty=true;
  }
  void motion(int x,int y){if(pressed){ex=x;ey=y;}}
  void release(uint32_t time){
    if(!pressed)return;
    lastInput=now=touched=time;pressed=false;dirty=true;
    if(cancel)return;
    if(page==CLOCK && pressedMedia!=media())return;
    int dx=ex-sx,dy=ey-sy;
    if(page==HOME && online && !previewing() && dy>60 && dy>std::abs(dx) && hour>=0)go(CLOCK);
    else if(page==HOME && dy < -60 && std::abs(dy)>std::abs(dx)){setting=LANGUAGE;go(SETTINGS);}
    else if(std::abs(dx)>60 && std::abs(dx)>std::abs(dy)){
      if(page==HOME && online && !previewing())go(dx>0?ROOM:SOUND);
      else if(page==MODES||page==ROOM||page==HUE)turn(dx>0?-1:1,now);
      else back();
    }else if(std::abs(dx)<28&&std::abs(dy)<28 && now-lastCmd>300)tap(sx,sy);
  }
};
} // lounge
