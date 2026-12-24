#pragma once
#include "face.h"
#include "esphome/components/api/custom_api_device.h"
#include "esphome/components/i2c/i2c_bus.h"
#include "esp_heap_caps.h"
#include "esp_sleep.h"
#include "esp_pm.h"
#include "esp_system.h"
#include "esp_rtc_time.h"
#include "driver/gpio.h"
#include <atomic>
namespace lounge {
inline Dial dial;
constexpr gpio_num_t inputs[]={GPIO_NUM_7, GPIO_NUM_8, GPIO_NUM_9};
inline esp_pm_lock_handle_t activeLock=nullptr;
inline std::atomic<bool> wakeEvent{false};
inline bool asleep=false,dozing=false,resuming=false;
inline uint32_t resumeAt=0,lastDraw=0;
inline float activeLevel=-1.0f;
inline float backlightLevel(int bars){return bars>=0 && bars<=2 ? 0.15f : 0.35f;}

// Capture the wake latch before automatic light sleep can replace its cause.
static RTC_DATA_ATTR uint64_t sleepAtUs=0;
static RTC_DATA_ATTR SleepView savedView{};
inline char lastBoot[112]{};
inline bool deepWake=false;
inline void recordBoot(){
  auto reset=esp_reset_reason();
  auto causes=esp_sleep_get_wakeup_causes();
  auto mask=esp_sleep_get_ext1_wakeup_status();
  deepWake=reset==ESP_RST_DEEPSLEEP;
  uint64_t current=esp_rtc_get_time_us();
  uint32_t dt=deepWake && sleepAtUs && current>sleepAtUs ? (current-sleepAtUs)/1000 : 0;
  const char *why=reset==ESP_RST_SW?"Software restart":reset==ESP_RST_POWERON?"Power on":
      reset==ESP_RST_PANIC?"Panic":reset==ESP_RST_BROWNOUT?"Brownout":"Reset";
  if(!deepWake){
    snprintf(lastBoot,sizeof lastBoot,"%s (%d)",why,int(reset));
    return;
  }
  why=mask&BIT(9)?"Touch":mask&BIT(8)?"Clockwise":mask&BIT(7)?"Counterclockwise":
      causes&BIT(ESP_SLEEP_WAKEUP_TIMER)?"Timer":"Other";
  snprintf(lastBoot,sizeof lastBoot,"%s after %lu.%03lu s (pins 0x%lx)",why,
           (unsigned long)(dt/1000),(unsigned long)(dt%1000),(unsigned long)mask);
}
inline void releasePads(){
  gpio_deep_sleep_hold_dis();
  for(auto pin:{GPIO_NUM_47,GPIO_NUM_10,GPIO_NUM_14,GPIO_NUM_21}){
    gpio_hold_dis(pin);
  }
  // Park the S3 side of the PCM5100A switch and PDM mic clock low
  // (keeps MSM261D4030H1CPM in <= 1 uA sleep) without touching boot strap GPIO0.
  for(auto pin:{GPIO_NUM_39,GPIO_NUM_40,GPIO_NUM_41,GPIO_NUM_45}){
    gpio_hold_dis(pin);
    gpio_set_level(pin,0);
    gpio_set_direction(pin,GPIO_MODE_OUTPUT);
    gpio_hold_en(pin);
  }
}
inline bool i2cReadReg(esphome::i2c::I2CBus *bus,uint8_t addr,uint8_t reg,uint8_t &val){
  return bus && bus->write_readv(addr,&reg,1,&val,1)==esphome::i2c::ERROR_OK;
}
inline bool i2cWriteReg(esphome::i2c::I2CBus *bus,uint8_t addr,uint8_t reg,uint8_t val){
  uint8_t buf[2]={reg,val};
  return bus && bus->write(addr,buf,2)==esphome::i2c::ERROR_OK;
}
inline void sleepPeripherals(esphome::i2c::I2CBus *bus,bool touch){
  if(!bus)return;
  uint8_t mode=0;
  if(i2cReadReg(bus,0x5A,0x01,mode)){
    ESP_LOGI("power","DRV2605L mode reg 0x01 = 0x%02X",mode);
    if(!(mode & 0x40)){
      if(i2cWriteReg(bus,0x5A,0x01,0x40))
        ESP_LOGI("power","DRV2605L set to standby (0x40)");
    }
  }else{
    ESP_LOGW("power","DRV2605L (0x5A) read failed");
  }
  if(!touch)return;
  uint8_t disAuto=0,autoTime=0;
  if(i2cReadReg(bus,0x15,0xFE,disAuto)){
    ESP_LOGI("power","CST816 DisAutoSleep 0xFE = 0x%02X",disAuto);
    if(disAuto!=0x00 && i2cWriteReg(bus,0x15,0xFE,0x00))
      ESP_LOGI("power","CST816 enabled auto-sleep");
  }else{
    ESP_LOGW("power","CST816 (0x15) 0xFE read failed");
  }
  if(i2cReadReg(bus,0x15,0xF9,autoTime)){
    ESP_LOGI("power","CST816 AutoSleepTime 0xF9 = %u s",autoTime);
    if(autoTime==0 || autoTime>5){
      if(i2cWriteReg(bus,0x15,0xF9,2))
        ESP_LOGI("power","CST816 AutoSleepTime set to 2 s");
    }
  }else{
    ESP_LOGW("power","CST816 (0x15) 0xF9 read failed");
  }
}
inline void dispatch(const char *action,const Params &args);
inline void boot(){
  dial.send=dispatch;
  if(deepWake)dial.resume(savedView,esphome::millis());
  esp_pm_sleep_cbs_register_config_t cb{};
  cb.exit_cb=[](int64_t,void*) -> esp_err_t {
    if(esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_GPIO))wakeEvent.store(true);
    return ESP_OK;
  };
  if(esp_pm_light_sleep_register_cbs(&cb)!=ESP_OK ||
     esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX,0,"dial",&activeLock)!=ESP_OK){
    ESP_LOGE("power","Power manager not ready");
    return;
  }
  esp_pm_lock_acquire(activeLock);
}

