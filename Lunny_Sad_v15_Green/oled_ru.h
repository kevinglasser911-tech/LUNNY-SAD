#pragma once
// Original 5x7 bitmap Cyrillic glyphs, uppercase; 238 bytes plus ASCII built-in GFX font.
static const uint8_t lunnyCyrillic[][7] PROGMEM = {
{14,17,17,31,17,17,17},
{31,16,16,30,17,17,30},
{30,17,17,30,17,17,30},
{31,16,16,16,16,16,16},
{6,10,10,10,18,31,17},
{31,16,16,30,16,16,31},
{21,21,14,4,14,21,21},
{14,17,1,6,1,17,14},
{17,19,21,21,25,17,17},
{10,4,17,19,21,25,17},
{17,18,20,24,20,18,17},
{7,9,9,9,17,17,17},
{17,27,21,21,17,17,17},
{17,17,17,31,17,17,17},
{14,17,17,17,17,17,14},
{31,17,17,17,17,17,17},
{30,17,17,30,16,16,16},
{14,17,16,16,16,17,14},
{31,4,4,4,4,4,4},
{17,17,17,15,1,17,14},
{4,14,21,21,14,4,4},
{17,17,10,4,10,17,17},
{18,18,18,18,18,31,1},
{17,17,17,15,1,1,1},
{21,21,21,21,21,21,31},
{21,21,21,21,21,31,1},
{24,8,8,14,9,9,14},
{17,17,17,29,21,21,29},
{16,16,16,30,17,17,30},
{14,17,1,15,1,17,14},
{18,21,21,29,21,21,18},
{15,17,17,15,5,9,17},
{10,0,31,16,30,16,31},
{12,18,18,12,0,0,0}
};
static void oledRu(int16_t x,int16_t y,uint8_t scale,const char* text){
  while(*text && x+5*scale<=128){
    uint8_t b=(uint8_t)*text++;uint16_t cp=b;
    if((b&0xE0)==0xC0 && *text && (((uint8_t)*text&0xC0)==0x80)){cp=((b&31)<<6)|((uint8_t)*text++&63);}
    else if(b>=128){while(*text&&(((uint8_t)*text&0xC0)==0x80))text++;cp='?';}
    if(cp>=0x430&&cp<=0x44F)cp-=32;if(cp==0x451)cp=0x401;
    int16_t ix=cp>=0x410&&cp<=0x42F?cp-0x410:cp==0x401?32:cp==0xB0?33:-1;
    if(ix>=0){for(uint8_t r=0;r<7;r++){uint8_t bits=pgm_read_byte(&lunnyCyrillic[ix][r]);for(uint8_t c=0;c<5;c++)if(bits&(16>>c))oled.fillRect(x+c*scale,y+r*scale,scale,scale,SSD1306_WHITE);}}
    else oled.drawChar(x,y,cp<128?(uint8_t)cp:'?',SSD1306_WHITE,SSD1306_BLACK,scale);
    x+=6*scale;
  }
}
