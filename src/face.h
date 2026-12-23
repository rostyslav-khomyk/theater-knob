#pragma once
#include "dial.h"
namespace lounge {
using RGB=uint32_t;
constexpr RGB mint=0x68eddf,blue=0x83abff,gold=0xffc379,coral=0xff716b,
  ice=0xebf3ff,lilac=0xaba1ff,bg=0x07090f,dim=0x99a6ba,mutedInk=0x526074,panel=0x18202d;
constexpr RGB tones[]={mint,blue,gold,coral,lilac,ice};
inline uint16_t pack(RGB c){
  return __builtin_bswap16(uint16_t(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&0x1f)));
}
inline RGB mix(RGB a,RGB b,int k){
  constexpr uint32_t rb=0xff00ff,green=0xff00;
  return ((((a&rb)*(256-k)+(b&rb)*k)>>8)&rb)|((((a&green)*(256-k)+(b&green)*k)>>8)&green);
}
struct Face {
  uint16_t *pixels;
  void dot(int x,int y,RGB col,int a=255){
    if(unsigned(x)>=360||unsigned(y)>=360||a<=0)return;
    auto& p=pixels[y*360+x];
    if(a>=255){p=pack(col);return;}
    uint16_t src=__builtin_bswap16(p);
    RGB back=((src&0xf800)<<8)|((src&0x7e0)<<5)|((src&31)<<3);
    p=pack(mix(back,col,a));
  }
  void paint(int x,int y,Stamp s){
    x-=s.w/2;y-=s.h/2;
    for(int j=0;j<s.h;j++)memcpy(pixels+(j+y)*360+x,s.data+j*s.w*2,s.w*2);
  }
  void mask(int x,int y,Stamp s,RGB c){
    auto p=s.data;
    for(int j=0;j<s.h;j++)for(int i=0;i<s.w;i++){
      int a=*p++;if(a)dot(x+i-s.w/2,y+j-s.h/2,c,a);
    }
  }
  // Match art/build.mjs. Never use raw UTF-8 bytes as font indices.
  static int glyph(const string& str,size_t& pos){
    unsigned c=uint8_t(str[pos++]);
    if(c>=32 && c<127)return c-32;
    if(c>=0xc2 && c<=0xdf && pos<str.size() && (str[pos]&0xc0)==0x80)
      c=((c&31)<<6)|(str[pos++]&63);
    if(c>=0x400 && c<=0x45f)return 95+c-0x400;
    if(c==0x490 || c==0x491)return 191+c-0x490;
    if(c==0xb0)return 193;
    if(c>=0xc0 && c<=0xff && uint8_t(str[pos-1])<0xc0)return 194+c-0xc0;
    while(pos<str.size() && (str[pos]&0xc0)==0x80)pos++;
    return '?'-32;
  }
  int width(Font f,const string &str){
    int w=0;
    for(size_t i=0;i<str.size();)w+=f.width[glyph(str,i)];
    return w;
  }
  void label(int x,int y,Font f,RGB c,const string &str,int limit=300){
    int w=width(f,str);
    for(auto smaller:{f29,f22,f18,f15}){
      if(w<=limit)break;
      if(f.height>smaller.height){f=smaller;w=width(f,str);}
    }
    x-=w/2;
    for(size_t i=0;i<str.size();){
      int j=glyph(str,i),advance=f.width[j];
      mask(x+advance/2,y,{advance,f.height,f.pixels+f.offset[j]},c);x+=advance;
    }
  }
  void disc(int x,int y,int r,RGB c){
    for(int j=-r;j<=r;j++){
      float span=sqrtf(float(r*r-j*j));
      int dx=int(span);
      for(int i=-dx;i<=dx;i++)dot(x+i,y+j,c);
      dot(x-dx-1,y+j,c,int((span-dx)*255));dot(x+dx+1,y+j,c,int((span-dx)*255));
    }
  }
  void pill(int x,int y,int w,int h,RGB c){
    int r=h/2;
    disc(x-w/2+r,y,r,c);disc(x+w/2-r,y,r,c);
    for(int j=y-r;j<=y+r;j++)std::fill(pixels+j*360+x-w/2+r,pixels+j*360+x+w/2-r,pack(c));
  }
  void stroke(float x,float y,float u,float v,int thickness,RGB col){
    float dx=u-x,dy=v-y,len=dx*dx+dy*dy;
    const int margin=thickness/2+2;
    for(int j=int(std::min(y,v))-margin;j<=int(std::max(y,v))+margin;j++)
      for(int i=int(std::min(x,u))-margin;i<=int(std::max(x,u))+margin;i++){
        float t=std::clamp(((i-x)*dx+(j-y)*dy)/std::max(.01f,len),0.f,1.f);
        float ax=x+dx*t-i,ay=y+dy*t-j;
        float ds=ax*ax+ay*ay;
        if(ds<margin*margin)dot(i,j,col,int((thickness*.5f+.5f-sqrtf(ds))*255));
      }
  }
  void hand(float angle,float r1,float r2,int t,RGB col){
    float x=sinf(angle*.017453293f),y=-cosf(angle*.017453293f);
    stroke(180+x*r1,180+y*r1,180+x*r2,180+y*r2,t,col);
  }
  void scale(int amount,RGB accent){
    for(int i=0;i<=100;i++){
      bool lit=amount>0 && i<=amount;
      hand(-150+i*3, i%5?168:161,174, i%5?2:3,
           lit?mix(accent,ice,i):i%5?0x293345:0x566579);
    }
    if(amount>=0)hand(-150+std::min(amount,100)*3,158,174,5,ice);
  }
  void top(const string& title,RGB accent){
    int w=width(f15,title)+48;
    pill(180,45,w,39,panel);
    mask(180-w/2+18,45,caret_left26,accent);
    label(192,45,f15,ice,title);
  }
  void button(string title,RGB c,int y=282){
    pill(180,y,158,52,c);label(180,y,f22,bg,title,144);
  }
  void small(int x,int y,Stamp s,RGB color){
    disc(x,y,30,mix(panel,color,38));disc(x,y,29,panel);mask(x,y,s,color);
  }
  void sides(int y,RGB c){
    small(62,y,caret_left38,c);small(298,y,caret_right38,c);
  }
  void dots(int selected,RGB col,int count=4){
    for(int i=0;i<count;i++)pill(180-10*(count-1)+20*i,325,i==selected?15:6,6,i==selected?col:mutedInk);
  }
  void tile(int x,int y,Stamp icon,const string &name,RGB c,bool selected,bool ready=true){
    RGB tint=ready?selected?c:ice:mutedInk;
    disc(x,y,34,selected?c:0x314053);
    disc(x,y,32,selected?mix(bg,c,60):panel);
    mask(x,y,icon,tint);label(x,y+47,f18,tint,name,112);
  }
  void battery(int x,int y,int bars){
    if(bars==Dial::SUPPLY_5V){mask(x,y,plug26,mint);return;}
    const RGB c=bars<0?dim:bars<=1?coral:bars==2?gold:mint;
    pill(x,y,28,14,c);pill(x,y,25,11,bg);
    stroke(x+16,y-2,x+16,y+2,2,c);
    if(bars<0)stroke(x-4,y,x+4,y,2,dim);
    if(bars==0)stroke(x-9,y-2,x-9,y+2,2,coral);
    for(int i=0;i<bars;i++)stroke(x-8+i*5,y-2,x-8+i*5,y+2,4,c);
  }
  void island(Dial &d,RGB accent,const string &volume){
    pill(180,49,178,38,d.low()?0x601e29:panel);
    if(d.warningVisible){
      battery(118,49,d.battery);
      label(199,49,f18,ice,d.tr(ui::LowBattery),116);
      return;
    }
    bool quiet=d.previewing()?d.preview.muted:d.muted();
    mask(114,49,quiet?speaker_slash26:speaker_high26,quiet?coral:accent);
    label(150,49,f22,ice,volume);
    battery(197,49,d.battery);
    mask(246,49,gear_six26,ice);
  }
  void preferences(Dial& d){
    const Stamp icons[]={translate38,clock38,speaker_high38,timer38,clock38,monitor38,moon_stars38};
    const RGB colors[]={mint,lilac,blue,gold,lilac,blue,mint};
    bool menu=d.page!=CHOICE;
    RGB accent=colors[d.setting];
    top(d.tr(menu?(d.page==TIMERS?ui::Timers:ui::Settings):ui::options[d.setting]),accent);
    for(int i=0;i<d.count();i++){
      int y=d.row(i),height=d.count()==4?50:60;
      int span=d.count()==4 && (i==0 || i==3)?220:248;
      int item=d.firstRow()+i;
      bool focused=menu?item==d.setting:i==d.choice;
      RGB tint=menu?colors[item]:accent;
      if(focused)pill(180,y,span+4,height+4,mix(bg,tint,170));
      pill(180,y,span,height,focused?mix(bg,tint,40):panel);
      if(menu){
        mask(210-span/2,y,icons[item],tint);
        label(187,y-11,f18,ice,d.tr(ui::options[item]),span-90);
        label(187,y+12,f15,tint,d.optionText(item,d.option(item)),span-90);
        mask(157+span/2,y,caret_right26,dim);
      }else{
        bool current=i==d.option(d.setting);
        if(current)mask(207-span/2,y,check_circle26,tint);
        label(180,y,f22,current?tint:ice,d.optionText(d.setting,i),158);
      }
    }
    battery(180,314,d.battery);
  }
  string shorten(Font f,const string &value,int limit){
    if(width(f,value)<=limit)return value;
    int space=limit-width(f,"...");
    size_t i=0;
    while(i<value.size()){
      size_t start=i;
      space-=f.width[glyph(value,i)];
      if(space<0)return value.substr(0,start)+"...";
    }
    return value;
  }
  void nowPlaying(Dial &d,const char *time){
    bool apple=d.media()==APPLE,playing=d.st[d.media()]=="playing";
    RGB accent=apple?mint:lilac;
    pill(180,43,146,40,panel);
    mask(131,43,caret_left26,accent);
    label(175,43,f22,ice,time);
    battery(227,43,d.battery);
    auto info=[&](Dial::Track t){
      const string& value=d.meta(t);
      return valid(value)?value:string();
    };
    string track=info(Dial::TITLE),artist=info(Dial::ARTIST),album=info(Dial::ALBUM);
    if(artist.empty())artist=info(Dial::INFO);
    if(artist==track)artist.clear();
    if(album==track || album==artist)album.clear();
    string source=apple?"Apple TV":"Sonos";
    mask(180-width(f18,source)/2-12,86,apple?film_slate26:vinyl_record26,accent);
    label(195,86,f18,accent,source);
    if(track.empty())track=d.tr(playing?ui::Listen:ui::Paused);
    Font size=width(f29,track)<=300?f29:f22;
    label(180,album.empty()?126:119,size,ice,shorten(size,track,300));
    label(180,album.empty()?158:149,f18,accent,shorten(f18,artist,290));
    label(180,173,f15,dim,shorten(f15,album,285));
    for(int i=0;i<3;i++){
      if(!d.transport(i))continue;
      if(i==1){disc(180,223,35,accent);mask(180,223,playing?pause38:play38,bg);}
      else small(84+96*i,223,i==0?skip_back38:skip_forward38,ice);
    }
    if(d.can(Dial::SHUFFLE))small(123,293,shuffle26,d.shuffled()?accent:dim);
    if(d.can(Dial::REPEAT)){
      const string &repeat=d.meta(Dial::REPEAT);
      small(237,293,repeat=="one"?repeat_once26:repeat26,repeat=="off"?dim:accent);
    }
  }
  void render(Dial &d){
    std::fill_n(pixels,360*360,pack(bg));
    int live=d.live(),v=d.shownLevel();
    bool game=live>=0&&live%2;
    RGB color=game?blue:mint;
    auto tr=[&](ui::Text key){return d.tr(key);};
    auto vol=[&](){return v<0?string("--"):std::to_string(v);};
    auto title=[&](int n){return n%2?"PlayStation 5":"Apple TV";};
    auto output=[&](int n){return tr(n<2?ui::Tv:ui::Projector);};
    auto badge=[&](int n){return n%2?game_controller38:film_slate38;};
    int drift=d.animate&&!d.busy()?int((210-std::min<uint32_t>(210,d.now-d.animAt))/21):0;
    auto large=[&](int n){paint(180,137-drift/2,scenes[n]);};
    if(d.page==HOME && d.previewing()){
      int n=d.preview.scene;
      color=n%2?blue:mint;
      scale(v,d.preview.muted?coral:color);
      island(d,color,vol());
      large(n);
      label(180,214,f29,ice,d.preview.active?title(n):tr(ui::Theater));
      label(180,245,f18,dim,d.preview.active?string(output(n)):string(title(n))+"  /  "+output(n));
      label(180,291,f18,color,tr(ui::Connecting),200);
      return;
    }
    if(!d.online && !d.settings() && !(d.waking && d.page==VOLUME)){
      paint(180,135,glows[1]);mask(180,135,wifi_slash72,blue);
      label(180,226,f29,ice,tr(ui::Connecting));label(180,263,f18,dim,"Home Assistant");island(d,blue,"--");return;
    }
    switch(d.page){
    case SETTINGS:case TIMERS:case CHOICE: preferences(d);break;
    case HOME:{
      int n=d.pending>=0&&d.pending<4?d.pending:live>=0?live:d.saved();
      color=n%2?blue:mint;
      scale(v,d.muted()?coral:color);
      island(d,color,vol());
      large(n);
      small(63,147,couch38,gold);small(297,147,equalizer38,lilac);
      if(d.busy()){
        label(180,215,f29,ice,d.pending==4||d.on(SHUTTING)?tr(ui::Shutdown):tr(ui::Switching));
        label(180,245,f18,color,d.pending<0||d.pending==4||d.on(SHUTTING)?tr(ui::Theater):string(title(n))+"  /  "+output(n));
        for(int i=0;i<5;i++)disc(140+i*20,287,5,i==int(d.now/250%5)?color:mutedInk);
      }else if(!d.ready(RECEIVER)){
        label(180,216,f22,dim,tr(ui::TheaterOff));
      }else if(!d.active()){
        label(180,214,f29,ice,tr(ui::Theater));
        label(180,245,f18,dim,string(title(n))+"  /  "+output(n));
        button(tr(ui::Activities),color,291);
      }else{
        bool playable=live>=0&&!game&&d.playback();
        if(playable){disc(222,170,22,bg);disc(222,170,19,mint);mask(222,170,d.playing()?pause26:play26,bg);}
        label(180,211,f29,ice,live<0?tr(ui::Theater):title(live));
        string sub=live<0?tr(ui::Source):output(live);
        if(live>=2&&d.st[EPSON]=="warmup")sub=tr(ui::Warm);
        else if(live>=2&&d.cinemaReady())sub+=string(" / ")+d.colorName();
        else if(game&&!d.on(PS5))sub+=string(" / ")+tr(ui::Sleeping);
        else if(playable)sub+=string(" / ")+tr(d.playing()?ui::Playing:ui::Paused);
        label(180,242,width(f18,sub)>250?f15:f18,color,sub);
        pill(150,284,119,50,panel);label(150,284,f22,ice,tr(ui::Modes),105);
        disc(241,284,25,0x451e28);mask(241,284,power26,coral);
      }
      break;
    }
    case MODES:{
      int n=d.focus; color=n%2?blue:mint;
      top(tr(ui::ActivityTitle),color);large(n);
      for(int dir:{-1,1}){
        int next=(n+dir+4)%4,x=180+dir*118;
        small(x,144,badge(next),next%2?blue:mint);
        mask(x,192,next>=2?projector_screen26:television_simple26,dim);
      }
      label(180,210,f29,ice,title(n));
      label(180,240,f22,color,tr(n<2?ui::OnTv:ui::OnProjector));
      bool same=live==n && (n%2?d.on(PS5):d.playback());
      button(d.busy()?tr(ui::Busy):same?tr(ui::Return):d.handoff()?tr(ui::Move):tr(ui::Start),color,286);
      dots(n,color);break;
    }
    case HUE:{
      int i=d.hue;
      bool hue=d.room==3;
      const Stamp big[]={lamp72,lamp72,cube72,spiral72,palette72};
      const Stamp little[]={lamp38,lamp38,cube38,spiral38,palette38};
      const int hues[]={2,2,1,4,0};
      int value=d.brightness(i);
      color=hue?tones[hues[i]]:gold;
      top(tr(hue?ui::HueTitle:ui::Walls),color);
      paint(180,149,glows[hue?hues[i]:2]);
      mask(180,149-drift,hue?big[i]:i==allLights?wall72:lightbulb_filament72,color);
      small(62,144,hue?little[(i+4)%5]:caret_left38,dim);
      small(298,144,hue?little[(i+1)%5]:caret_right38,dim);
      label(180,216,f29,ice,tr(hue?ui::lights[i]:ui::walls[i]));
      label(180,249,f18,dim,value<0?tr(ui::Unavailable):value==0?tr(ui::Off):std::to_string(value)+"%");
      pill(180,290,138,43,panel);label(180,290,f18,color,tr(ui::Dimmer));
      dots((i+1)%5,color,5);break;
    }
    case ROOM:{
      int k=d.room;
      const Stamp big[]={fan72,lamp_pendant72,wall72,palette72,cooking_pot72,fork_knife72,storefront72};
      const Stamp little[]={fan38,lamp_pendant38,wall38,palette38,cooking_pot38,fork_knife38,storefront38};
      bool relay=k>=4;
      Field f=relay?Field(KITCHEN+k-4):LIGHT;
      bool locked=k==3 && d.hueLocked();
      color=k==0?mint:locked?dim:relay&&!d.on(f)?ice:gold;
      top(tr(ui::RoomTitle),color);
      paint(180,149,glows[k==0?0:relay&&!d.on(f)?5:2]);mask(180,149-drift,big[k],color);
      small(62,144,little[(k+roomCount-1)%roomCount],dim);small(298,144,little[(k+1)%roomCount],dim);
      label(180,216,f29,ice,tr(ui::rooms[k]));
      string line=tr(ui::Unavailable);
      if(k==0&&d.speed()>=0)line=tr(ui::speeds[d.speed()]);
      if((k==1||relay)&&d.ready(f))line=tr(d.on(f)?ui::On:ui::Off);
      if(k==2 || k==3){
        int count=0,available=0;
        for(int i=0;i<4;i++){
          Field lamp=Field((k==3?LEFT:WALL_LU)+i);
          count+=d.on(lamp);available+=d.ready(lamp);
        }
        if(available)line=std::to_string(count)+" / 4";
      }
      if(locked)line=d.on(TV)?string("Philips Hue / ")+tr(ui::Tv):tr(ui::NotReady);
      label(180,249,f18,dim,line,274);
      if(relay){
        pill(180,290,110,43,d.on(f)?gold:panel);
        mask(180,290,power26,d.on(f)?bg:ice);
      }else{
        pill(180,290,138,43,panel);
        label(180,290,f18,color,tr(locked?ui::Locked:k>=2?ui::Browse:k==0?ui::Speed:ui::Controls),126);
      }
      dots(k,color,roomCount);break;
    }
    case SOUND:case CEILING:{
      bool audio=d.page==SOUND;
      top(audio?tr(ui::AudioTitle):tr(ui::LightTitle),audio?lilac:gold);
      if(audio){
        tile(115,115,moon_stars38,tr(ui::Night),lilac,d.on(NIGHT),d.ready(NIGHT));
        tile(245,115,chat_text38,tr(ui::Speech),mint,d.on(VOICE),d.ready(VOICE));
        tile(115,226,speaker_slash38,tr(ui::Mute),coral,d.muted(),d.muteKnown());
        tile(245,226,film_slate38,tr(ui::Cinema),gold,d.cinemaReady()&&d.st[COLOR_MODE]==ui::Cinema.en,d.cinemaReady());
        label(180,312,f15,dim,d.cinemaReady()?d.colorName():"Sonos  /  "+vol()+"%");
      }else{
        tile(115,115,power38,d.on(LIGHT)?tr(ui::On):tr(ui::Off),gold,d.on(LIGHT),d.ready(LIGHT));
        tile(245,115,moon_stars38,tr(ui::Night),lilac,false,d.on(LIGHT));
        tile(115,226,sun_horizon38,tr(ui::Darker),gold,false,d.on(LIGHT));
        tile(245,226,sun38,tr(ui::Brighter),gold,false,d.on(LIGHT));
      }break;
    }
    case VOLUME:case FAN:case DIM:{
      bool audio=d.page==VOLUME,fan=d.page==FAN;
      int amount=audio?v:fan?d.adjust*100/3:d.adjust;
      color=audio?d.muted()?coral:lilac:fan?mint:gold;
      paint(180,143,glows[audio?d.muted()?3:4:fan?0:2]);
      scale(amount,color);
      if(audio)label(180,57,f18,ice,"SONOS");
      else top(fan?tr(ui::FanTitle):tr(d.room==3?ui::lights[d.hue]:ui::walls[d.hue]),color);
      mask(180,117,audio?d.muted()?speaker_slash72:speaker_high72:fan?fan72:d.room==2?wall72:d.hue==allLights?palette72:d.hue==2?cube72:d.hue==3?spiral72:lamp72,color);
      if(!audio)sides(172,color);
      label(180,194,fan?f40:f66,ice,fan?string(tr(ui::speeds[d.adjust])):amount<0?string("--"):std::to_string(amount)+"%",fan?171:255);
      if(audio)label(180,272,f22,color,d.delta || (d.waking && !d.freshVolume())?tr(ui::Connecting):d.muted()?tr(ui::Muted):"Playbase",220);
      else if(!fan){
        pill(180,280,130,54,amount>0?gold:panel);
        mask(180,280,power38,amount>0?bg:ice);
      }else{
        int current=d.speed();
        string status=current<0?tr(ui::Offline):string(tr(ui::speeds[current]));
        label(180,239,f18,dim,tr(ui::Now)+status);
        button(current==d.adjust?tr(ui::Done):tr(ui::Apply),color,287);
      }
      break;
    }
    case STOP:
      top(tr(ui::StopTitle),coral);paint(180,146,glows[3]);mask(180,130,power72,coral);
      label(180,193,f29,ice,tr(ui::End));
      pill(119,253,108,52,panel);label(119,253,f18,ice,tr(ui::Cancel),98);
      pill(241,253,108,52,coral);label(241,253,f18,bg,tr(ui::AllOff),98);break;
    case CLOCK:{

      char time[12];snprintf(time,sizeof time,"%02d:%02d",d.hour,d.minute);

      if(d.hour<0)std::strcpy(time,"--:--");
      bool playerVisible=d.media()!=TOTAL;
      for(int i=0;i<60;i++)hand(i*6,i%5?166:playerVisible?161:150,171,i%5?2:playerVisible?3:5,i%5?0x323d49:dim);
      if(playerVisible){nowPlaying(d,time);break;}
      if(d.style==1){
        string info=live<0?valid(d.st[TEMPERATURE])?d.st[TEMPERATURE]+" °C":"":output(live);
        battery(180,75,d.battery);
        label(180,154,f66,ice,time);
        label(180,222,f22,color,live<0?tr(ui::Room):title(live));
        label(180,253,f18,dim,info);
        break;
      }
      // Pick the quadrant furthest from both hands for the complication.
      int best=0;
      float clearance=-1;
      for(int i=0;i<4;i++){
        float a=i*90.f;
        float free=1-std::max(cosf((a-d.hour*30-d.minute*.5f)*.017453293f),
                              cosf((a-d.minute*6)*.017453293f));
        if(free>clearance){best=i;clearance=free;}
      }
      int x=best==1?280:best==3?80:180,y=best==0?80:best==2?280:180;
      battery(x,y-16,d.battery);
      label(x,y+14,f18,dim,time);
      hand(d.hour*30+d.minute*.5f,-12,80,14,bg);
      hand(d.hour*30+d.minute*.5f,-12,80,10,ice);
      hand(d.minute*6,-15,130,10,bg);
      hand(d.minute*6,-15,130,6,color);
      disc(180,180,9,color);disc(180,180,4,bg);break;
    }}
    if(d.pressed&&!d.cancel&&(d.page!=CLOCK||d.media()!=TOTAL)){
      for(int a=0;a<360;a+=6){
        float u=a*.017453293f,v=(a+6)*.017453293f;
        stroke(d.sx+31*cosf(u),d.sy+31*sinf(u),d.sx+31*cosf(v),d.sy+31*sinf(v),2,ice);
      }
    }
    if(!d.banner.empty()){
      int w=width(f18,d.banner)+36;
      pill(180,181,w,50,0x354153);
      label(180,181,f18,ice,d.banner);
    }
  }
};
} // lounge