inline bool contact(){
  for(auto pin:inputs)if(!gpio_get_level(pin))return true;
  return false;
}
inline void doze(bool enable){
  if(dozing==enable || !activeLock)return;
  // Level wake and the normal edge handlers share the same GPIO interrupt
  // configuration. Swap modes only while the UI is asleep on battery.
  if(enable){
    wakeEvent.store(false);
    for(auto pin:inputs){
      gpio_intr_disable(pin);
      gpio_wakeup_enable(pin,GPIO_INTR_LOW_LEVEL);
    }
    esp_sleep_enable_gpio_wakeup();
    esp_pm_lock_release(activeLock);
  }else{
    esp_pm_lock_acquire(activeLock);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
    for(auto pin:inputs){
      gpio_wakeup_disable(pin);
      gpio_sleep_sel_dis(pin);
      gpio_set_intr_type(pin,pin==GPIO_NUM_9?GPIO_INTR_NEGEDGE:GPIO_INTR_ANYEDGE);
      gpio_intr_enable(pin);
    }
  }
  dozing=enable;
  ESP_LOGI("power","Connected sleep %s",enable?"enabled":"disabled");
}

// Automatic light sleep arms an RTC timer for the next scheduler tick.
// Stop the PM feature, not just its GPIO wakes: IDF disarms that timer on
// this transition. The next boot restores the ordinary PM configuration.
inline bool stopAutoSleep(){
  esp_pm_config_t pm{};
  if(esp_pm_get_configuration(&pm)!=ESP_OK)return false;
  if(!pm.light_sleep_enable)return true;
  pm.light_sleep_enable=false;
  return esp_pm_configure(&pm)==ESP_OK;
}

