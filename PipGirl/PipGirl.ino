// Pip-Girl V0.6.5 - optimized graphics and live diagnostics
#include <TFT_eSPI.h>
#include <SPI.h>
#include <Preferences.h>
#include <esp_arduino_version.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <esp_ota_ops.h>
#include <XPT2046_Touchscreen.h>
TFT_eSPI tft;
// Set true if colours remain inverted on your display.
const bool DISPLAY_INVERSION = true;
SPIClass touchSPI(VSPI);
XPT2046_Touchscreen touch(33, 36);
uint16_t pink, bg, dim;
const char* tabs[] = { "STAT", "INV", "DATA", "MAP", "RADIO" };
const char* subs[5][7] = { { "STATUS", "SPECIAL", "PERKS" }, { "WEAPONS", "APPAREL", "AID", "MISC", "JUNK", "MODS", "AMMO" }, { "QUESTS", "WORKSHOPS", "STATS", "SETTINGS", "DIAGNOSTICS", "CUSTOM RGB" }, { "WORLD MAP", "LOCAL MAP" }, { "STATIONS" } };
const int counts[] = { 3, 7, 6, 2, 1 };
int tab = 0, sub = 0, selected = 0;
bool held = false;
int sx, sy;
// Adjust these endpoints after checking raw touch coordinates.
const int XMIN = 200, XMAX = 3700, YMIN = 240, YMAX = 3800;
#include "RetroFont.h"
void retro(const char* s,int x,int y,uint16_t fg,uint16_t back,int scale=1) {
  tft.startWrite();
  while(*s && x+7*scale<=320) {
    unsigned char c=*s++; if(c<32||c>126)c='?';
    tft.fillRect(x,y,7*scale,13*scale,back);
    for(int j=0;j<13;j++) {uint8_t row=pgm_read_byte(retroGlyphs+(c-32)*13+j); for(int i=0;i<7;) { if(!(row&(1<<(6-i)))) {i++;continue;} int k=i+1; while(k<7 && (row&(1<<(6-k)))) k++; tft.fillRect(x+i*scale,y+j*scale,(k-i)*scale,scale,fg); i=k; }}
    x+=7*scale;
  }
  tft.endWrite();
}
void label(const char* s,int x,int y,int size=1){retro(s,x,y,pink,bg,size);}
void centered(const char* s,int x,int y){retro(s,x-(int)strlen(s)*7/2,y,pink,bg);}
Preferences prefs;
int theme = 0, brightness = 85, volume = 40;
bool scanlines = true, flicker = false, sounds = true;
const char* themes[] = { "Hot Pink", "Amber", "Blue", "Classic Green", "Custom RGB" };
uint32_t soundUntil = 0;
int customRGB[3] = {255,24,60};
void backlight() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(21, brightness * 255 / 100);
#else
  ledcWrite(0, brightness * 255 / 100);
#endif
}
void audio(uint16_t hz) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(26, hz);
  if (hz) ledcWrite(26, volume * 90 / 100);
#else
  ledcWriteTone(2, hz);
  if (hz) ledcWrite(2, volume * 90 / 100);
