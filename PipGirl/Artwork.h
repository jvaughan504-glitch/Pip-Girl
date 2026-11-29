#pragma once
#include "BitmapAssets.h"
// Masks are 4-bit intensity, not fixed RGB colours. Palette applied at render time.
uint16_t shade565(uint8_t v) {
  uint16_t r = (((pink >> 11) & 31)*v + ((bg >> 11)&31)*(15-v)+7)/15;
  uint16_t g = (((pink >> 5) & 63)*v + ((bg >> 5)&63)*(15-v)+7)/15;
  uint16_t b = ((pink & 31)*v + (bg&31)*(15-v)+7)/15;
  return (r<<11)|(g<<5)|b;
}
uint8_t maskAt(const Mask &m, uint32_t pos) {
  uint8_t p = pgm_read_byte(m.data + (pos>>1));
  return (pos&1)?p&15:p>>4;
}
template<class G> void bitmap(G &g,const Mask &m,int x,int y) {
  uint16_t colors[16]; for(int i=0;i<16;i++) colors[i]=shade565(i);
  for(int j=0;j<m.h;j++) {
    int i=0;
    while(i<m.w) {
      uint8_t c=maskAt(m,(uint32_t)j*m.w+i); int k=i+1;
      while(k<m.w && maskAt(m,(uint32_t)j*m.w+k)==c) k++;
      if(c) g.drawFastHLine(x+i,y+j,k-i,colors[c]);
      i=k;
    }
  }
}
// Direct LCD artwork can send all runs in one SPI transaction.
inline void bitmap(TFT_eSPI &g,const Mask &m,int x,int y) {
  g.startWrite();
  bitmap<TFT_eSPI>(g,m,x,y);
  g.endWrite();
}
// Retain the tested primitive item library for items without bitmap artwork.
#define drawMascot legacyMascot
#define drawItem legacyItem
#define scanArt legacyScanArt
#include "LegacyArtwork.h"
#undef drawMascot
#undef drawItem
#undef scanArt
void scanArt(){if(!scanlines)return;for(int y=3;y<150;y+=5)art.drawFastHLine(0,y,art.width(),bg);}
void drawMascot(TFT_eSprite &g,int x,int y,int bob,bool blink,int pose){
  if(!pose){
    bitmap(g,GirlMask,x-GirlMask.w/2,y+bob);
    // Brief eye-line overlay: stylized blink, not a separate illustrated frame.
    if(blink) {g.drawFastHLine(x-5,y+bob+18,5,dim);g.drawFastHLine(x+7,y+bob+18,4,dim);}
    return;
  }
  const Mask *m= &ThumbMask;
  if(pose==1||pose==3||pose==6) m=&FlexMask;
  if(pose==4) m=&CharmMask;
  if(pose==5) m=&WrenchMask;
  int w=m->w*100/m->h; if(w>138)w=138;
  int h=m->h*w/m->w;
  uint16_t cols[16];for(int i=0;i<16;i++)cols[i]=shade565(i);
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){uint8_t c=maskAt(*m,(uint32_t)(j*m->h/h)*m->w+i*m->w/w);if(c)g.drawPixel(x-w/2+i,y+j,cols[c]);}
  // Distinct small attribute emblems, drawn below the portrait.
  const int cy=115,cx=x;
  switch(pose){
    case 1: g.fillRect(cx-18,cy-2,36,4,pink);g.fillRect(cx-18,cy-9,5,18,pink);g.fillRect(cx+13,cy-9,5,18,pink);break;
    case 2: g.drawCircle(cx-8,cy,8,pink);g.drawCircle(cx+8,cy,8,pink);g.drawFastHLine(cx-2,cy-6,5,pink);break;
    case 3: g.drawLine(cx-20,cy,cx-8,cy,pink);g.drawLine(cx-8,cy,cx-3,cy-10,pink);g.drawLine(cx-3,cy-10,cx+3,cy+10,pink);g.drawLine(cx+3,cy+10,cx+8,cy,pink);g.drawLine(cx+8,cy,cx+20,cy,pink);break;
    case 4: g.fillCircle(cx-5,cy-4,6,pink);g.fillCircle(cx+5,cy-4,6,pink);g.fillTriangle(cx-11,cy-2,cx+11,cy-2,cx,cy+11,pink);break;
    case 5: g.drawRect(cx-16,cy-8,32,17,pink);g.drawFastVLine(cx,cy-8,17,pink);break;
    case 6: g.drawLine(cx-12,cy+9,cx+12,cy-9,pink);g.drawLine(cx-12,cy+9,cx-2,cy+9,pink);g.drawLine(cx+12,cy-9,cx+12,cy+1,pink);break;
    case 7: for(int i=0;i<4;i++)g.fillCircle(cx-4+(i%2)*8,cy-4+(i/2)*8,4,pink);g.drawLine(cx,cy,cx-7,cy+13,pink);break;
  }
  // Compact attribute glyphs supplement shared illustrated poses.
  const char* names[]={"","STRENGTH","PERCEPTION","ENDURANCE","CHARISMA","INTELLIGENCE","AGILITY","LUCK"};
  g.setTextSize(1);g.setTextColor(pink,bg);g.setTextDatum(BC_DATUM);
  g.drawString(names[pose],x,147,1);g.setTextDatum(TL_DATUM);
}
void drawItem(TFT_eSprite &g,int category,int item){
  if(category==0 && item==0){bitmap(g,PistolMask,75-PistolMask.w/2,15);return;}
  legacyItem(g,category,item);
}

// All status frames share the original standing canvas and palette.
#include "StandingFrames.h"
void drawStatusGirl(TFT_eSprite &g,int x,int y,int frame,int blink,int mood){
 (void)mood;
 frame=constrain(frame,0,19);
 bitmap(g,StandingFrames[frame],x-GirlMask.w/2,y);
 if(blink && frame==0){
   int left=x-GirlMask.w/2,top=y;
   g.fillRect(left+37,top+16,6,6,shade565(14));
   g.drawLine(left+37,top+19,left+42,top+18,bg);
   if(blink==1){
     g.fillRect(left+47,top+18,6,6,shade565(14));
     g.drawLine(left+47,top+21,left+52,top+20,bg);
   }
 }
}