template<class Panel,class Light,class Sleep,class Status>
void power(Panel *lcd,Light *backlight,Sleep *standby,Status *status,esphome::i2c::I2CBus *bus=nullptr){
  if(dozing && (wakeEvent.exchange(false) || contact()))dial.input(dial.now);
  if(dial.updating && dial.stage!=LIT)dial.input(dial.now);
  auto command=[lcd](uint8_t code){
    lcd->enable();
    lcd->write_cmd_addr_data(8,0x02,24,uint32_t(code)<<8,&code,0);
    lcd->disable();
  };
  bool dark=dial.stage!=LIT;
  if(dark && !asleep){
    backlight->turn_off();
    activeLevel=0.0f;
    command(0x28); // ST77916 DISP OFF, SLEEP IN
    command(0x10);
    asleep=true;
    ESP_LOGI("power","Display asleep");
  }
  doze(dial.stage==DOZE && dial.battery>=0);
  if(!dark && asleep){
    command(0x11);
    resumeAt=dial.now;
    asleep=false;resuming=true;
  }
  if(resuming && dial.now-resumeAt>=125){
    command(0x29);
    resuming=false;dial.dirty=true;
    float lvl=backlightLevel(dial.battery);
    backlight->set_level(lvl);
    activeLevel=lvl;
    ESP_LOGI("power","Display awake (backlight %.0f%%)",lvl*100.0f);
  }else if(!dark && !asleep && !resuming){
    float lvl=backlightLevel(dial.battery);
    if(lvl!=activeLevel){
      backlight->set_level(lvl);
      activeLevel=lvl;
    }
    if(dial.dirty && dial.now-lastDraw>=45){
      lastDraw=dial.now;
      lcd->update();
    }
  }

  static int reported=-1;
  static uint32_t reportedAt=0;
  if(reported!=dial.stage){
    reported=dial.stage;
    reportedAt=dial.now;
    status->publish_state(dial.stage==LIT?"Awake":dial.stage==DEEP?"Entering deep sleep":
                          dozing?"Connected sleep":"Display off");
  }
  if(dial.stage==DEEP){
    if(contact() || dial.battery<0 || dial.updating || dial.busy()){dial.input(dial.now);return;}
    // Give HA time to receive the transition before ESPHome closes the API.
    if(dial.now-reportedAt<400)return;
    if(!stopAutoSleep()){
      ESP_LOGE("power","Automatic sleep could not be disabled");
      dial.input(dial.now);
      return;
    }
    sleepPeripherals(bus,false);
    // Keep touch out of reset, LCD CS/RST idle high, backlight & mic clock low.
    backlight->turn_off();
    gpio_set_direction(GPIO_NUM_47,GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_47,0);
    gpio_hold_en(GPIO_NUM_47);
    gpio_hold_en(GPIO_NUM_10);
    for(auto pin:{GPIO_NUM_14,GPIO_NUM_21}){
      gpio_set_direction(pin,GPIO_MODE_OUTPUT);
      gpio_set_level(pin,1);
      gpio_hold_en(pin);
    }
    gpio_set_direction(GPIO_NUM_45,GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_45,0);
    gpio_hold_en(GPIO_NUM_45);
    gpio_deep_sleep_hold_en();
    savedView=dial.snapshot();
    sleepAtUs=esp_rtc_get_time_us();
    standby->begin_sleep();
  }
}
inline void dispatch(const char *action, const Params &args){
  if (!esphome::api::global_api_server->is_connected(true)) return;
  static esphome::api::CustomAPIDevice client;
  client.call_homeassistant_service(action,args);
}
inline void draw(esphome::display::Display &it){
  if(!dial.dirty || dial.stage!=LIT || asleep || resuming)return;
  static Face face{static_cast<uint16_t*>(heap_caps_malloc(360*360*2,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT))};
  dial.dirty=false;
  if(!face.pixels){ESP_LOGE("dial","No display memory");return;}
  face.render(dial);
  it.draw_pixels_at(0,0,360,360,reinterpret_cast<const uint8_t*>(face.pixels),esphome::display::COLOR_BITNESS_565,true);
}
}