#endif
}
void beep(int hz = 950, int ms = 45) {
  if (sounds && volume) {
    audio(hz);
    soundUntil = millis() + ms;
  }
}
void palette() {
  const uint8_t rgb[][3] = { { 255, 105, 180 }, { 255, 191, 0 }, { 192, 132, 252 }, { 102, 255, 102 } };
  int r=theme==4?customRGB[0]:rgb[theme][0];
  int g=theme==4?customRGB[1]:rgb[theme][1];
  int b=theme==4?customRGB[2]:rgb[theme][2];
  pink=tft.color565(r,g,b); dim=tft.color565(r/3,g/3,b/3);
  bg = tft.color565(16, 8, 16);
}
void saveSettings() {
  prefs.putInt("theme", theme);
  prefs.putInt("bright", brightness);
  prefs.putInt("volume", volume);
  prefs.putBool("scan", scanlines);
  prefs.putBool("flicker", flicker);
  prefs.putBool("sound", sounds);
  prefs.putInt("red",customRGB[0]); prefs.putInt("green",customRGB[1]); prefs.putInt("blue",customRGB[2]);
}
void settings() {
  const char* names[] = { "COLOUR", "BRIGHTNESS", "VOLUME", "SCANLINES", "FLICKER", "SOUND" };
  for (int i = 0; i < 6; i++) {
    int y = 56 + i * 23;
    label(names[i], 12, y + 5);
    tft.drawRoundRect(150, y, 160, 20, 3, dim);
    tft.setTextDatum(MC_DATUM);
    String v = i == 0 ? String(themes[theme]) : i == 1 ? String(brightness) + "%"
                                              : i == 2 ? String(volume) + "%"
                                                       : String((i == 3 ? scanlines : i == 4 ? flicker
                                                                                             : sounds)
                                                                  ? "ON"
                                                                  : "OFF");
    tft.setTextColor(pink, bg);
    tft.drawString(v, 230, y + 10, 1);
    tft.setTextDatum(TL_DATUM);
    label("-", 156, y + 5);
    label("+", 299, y + 5);
  }
}
void changeSetting(int x, int y) {
  int i = (y - 56) / 23;
  int d = x < 230 ? -1 : 1;
  if (y < 56 || i > 5 || x < 150) return;
  switch (i) {
    case 0:
      theme = (theme + d + 5) % 5;
      palette();
      break;
    case 1:
      brightness = constrain(brightness + d * 10, 10, 100);
      backlight();
      break;
    case 2: volume = constrain(volume + d * 10, 0, 100); break;
    case 3: scanlines = !scanlines; break;
    case 4: flicker = !flicker; break;
    case 5: sounds = !sounds; break;
  }
  saveSettings();
}
void rgbPage() {
  const char* names[]={"RED","GREEN","BLUE"};
  const uint16_t swatches[]={TFT_RED,TFT_GREEN,TFT_BLUE};
  for(int i=0;i<3;i++) {
    int y=59+i*33; char number[8]; snprintf(number,sizeof(number),"%d",customRGB[i]);
    label(names[i],10,y); tft.fillRect(70,y,12,13,swatches[i]);
    tft.drawRect(91,y,30,19,pink); label("-",103,y+3);
    centered(number,160,y+3); tft.drawRect(199,y,30,19,pink); label("+",211,y+3);
    tft.drawRect(237,y,70,13,dim); tft.fillRect(238,y+1,customRGB[i]*68/255,11,swatches[i]);
  }
  tft.drawRect(12,160,296,16,dim); tft.fillRect(13,161,294,14,tft.color565(customRGB[0],customRGB[1],customRGB[2]));
  label("RESET RGB: 255 / 24 / 60",12,182);
}
void changeRGB(int x,int y) {
  if(y>=180 && y<200) {customRGB[0]=255;customRGB[1]=24;customRGB[2]=60;}
  else if(y>=59 && y<158) {
    int i=(y-59)/33; if((y-59)%33>=22) return;
    int d=(x>=91 && x<=121)?-4:(x>=199 && x<=229)?4:0;
    if(!d)return;
    int old=customRGB[i]; customRGB[i]=constrain(old+d,0,255);
    if(max(customRGB[0],max(customRGB[1],customRGB[2]))<48) customRGB[i]=old;
  } else return;
  theme=4;palette();saveSettings();
}
TFT_eSprite art(&tft);
#include "Artwork.h"
bool spriteOK = false;
uint8_t spriteDepth = 0;
uint32_t lastFrame = 0, lastArtUs = 0;
uint32_t lastDiag = 0;
int lastBob = -1, lastBlink = -1, lastBar = -1, lastMood=-1;
uint32_t moodStart=0, nextMood=0;
int mood=0;
// Animation sequences use only flash-resident full-body standing frames.
const uint8_t waveSeq[]={0,9,10,11,18,19,18,11,18,19,18,11,10,9,0};
const uint8_t stretchSeq[]={0,12,13,14,14,14,13,12,0};
const uint8_t hipsSeq[]={0,15,16,17,17,17,17,16,15,0};
const uint8_t tiltSeq[]={0,3,4,4,4,3,0};
const uint8_t shiftSeq[]={0,6,5,6,0,7,8,7,0};
void reactGirl(){mood=1;moodStart=millis();nextMood=moodStart+18000;}
void girl(bool force) {
  if (!spriteOK) {
    if(force) label("Graphics memory unavailable", 65, 100);
    return;
  }
  uint32_t now=millis();
  if(!nextMood) nextMood=now+18000;
  if(!mood && (int32_t)(now-nextMood)>=0){mood=random(2,7);moodStart=now;nextMood=now+random(18000,32000);}
  const uint8_t breathe[]={0,1,2,1};
  int bob=breathe[(now/500)%4],blink=0;
  if(now%4200<180){bob=0;blink=1;}
  uint32_t age=now-moodStart;
  if(mood==1){ // tap: wink then a friendly wave
    if(age<260){bob=0;blink=2;}
    else if((age-260)/125<sizeof(waveSeq)){bob=waveSeq[(age-260)/125];blink=0;}
    else mood=0;
  } else if(mood>=2){
    const uint8_t *seq=nullptr; size_t len=0; unsigned interval=160;
    switch(mood){
      case 2: seq=waveSeq;len=sizeof(waveSeq);interval=125;break;
      case 3: seq=stretchSeq;len=sizeof(stretchSeq);interval=220;break;
      case 4: seq=hipsSeq;len=sizeof(hipsSeq);interval=240;break;
      case 5: seq=tiltSeq;len=sizeof(tiltSeq);interval=220;break;
      case 6: seq=shiftSeq;len=sizeof(shiftSeq);interval=200;break;
    }
    if(seq && age/interval<len){bob=seq[age/interval];blink=0;}else mood=0;
  }
  int frameMood=mood;

  int bar = (now / 180) % 6;
  if(force || bob != lastBob || blink != lastBlink || frameMood != lastMood) {
    uint32_t started = micros();
    art.fillSprite(bg);
    drawStatusGirl(art,75,1,bob,blink,frameMood);
    scanArt();
    // Only the 100-pixel-wide mascot region changes; side bars stay on screen.
    art.pushSprite(110, 53, 25, 0, 100, 150);
    lastArtUs = micros() - started;
    lastBob = bob; lastBlink = blink; lastMood=frameMood;
  }
  if(force || bar != lastBar) {
    tft.startWrite();
    for(int i=0;i<6;i++) {
      int x=i<3?60:224, y=53+22+(i%3)*48;
      if(force) {
        tft.setTextSize(1); tft.setTextColor(pink,bg);
        tft.setCursor(x,y-10); tft.print("100%");
        tft.drawRect(x,y,36,6,pink); tft.fillRect(x+2,y+2,32,2,pink);
        if(scanlines) for(int yy=y-10;yy<=y+5;yy++) if((yy-53)%5==3) tft.drawFastHLine(x,yy,36,bg);
      }
      if(force || i==bar || i==lastBar) tft.drawFastHLine(x,y+8,36,i==bar?pink:bg);
    }
    tft.endWrite();
    lastBar=bar;
  }
}
void diagnostics(bool force) {
  static char previous[10][32] = {};
  const char* names[] = {"CPU CLOCK","FREE HEAP","MIN FREE HEAP","LARGEST BLOCK","APP FLASH USED","ART BUFFER","LAST ART DRAW","UPTIME","GPS MODULE","DFPLAYER"};
  char value[10][32];
  snprintf(value[0],32,"%u MHz",(unsigned)ESP.getCpuFreqMHz());
  snprintf(value[1],32,"%u KB%s",(unsigned)(ESP.getFreeHeap()/1024),ESP.getFreeHeap()<51200?" LOW":ESP.getFreeHeap()<102400?" WARN":"");
  snprintf(value[2],32,"%u KB%s",(unsigned)(ESP.getMinFreeHeap()/1024),ESP.getMinFreeHeap()<40960?" LOW":ESP.getMinFreeHeap()<81920?" WARN":"");
  snprintf(value[3],32,"%u KB%s",(unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)/1024),heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)<25600?" LOW":heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)<51200?" WARN":"");
  const esp_partition_t* app = esp_ota_get_running_partition();
  if(app) snprintf(value[4],32,"%u/%u KB",(unsigned)(ESP.getSketchSize()/1024),(unsigned)(app->size/1024));
  else snprintf(value[4],32,"%u KB",(unsigned)(ESP.getSketchSize()/1024));
  if(spriteOK) snprintf(value[5],32,"%u KB / %u BIT",(unsigned)(150*150*spriteDepth/8/1024),(unsigned)spriteDepth);
  else snprintf(value[5],32,"NOT ALLOCATED");
  if(lastArtUs) snprintf(value[6],32,"%lu.%lu ms%s",(unsigned long)(lastArtUs/1000),(unsigned long)((lastArtUs/100)%10),lastArtUs>40000?" SLOW":lastArtUs>20000?" WARN":"");
  else snprintf(value[6],32,"NO SAMPLE");
  // Extend millis across rollover for uptime.
  uint64_t seconds = esp_timer_get_time()/1000000ULL;
  snprintf(value[7],32,"%llu:%02u:%02u",(unsigned long long)(seconds/3600),(unsigned)(seconds/60%60),(unsigned)(seconds%60));
  snprintf(value[8],32,"NOT ENABLED"); snprintf(value[9],32,"NOT ENABLED");
  for(int i=0;i<10;i++) {
    int y=55+i*14;
    if(force) label(names[i],8,y);
    if(force || strcmp(previous[i],value[i])) {
      tft.fillRect(158,y,154,13,bg);
      label(value[i],158,y);
      snprintf(previous[i],32,"%s",value[i]);
    }
  }
  lastDiag=millis();
}
const char* items[5][7][7] = { { {}, { "Strength", "Perception", "Endurance", "Charisma", "Intelligence", "Agility", "Luck" }, { "Fortune Finder", "Scrounger", "Life Giver" } }, { { "10mm Pistol", "Laser Pistol", "Combat Knife" }, { "Vault Suit", "Pink Jacket", "Boots" }, { "Stimpak", "RadAway", "Water" }, { "Bobby Pin", "Holotape" }, { "Copper", "Aluminum" }, { "Scope", "Grip" }, { "10mm", "Fusion Cell" } }, { { "Explore the Commonwealth", "Find a settlement" }, { "Sanctuary Hills", "Red Rocket" }, { "Locations discovered: 0", "Quests completed: 0" } }, { {}, {} }, { { "Diamond City Radio", "Classical Radio", "Emergency Broadcast" } } };
void drawPreview() {
  if (!spriteOK) return;
  art.fillSprite(bg);
  if (tab == 0 && sub == 1) {
    drawMascot(art, 75, 0, 0, false, selected + 1);
  } else if (tab == 0 && sub == 2) {
    drawMascot(art, 75, 0, 0, false, selected == 0 ? 7 : selected == 1 ? 2
                                                                        : 4);
  } else {
    drawItem(art, sub, selected);
    art.setTextColor(pink,bg); art.setTextSize(1);
    art.setCursor(15, 130);
    art.print(sub == 0 ? "DMG (DEMO): 18" : sub == 1 ? "ARMOR (DEMO): 5"
                                                     : "QTY (DEMO): 1");
  }
  // Only the right half is copied; list remains untouched.
  scanArt();
  art.pushSprite(170, 53);
}
void draw() {
  tft.fillScreen(bg);
  for (int i = 0; i < 5; i++) {
    int x = i * 64;
    if (i == tab) {
      tft.drawFastVLine(x + 2, 5, 21, pink);
      tft.drawFastHLine(x + 2, 5, 60, pink);
      tft.drawFastVLine(x + 61, 5, 21, pink);
    };
    tft.setTextColor(pink, bg);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    centered(tabs[i], x + 32, 8);
    tft.setTextDatum(TL_DATUM);
  }
  tft.drawFastHLine(0, 28, 320, pink);
  tft.drawFastHLine(5, 50, 310, dim);
  // Submenu strip shows current submenu and adjacent choices; tap sides to cycle.
  label("<", 8, 39, 1);
  label(">", 306, 39, 1);
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(pink, bg);
  centered(subs[tab][sub], 160, 35);
  tft.setTextDatum(TL_DATUM);
  if (tab == 0 && sub == 0) girl(true);
  else if (tab == 2 && sub == 3) settings();
  else if (tab == 2 && sub == 4) diagnostics(true);
  else if (tab == 2 && sub == 5) rgbPage();
  else if (tab == 3) {
    if(sub==0) { bitmap(tft,MapMask,(320-MapMask.w)/2,55); }
    else {
      for(int x=10;x<310;x+=20)tft.drawFastVLine(x,55,140,dim);
      for(int y=55;y<195;y+=20)tft.drawFastHLine(10,y,300,dim);
      tft.drawRoundRect(92,75,136,105,3,pink);tft.drawFastVLine(160,75,105,pink);
      tft.drawFastHLine(92,128,136,pink);tft.fillTriangle(160,108,154,120,166,120,pink);
    }
    label(sub==0?"COMMONWEALTH / DEMO":"LOCAL MAP / DEMO",12,187);
  } else {
    for (int i = 0; i < 7 && items[tab][sub][i]; i++) {
      int y = 55 + i * 20;
      if (i == selected) tft.fillRect(5, y - 2, (tab == 1 || (tab == 0 && sub >= 1)) ? 160 : 310, 19, dim);
      tft.setTextColor(pink, i == selected ? dim : bg);
      tft.setTextSize(1);
      tft.setCursor(10, y + 3);
      retro(items[tab][sub][i],10,y+1,pink,i==selected?dim:bg);
      if (tab == 0 && sub == 1) {
        tft.setCursor(145, y + 3);
        tft.print(5 + i % 4);
      }
    }
  }
  if (tab == 1 || (tab == 0 && sub >= 1)) drawPreview();
  if(tab==2 && sub==0) bitmap(tft,QuestMask,180,96);
  if(tab==4) bitmap(tft,RadioMask,215,59);
  tft.drawFastVLine(110,205,20,dim);tft.drawFastVLine(242,205,20,dim);
  tft.drawFastHLine(5, 204, 310, pink);
  label("HP 100/100", 8, 210);
  label("LEVEL 01", 135, 210);
  label("AP 90/90", 254, 210);
  centered("PIP-GIRL 3000 MK IV v0.6.5",160,226);
}
void radioWave() {
  tft.startWrite();
  tft.fillRect(8, 123, 304, 77, bg);
  for(int x=10;x<310;x+=15)tft.drawFastVLine(x,126,50,dim);
  for(int y=128;y<177;y+=12)tft.drawFastHLine(10,y,300,dim);
  tft.drawFastHLine(8, 158, 304, dim);
  for (int x = 10; x < 310; x += 5) {
    int h = 3 + abs((int)(20 * sin(x * .13 + millis() * .008) * sin(x * .047)));
    tft.drawFastVLine(x, 158 - h, 2 * h, pink);
  }
  tft.endWrite();
  centered("FM / SIMULATED SIGNAL",160,185);
}
// Boot timing is active time only; paused time never advances the sequence.
const uint32_t BOOT_INTRO_MS = 1200;
const uint32_t BOOT_STEP_MS = 1000;
const uint32_t BOOT_FINAL_MS = 4000;
void runBootSequence() {
  tft.fillScreen(bg);
  bitmap(tft,LogoMask,12,12);
  bitmap(tft,ThumbMask,198,18);
  label("PERSONAL TERMINAL V0.6.5",12,88);
  const char* checks[] = {"DISPLAY .... OK", "TOUCH ...... READY", spriteOK ? "GRAPHICS ... READY" : "GRAPHICS ... FAIL", "VAULT ...... ONLINE"};
  tft.drawRect(20,185,280,9,pink);
  centered("TAP ANYWHERE TO PAUSE",160,215);
  bool paused=false, raw=touch.touched(), stable=false;
  uint32_t now=millis(), changed=now, previous=now;
  uint32_t remaining=BOOT_INTRO_MS;
  uint32_t toneStart=0;
  bool tonePlaying=false;
  int step=0;
  while(true) {
    now=millis();
    uint32_t elapsed=now-previous;
    previous=now;
    bool pressed=touch.touched();
    if(pressed!=raw) {raw=pressed;changed=now;}
    if(raw!=stable && now-changed>=40) {
      stable=raw;
      if(stable) {
        paused=!paused;
        if(tonePlaying) {audio(0);tonePlaying=false;}
        tft.fillRect(0,201,320,39,bg);
        if(paused) {
          centered("BOOT PAUSED",160,201);
          centered("TAP ANYWHERE TO RESUME",160,219);
        } else centered("TAP ANYWHERE TO PAUSE",160,215);
      }
    }
    if(tonePlaying && now-toneStart>=65) {audio(0);tonePlaying=false;}
    // Freeze at the first touch sample, and wait for a debounced release
    // before completing a stage or entering the normal menu.
    if(!paused && !raw && !stable && now-changed>=40) {
      remaining=elapsed>=remaining ? 0 : remaining-elapsed;
      if(!remaining) {
        if(step==4) break;
        label(checks[step],12,108+step*18);
        tft.fillRect(22,187,69*(step+1),5,pink);
        if(sounds && volume) {audio(440+step*150);toneStart=millis();tonePlaying=true;}
        ++step;
        remaining=step==4 ? BOOT_FINAL_MS : BOOT_STEP_MS;
        previous=millis();
      }
    }
    delay(10);
  }
  audio(0);
  held=false;
}
void setup() {
  Serial.begin(115200);
  tft.init();
  tft.invertDisplay(DISPLAY_INVERSION);
  tft.setRotation(1);
  prefs.begin("pipgirl", false);
  theme = constrain(prefs.getInt("theme", 0), 0, 4);
  customRGB[0]=constrain(prefs.getInt("red",255),0,255);
  customRGB[1]=constrain(prefs.getInt("green",24),0,255);
  customRGB[2]=constrain(prefs.getInt("blue",60),0,255);
  brightness = constrain(prefs.getInt("bright", 85), 10, 100);
  volume = constrain(prefs.getInt("volume", 40), 0, 100);
  scanlines = prefs.getBool("scan", true);
  flicker = prefs.getBool("flicker", false);
  sounds = prefs.getBool("sound", true);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(21, 5000, 8);
  ledcAttach(26, 1000, 8);
#else
  ledcSetup(0, 5000, 8);
  ledcAttachPin(21, 0);
  ledcSetup(2, 1000, 8);
  ledcAttachPin(26, 2);
#endif
  backlight();
  audio(0);
  touchSPI.begin(25, 39, 32, 33);
  touch.begin(touchSPI);
  touch.setRotation(1);
  palette();
  art.setColorDepth(16);
  spriteOK = art.createSprite(150, 150) != nullptr;
  if(spriteOK) spriteDepth=16;
  else {art.deleteSprite();art.setColorDepth(8);spriteOK=art.createSprite(150,150)!=nullptr; if(spriteOK) spriteDepth=8;}
  Serial.printf("Artwork sprite: %s, %u bit, %u bytes pixel payload\n", spriteOK ? "allocated" : "unavailable", (unsigned)spriteDepth, (unsigned)(150*150*spriteDepth/8));
  Serial.printf("Heap: %u bytes; largest block: %u bytes\n", (unsigned)ESP.getFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  runBootSequence();
  draw();
}
void loop() {
  if (touch.touched()) {
    TS_Point p = touch.getPoint();
    int x = constrain(map(p.x, XMIN, XMAX, 0, 319), 0, 319);
    int y = constrain(map(p.y, YMIN, YMAX, 0, 239), 0, 239);
    if (!held) {
      held = true;
      sx = x;
      sy = y;
      Serial.printf("Raw touch: %d,%d\n", p.x, p.y);
    } else if (abs(x - sx) > 65 && sy > 50 && sy < 200) {
      sub = (sub + (x < sx ? 1 : counts[tab] - 1)) % counts[tab];
      selected = 0;
      sy = -100;
      beep();
      draw();
    }
  } else if (held) {
    held = false;
    if (sy >= 0 && sy < 29) {
      tab = constrain(sx / 64, 0, 4);
      sub = selected = 0;
      beep();
      draw();
    } else if (sy >= 29 && sy < 53) {
      sub = (sub + (sx < 160 ? counts[tab] - 1 : 1)) % counts[tab];
      selected = 0;
      beep();
      draw();
    } else if (sy >= 55 && sy < 195) {
      if(tab==0 && sub==0 && sx>=110 && sx<210) {reactGirl();beep(1300);girl(true);}
      else if(tab==2 && sub==5) {changeRGB(sx,sy);beep();draw();}
      else if (tab == 2 && sub == 3) {
        changeSetting(sx, sy);
        beep();
        draw();
      } else {
        int i = (sy - 55) / 20;
        if (items[tab][sub][i]) {
          selected = i;
          beep(tab == 4 ? 1450 : 1100);
          draw();
        }
      }
    }
  }
  if (tab == 0 && sub == 0 && !held && millis() - lastFrame >= 60) {
    lastFrame = millis();
    girl(false);
  }
  if(tab==2 && sub==4 && !held && millis()-lastDiag>=1000) diagnostics(false);
  if (soundUntil && (int32_t)(millis() - soundUntil) >= 0) {
    audio(0);
    soundUntil = 0;
  }
  static uint32_t radioFrame = 0;
  if (tab == 4 && !held && millis() - radioFrame > 120) {
    radioFrame = millis();
    radioWave();
  }
  static bool wasFlicker = false;
  bool pulse = flicker && millis() % 5300 < 45;
  if (pulse != wasFlicker) {
    wasFlicker = pulse;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(21, (pulse ? brightness * 2 / 3 : brightness) * 255 / 100);
#else
    ledcWrite(0, (pulse ? brightness * 2 / 3 : brightness) * 255 / 100);
#endif
  }
  delay(15);
}
