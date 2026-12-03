#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Test the actual rasterizer. Art tables are inputs; the oracle paints
 * source cells one clipped pixel at a time, independent of run/word writes. */
#include "../source/ui.c"

static _Alignas(4) uint16_t actual[W*H+4],reference[W*H+4];
static unsigned cases;
static void initialize(unsigned offset){
 for(unsigned i=0;i<W*H+4u;i++)
  actual[i]=reference[i]=(uint16_t)(i*73u+cases*19u+21u);
 ui_init(actual+offset);
}
static void reference_cell(int x,int y,int scale,uint16_t color,unsigned offset){
 for(int j=0;j<scale;j++)for(int i=0;i<scale;i++)
  if(x+i>=0&&x+i<W&&y+j>=0&&y+j<H)
   reference[offset+(unsigned)(y+j)*W+(unsigned)(x+i)]=color;
}
static void check_pixels(void){
 assert(!memcmp(actual,reference,sizeof(actual)));
 cases++;
}
static void check_glyph(int x,int y,int scale,unsigned value,unsigned offset){
 const uint16_t color=0x9b12u;
 initialize(offset);
 char_at(x,y,(char)value,color,scale);
 unsigned ch=(unsigned char)value;
 if(ch>='a'&&ch<='z')ch-=32;
 if(ch>=32u&&ch<128u)
  for(int j=0;j<7;j++)for(int i=0;i<5;i++)
   if(glyph[ch-32u][j]&(1u<<(4-i)))
    reference_cell(x+i*scale,y+j*scale,scale,color,offset);
 check_pixels();
}
static void check_sprite(int x,int y,int scale,const char *const *rows,
                         int count,unsigned offset){
 initialize(offset);
 sprite(x,y,scale,rows,count);
 for(int j=0;j<count;j++)for(int i=0;rows[j][i];i++){
  unsigned ch=(unsigned char)rows[j][i];
  uint16_t color=ch<128u?art_palette[ch]:0;
  if(color)reference_cell(x+i*scale,y+j*scale,scale,color,offset);
 }
 check_pixels();
}
int main(void){
 static const int coords[][2]={
  {-11,20},{-3,-3},{0,0},{1,1},{16,32},{17,32},
  {246,178},{247,179},{255,191},{240,170},{3,191},{17,-15}
 };
 static const char *const mixed[]={
  "..oowwwp..i","oo.bbb\xff.g","",".jjjjw.p....","www"
 };
 for(unsigned offset=1;offset<=2;offset++){
  for(unsigned i=0;i<sizeof(coords)/sizeof(coords[0]);i++){
   int x=coords[i][0],y=coords[i][1];
   for(unsigned ch=0;ch<256u;ch++)check_glyph(x,y,2,ch,offset);
   for(int scale=1;scale<=3;scale++){
    if(scale!=2){
     check_glyph(x,y,scale,'A',offset);
     check_glyph(x,y,scale,'%',offset);
     check_glyph(x,y,scale,' ',offset);
    }
    check_sprite(x,y,scale,mixed,5,offset);
    check_sprite(x,y,scale,spr_diaper,11,offset);
    check_sprite(x,y,scale,spr_baby,18,offset);
   }
  }
 }
 printf("PASS: %u font/sprite raster fixtures, exact pixels, clipping, guards, both backing alignments\n",cases);
 return 0;
}
