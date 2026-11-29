#pragma once
// Original retro mascot, rendered as scalable drawing primitives.
void scanArt(){if(!scanlines)return;for(int y=3;y<150;y+=4)art.drawFastHLine(0,y,320,bg);}
void drawMascot(TFT_eSprite &g,int x,int y,int bob,bool blink,int pose){
 y+=bob;
 auto line=[&](int a,int b,int c,int d,uint16_t col){g.drawLine(x+a,y+b,x+c,y+d,col);};
 auto limb=[&](int a,int b,int c,int d){g.drawWideLine(x+a,y+b,x+c,y+d,12,pink,bg);g.drawWideLine(x+a,y+b,x+c,y+d,8,dim,bg);};
 // Hair silhouette, curled ends and swept fringe.
 g.fillEllipse(x,y+31,29,30,pink);g.fillEllipse(x,y+31,26,27,dim);
 g.fillCircle(x-23,y+48,10,pink);g.fillCircle(x+23,y+48,10,pink);
 g.fillCircle(x-23,y+48,7,dim);g.fillCircle(x+23,y+48,7,dim);
 g.fillEllipse(x,y+33,20,22,pink);
 g.fillTriangle(x-22,y+25,x+12,y+8,x+20,y+23,dim);
 g.fillTriangle(x-22,y+25,x-5,y+12,x-15,y+32,dim);
 g.drawArc(x-9,y+16,13,12,190,310,pink,dim);
 for(int e=-9;e<=9;e+=18){if(blink)line(e-3,32,e+3,32,bg);else{g.fillEllipse(x+e,y+32,2,4,bg);line(e-3,28,e+2,27,bg);}}
 line(0,34,-2,39,dim);line(-2,39,2,39,dim);
 g.drawArc(x,y+41,8,7,0,180,bg,pink);g.fillCircle(x-15,y+40,2,dim);g.fillCircle(x+15,y+40,2,dim);
 g.fillRect(x-5,y+52,10,10,pink);
 int handY=pose==1?58:pose==2?31:pose==4?48:pose==5?77:pose==7?50:90;
 limb(-16,65,-31,pose==1?58:89);limb(16,65,32,handY);
 g.fillCircle(x-31,y+(pose==1?58:89),5,pink);g.fillCircle(x+32,y+handY,5,pink);
 g.fillRoundRect(x-19,y+59,38,42,8,pink);g.fillRoundRect(x-16,y+62,32,36,6,dim);
 line(-9,61,0,74,pink);line(9,61,0,74,pink);line(0,74,0,98,pink);
 g.fillRect(x-17,y+91,34,5,pink);g.fillRect(x-3,y+90,6,7,bg);
 limb(-9,100,pose==3||pose==6?-20:-10,125);limb(9,100,pose==3||pose==6?20:10,125);
 g.fillRoundRect(x-(pose==3||pose==6?29:19),y+122,19,10,4,pink);g.fillRoundRect(x+(pose==3||pose==6?11:2),y+122,19,10,4,pink);
 // Attribute-specific props and action marks.
 switch(pose){case 1: g.fillRect(x-42,y+47,22,4,pink);g.fillRect(x-44,y+42,5,14,pink);g.fillRect(x-21,y+42,5,14,pink);g.fillRect(x+21,y+47,22,4,pink);g.fillRect(x+20,y+42,5,14,pink);g.fillRect(x+41,y+42,5,14,pink);break;
 case 2:g.fillRoundRect(x+19,y+23,25,12,3,dim);g.drawCircle(x+25,y+29,5,pink);g.drawCircle(x+38,y+29,5,pink);break;
 case 3:case 6:for(int i=0;i<3;i++)g.drawFastHLine(x-48,y+85+i*9,15+i*3,pink);break;
 case 4:g.fillCircle(x+35,y+40,5,pink);g.fillCircle(x+44,y+40,5,pink);g.fillTriangle(x+30,y+42,x+49,y+42,x+39,y+53,pink);break;
 case 5:g.drawRect(x+25,y+65,20,24,pink);g.drawFastVLine(x+35,y+65,24,pink);break;
 case 7:for(int i=0;i<4;i++)g.fillCircle(x+32+(i%2)*8,y+39+(i/2)*8,5,pink);line(36,47,30,58,pink);break;}
}
void drawItem(TFT_eSprite &g,int category,int item){
 int x=75,y=62;
 switch(category){
 case 0: if(item==2){g.fillTriangle(x-35,y+22,x+34,y-25,x+15,y+15,pink);g.fillRect(x-43,y+18,24,9,dim);}else{g.fillRoundRect(x-38,y-18,75,19,3,pink);g.fillTriangle(x-24,y,x-5,y,x-20,y+32,pink);g.drawRect(x-7,y,23,16,pink);if(item==1)g.fillRect(x+36,y-13,10,8,dim);}break;
 case 1:if(item==2){g.fillRoundRect(x-32,y-10,23,45,5,pink);g.fillRoundRect(x+8,y-10,23,45,5,pink);}else{g.fillTriangle(x-20,y-28,x-45,y+5,x-20,y+10,pink);g.fillTriangle(x+20,y-28,x+45,y+5,x+20,y+10,pink);g.fillRoundRect(x-22,y-28,44,65,5,dim);g.drawRect(x-22,y-28,44,65,pink);g.drawFastVLine(x,y-25,60,pink);}break;
 case 2:if(item==0){g.drawRect(x-9,y-25,18,45,pink);g.fillRect(x-13,y-30,26,5,pink);g.drawFastVLine(x,y+20,20,pink);}else{g.fillRoundRect(x-18,y-24,36,58,7,pink);g.fillRect(x-10,y-33,20,10,dim);g.fillRect(x-15,y-4,30,15,dim);}break;
 case 3:g.drawRoundRect(x-28,y-25,56,50,5,pink);g.drawCircle(x-12,y,8,pink);g.drawCircle(x+12,y,8,pink);break;
 case 4:for(int i=0;i<4;i++)g.drawRoundRect(x-30+i*5,y-20+i*5,45,30,3,pink);break;
 case 5:g.drawRoundRect(x-36,y-12,72,24,8,pink);g.drawCircle(x+28,y,10,pink);break;
 case 6:for(int i=0;i<3;i++){g.fillRoundRect(x-27+i*20,y-27,14,55,5,pink);g.fillRect(x-27+i*20,y+17,14,5,dim);}break;
 }
 g.setTextColor(pink,bg);g.setTextSize(1);g.setCursor(30,116);g.print("ITEM PREVIEW");
}
