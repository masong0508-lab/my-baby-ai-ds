#include <assert.h>
#include <stdio.h>

/* Count palette work at the native boundary without production hooks. */
#include <nds.h>
static unsigned palette_calculations;
static unsigned test_rgb15(unsigned red,unsigned green,unsigned blue){
 palette_calculations++;
 return red|(green<<5)|(blue<<10);
}
#undef RGB15
#define RGB15(r,g,b) test_rgb15((r),(g),(b))

/* Exercise the private mesh emitters and their actual ARM9 recorder. */
#include "../source/world.c"

enum { STRIP_COUNT=3, VERTICES_PER_STRIP=18, ELLIPSE_VERTICES=54 };

typedef struct {
 float x,y,z,rx,ry,rz;
 int red,green,blue,ambient;
} Ellipsoid;

typedef struct {
 float x,y,z,rx,ry;
 int red,green,blue,edge_shift,ambient;
} Oval;

typedef struct {
 v16 x,y,z;
 unsigned color;
} Vertex;

enum { MAX_TEST_VERTICES=412, MAX_TEST_BATCHES=24 };
static Vertex expected[MAX_TEST_VERTICES];
static unsigned allow_replay,replays;
static unsigned expected_count,expected_batches,expected_ends[MAX_TEST_BATCHES];
static int expected_modes[MAX_TEST_BATCHES];
static unsigned vertices,begins,ends,conversions,current_color,color_writes;

v16 floattov16(float value){
 conversions++;
 return (v16)(value*4096.0f);
}

void test_gl_begin(int mode){
 assert(begins==ends&&begins<expected_batches&&mode==expected_modes[begins]);
 assert(vertices==(begins?expected_ends[begins-1u]:0u));
 begins++;
}

void test_gl_color(unsigned color){
 assert(color!=current_color);
 current_color=color;
 color_writes++;
}

void glVertex3v16(v16 x,v16 y,v16 z){
 assert(vertices<expected_count&&begins==ends+1u);
 const Vertex *vertex=&expected[vertices++];
 assert(x==vertex->x&&y==vertex->y&&z==vertex->z);
 assert(current_color==vertex->color);
}

void test_gl_end(void){
 assert(begins==ends+1u&&vertices==expected_ends[begins-1u]);
 ends++;
}

void test_gl_matrix_barrier(void){assert(0&&"unexpected matrix command");}
void test_gl_flush(void){assert(0&&"unexpected frame submission");}
void glCallList(const uint32_t *words){
 assert(allow_replay);
 replays++;
 unsigned cursor=1,size=words[0]+1u;
 assert(size<=1536u);
 while(cursor<size){
  uint32_t commands=words[cursor++];
  for(unsigned slot=0;slot<4;slot++,commands>>=8){
   switch(commands&0xffu){
   case 0: assert(cursor==size&&commands==0u);break;
   case FIFO_BEGIN:
    if(begins>ends)test_gl_end();
    assert(cursor<size);test_gl_begin((int)words[cursor++]);break;
   case FIFO_COLOR:
    assert(cursor<size);test_gl_color(words[cursor++]);break;
   case FIFO_VERTEX16:{
    assert(cursor+1u<size);
    uint32_t xy=words[cursor++],z=words[cursor++];
    glVertex3v16((v16)(uint16_t)xy,(v16)(uint16_t)(xy>>16),(v16)(uint16_t)z);
    break;
   }
   default:assert(0&&"unexpected display-list command");
   }
  }
 }
}

static unsigned expected_channel(int channel,int shift){
 int shaded=channel+shift;
 if(shaded<0)return 0;
 if(shaded>31)return 31;
 return (unsigned)shaded;
}

/* Original per-vertex equations, independent of the renderer's tables,
 * palette, coordinates and conversion hook. */
static Vertex reference_vertex(const Ellipsoid *mesh,unsigned index){
 static const float cosine[]={1,.7071f,0,-.7071f,-1,-.7071f,0,.7071f};
 static const float sine[]={0,.7071f,1,.7071f,0,-.7071f,-1,-.7071f};
 static const float latitude[]={-1,-.54f,.54f,1};
 static const float width[]={0,.842f,.842f,0};
 unsigned band=index/18u;
 unsigned sector=(index%18u/2u)%8u;
 unsigned ring=band+index%2u;
 int shift=(sector<3u?2:sector<5u?-3:0)+(band==2u?1:-1)+mesh->ambient;
 float x=mesh->x+(mesh->rx*width[ring])*cosine[sector];
 float y=mesh->y+mesh->ry*latitude[ring];
 float z=mesh->z+(mesh->rz*width[ring])*sine[sector];
 return (Vertex){
  (v16)(4096.0f*x),(v16)(4096.0f*y),(v16)(4096.0f*z),
  expected_channel(mesh->red,shift)|expected_channel(mesh->green,shift)<<5|
   expected_channel(mesh->blue,shift)<<10
 };
}

/* Decode four commands per word, checking both packed payload words and
 * the color register inherited by each vertex. BEGIN delimits each strip. */
static void check_fifo(const uint32_t *words,unsigned size,unsigned initial_color){
 unsigned cursor=1,index=0,strips=0,color=initial_color,writes=0;
 while(cursor<size){
  uint32_t commands=words[cursor++];
  for(unsigned slot=0;slot<4;slot++,commands>>=8){
   switch(commands&0xffu){
   case 0:
    assert(cursor==size&&commands==0u);
    break;
   case FIFO_BEGIN:
    assert(strips<expected_batches&&index==(strips?expected_ends[strips-1u]:0u));
    assert(cursor<size&&words[cursor++]==(unsigned)expected_modes[strips]);
    strips++;
    break;
   case FIFO_COLOR:
    assert(cursor<size&&words[cursor]!=color);
    color=words[cursor++];
    writes++;
    break;
   case FIFO_VERTEX16: {
    assert(strips&&index<expected_ends[strips-1u]&&cursor+1u<size);
    const Vertex *vertex=&expected[index++];
    uint32_t xy=(uint32_t)(uint16_t)vertex->x|
                ((uint32_t)(uint16_t)vertex->y<<16);
    assert(words[cursor++]==xy);
    assert(words[cursor++]==(uint16_t)vertex->z);
    assert(color==vertex->color);
    break;
   }
   default:
    assert(0&&"unexpected packed geometry command");
   }
  }
 }
 assert(strips==expected_batches&&index==expected_count&&writes==color_writes);
 assert(color==last_vertex_color);
}

static void begin_check(int mode,unsigned batches,unsigned batch_vertices,
                        int ambient,int record,unsigned initial_color){
 assert(batches<=MAX_TEST_BATCHES);
 expected_batches=batches;
 for(unsigned i=0;i<batches;i++){
  expected_modes[i]=mode;expected_ends[i]=(i+1u)*batch_vertices;
 }
 expected_count=batches*batch_vertices;
 conversions=vertices=begins=ends=color_writes=0;
 palette_calculations=0;
 current_color=last_vertex_color=initial_color;
 frame_vertices=frame_polygons=0;
 nursery_ambient=ambient;
 room_fifo_used=1u;
 room_fifo_slot=0u;
 room_fifo_overflow=0;
 room_fifo_recording=record;
}

static void finish_check(unsigned polygons,int record,unsigned initial_color){
 assert(vertices==expected_count&&begins==expected_batches&&ends==expected_batches);
 assert(frame_vertices==expected_count&&frame_polygons==polygons);
 assert(last_vertex_color==current_color);
 unsigned expected_writes=0,color=initial_color;
 for(unsigned i=0;i<expected_count;i++){
  if(expected[i].color!=color)expected_writes++;
  color=expected[i].color;
 }
 assert(color_writes==expected_writes);
 assert(!room_fifo_overflow);
 if(record)check_fifo(room_fifo,room_fifo_used,initial_color);
 else assert(room_fifo_used==1u);
}

static int check_ellipse(const Ellipsoid *mesh,unsigned fixture,int record){
 for(unsigned i=0;i<ELLIPSE_VERTICES;i++)expected[i]=reference_vertex(mesh,i);
 /* Keep the original matching-color and unknown-color coverage. */
 const unsigned initial_color=record?~0u:expected[0].color;
 begin_check(GL_QUAD_STRIP,STRIP_COUNT,VERTICES_PER_STRIP,
             mesh->ambient,record,initial_color);
 ellipse(mesh->x,mesh->y,mesh->z,mesh->rx,mesh->ry,mesh->rz,
         mesh->red,mesh->green,mesh->blue);
 finish_check(24u,record,initial_color);

 if(conversions!=22u){
  fprintf(stderr,"Ellipsoid %u (%s): geometry and colors match, "
          "expected 22 conversions, got %u\n",fixture,
          record?"recorded FIFO":"immediate",conversions);
  return 0;
 }
 return 1;
}

/* Original triangle equations, independent of cached coordinates/palette. */
static Vertex reference_oval(const Oval *mesh,unsigned index){
 static const float cosine[]={1,.7071f,0,-.7071f,-1,-.7071f,0,.7071f};
 static const float sine[]={0,.7071f,1,.7071f,0,-.7071f,-1,-.7071f};
 unsigned part=index%3u,sector=(index/3u+(part==2u))%8u;
 float x=part?mesh->x+mesh->rx*cosine[sector]:mesh->x;
 float y=part?mesh->y+mesh->ry*sine[sector]:mesh->y;
 float z=part?mesh->z-.008f:mesh->z;
 int shift=mesh->ambient+(part?mesh->edge_shift:0);
 return (Vertex){
  (v16)(4096.0f*x),(v16)(4096.0f*y),(v16)(4096.0f*z),
  expected_channel(mesh->red,shift)|expected_channel(mesh->green,shift)<<5|
   expected_channel(mesh->blue,shift)<<10
 };
}

static int check_oval(const Oval *mesh,unsigned fixture,int record,int matching){
 for(unsigned i=0;i<24u;i++)expected[i]=reference_oval(mesh,i);
 const unsigned initial_color=matching?expected[0].color:~0u;
 begin_check(GL_TRIANGLES,1u,24u,mesh->ambient,record,initial_color);
 face_oval(mesh->x,mesh->y,mesh->z,mesh->rx,mesh->ry,
           mesh->red,mesh->green,mesh->blue,mesh->edge_shift);
 finish_check(8u,record,initial_color);
 if(conversions!=20u||palette_calculations!=2u){
  fprintf(stderr,"Oval %u (%s, %s color): geometry and colors match, "
          "expected 20 conversions/2 palette calculations, got %u/%u\n",
          fixture,record?"recorded FIFO":"immediate",
          matching?"matching":"unknown",conversions,palette_calculations);
  return 0;
 }
 return 1;
}

/* Original five-band equations, before shared radius/height conversion. */
static Vertex reference_head(const Ellipsoid *mesh,unsigned index){
 static const float cosine[]={1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f,0,.5f,.866f};
 static const float sine[]={0,.5f,.866f,1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f};
 static const float latitude[]={-1,-.72f,-.28f,.28f,.72f,1};
 static const float width[]={0,.66f,.96f,.96f,.66f,0};
 static const int lighting[]={0,1,2,3,4,5,2,-1,-3,-4,-3,-1};
 unsigned band=index/26u,upper=index%2u;
 unsigned ring=band+upper,sector=(index%26u/2u)%12u;
 int shift=lighting[sector]+mesh->ambient+
   (upper?(band>=2u?2:-2):(band>=3u?2:band==0u?-3:0));
 float x=mesh->x+(mesh->rx*width[ring])*cosine[sector];
 float y=mesh->y+mesh->ry*latitude[ring];
 float z=mesh->z+(mesh->rz*width[ring])*sine[sector];
 return (Vertex){
  (v16)(4096.0f*x),(v16)(4096.0f*y),(v16)(4096.0f*z),
  expected_channel(mesh->red,shift)|expected_channel(mesh->green,shift)<<5|
   expected_channel(mesh->blue,shift)<<10
 };
}

static int check_head(const Ellipsoid *mesh,unsigned fixture,int record,int matching){
 for(unsigned i=0;i<130u;i++)expected[i]=reference_head(mesh,i);
 const unsigned initial_color=matching?expected[0].color:~0u;
 begin_check(GL_QUAD_STRIP,5u,26u,mesh->ambient,record,initial_color);
 soft_head(mesh->x,mesh->y,mesh->z,mesh->rx,mesh->ry,mesh->rz,
           mesh->red,mesh->green,mesh->blue);
 finish_check(60u,record,initial_color);
 if(conversions!=56u){
  fprintf(stderr,"Rounded mesh %u (%s, %s color): geometry and colors match, "
          "expected 56 conversions, got %u\n",fixture,
          record?"recorded FIFO":"immediate",matching?"matching":"unknown",conversions);
  return 0;
 }
 return 1;
}

/* Independent crown and relief oracles retain the original expressions,
 * triangle winding, per-sector shading and primitive boundaries. */
static const float crown_cosine[]={1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f,0,.5f,.866f};
static const float crown_sine[]={0,.5f,.866f,1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f};

static Vertex crown_reference(const Ellipsoid *mesh,unsigned index){
 static const float radii[]={1,.86f,.55f,0};
 unsigned band=index/26u,upper=index%2u,sector=(index%26u/2u)%12u;
 unsigned ring=band+upper;
 float zdir=crown_sine[sector];
 float x=mesh->x+(mesh->rx*radii[ring])*crown_cosine[sector];
 float z=mesh->z+(mesh->rz*radii[ring])*zdir;
 float y=ring==0u?mesh->y+mesh->ry*(.40f+(zdir>0?.14f*zdir:.03f*zdir)):
         ring==1u?mesh->y+mesh->ry*.64f:ring==2u?mesh->y+mesh->ry*.86f:mesh->y+mesh->ry;
 int shift=mesh->ambient+(band==2u?(sector>=5u?1:4):(sector>=5u?-1:2));
 return (Vertex){
  (v16)(4096.f*x),(v16)(4096.f*y),(v16)(4096.f*z),
  expected_channel(mesh->red,shift)|expected_channel(mesh->green,shift)<<5|
   expected_channel(mesh->blue,shift)<<10
 };
}

static Vertex relief_reference(const Ellipsoid *mesh,unsigned index){
 static const int shifts[]={-2,0,2,3,3,2,0,-2,-3,-4,-4,-3};
 unsigned part=index%3u,sector=(index/3u+(part==2u))%12u;
 float x=part?mesh->x+mesh->rx*crown_cosine[sector]:mesh->x;
 float y=part?mesh->y+mesh->ry*crown_sine[sector]:mesh->y;
 float z=part?mesh->z:mesh->z+mesh->rz;
 int shift=mesh->ambient+(part?shifts[sector]:3);
 return (Vertex){
  (v16)(4096.f*x),(v16)(4096.f*y),(v16)(4096.f*z),
  expected_channel(mesh->red,shift)|expected_channel(mesh->green,shift)<<5|
   expected_channel(mesh->blue,shift)<<10
 };
}

static int check_crown_relief(const Ellipsoid *mesh,int record,int matching){
 int passed=1;
 for(unsigned i=0;i<78u;i++)expected[i]=crown_reference(mesh,i);
 unsigned initial_color=matching?expected[0].color:~0u;
 begin_check(GL_QUAD_STRIP,3u,26u,mesh->ambient,record,initial_color);
 hair_cap(mesh->x,mesh->y,mesh->z,mesh->rx,mesh->ry,mesh->rz,
          mesh->red,mesh->green,mesh->blue);
 finish_check(36u,record,initial_color);
 if(conversions!=89u||palette_calculations!=4u){
  fprintf(stderr,"Crown: expected 89/4 conversions/palette calculations, got %u/%u\n",
          conversions,palette_calculations);
  passed=0;
 }
 for(unsigned i=0;i<36u;i++)expected[i]=relief_reference(mesh,i);
 initial_color=matching?expected[0].color:~0u;
 begin_check(GL_TRIANGLES,1u,36u,mesh->ambient,record,initial_color);
 decor_relief(mesh->x,mesh->y,mesh->z,mesh->rx,mesh->ry,mesh->rz,
              mesh->red,mesh->green,mesh->blue);
 finish_check(12u,record,initial_color);
 if(conversions!=28u||palette_calculations!=6u){
  fprintf(stderr,"Relief: expected 28/6 conversions/palette calculations, got %u/%u\n",
          conversions,palette_calculations);
  passed=0;
 }
 return passed;
}

/* Independent original per-vertex equations and mixed primitive boundaries
 * guard the live articulated hands and room props/contact shadows. */
static Vertex make_reference(float x,float y,float z,int r,int g,int b,int shift){
 return (Vertex){
  (v16)(4096.f*x),(v16)(4096.f*y),(v16)(4096.f*z),
  expected_channel(r,shift)|expected_channel(g,shift)<<5|
   expected_channel(b,shift)<<10
 };
}
static Vertex hand_reference(const Ellipsoid *m,unsigned index){
 static const float cosine[]={1,.7071f,0,-.7071f,-1,-.7071f,0,.7071f};
 static const float sine[]={0,.7071f,1,.7071f,0,-.7071f,-1,-.7071f};
 static const float latitude[]={-1,-.54f,.54f,1};
 unsigned cap=index/24u,part=index%3u,ring,sector;
 int pole,shift;
 if(index<48u){
  sector=(index%24u/3u+(part==2u))%8u;
  pole=part==1u;
  ring=pole?(cap?3u:0u):(cap?2u:1u);
  shift=pole?(cap?1:-2):(sector<3u?2:sector<5u?-3:0)+(cap?1:-1);
 }else{
  sector=((index-48u)/2u)%8u;
  ring=1u+index%2u;pole=0;
  shift=(sector<3u?2:sector<5u?-3:0)-1;
 }
 return make_reference(pole?m->x:m->x+(.13f*.842f)*cosine[sector],
                       m->y+.125f*latitude[ring],
                       pole?m->z:m->z+(.13f*.842f)*sine[sector],
                       31,24,20,shift+m->ambient);
}
static Vertex block_reference(const Ellipsoid *m,unsigned index){
 static const unsigned corners[]={4,5,7,6,1,0,2,3,0,4,6,2,5,1,3,7,6,7,3,2,0,1,5,4};
 static const int shifts[]={2,-3,-2,-6,4,-8};
 unsigned c=corners[index];
 return make_reference(c&1u?m->x+m->rx*.5f:m->x-m->rx*.5f,
                       c&2u?m->y+m->ry*.5f:m->y-m->ry*.5f,
                       c&4u?m->z+m->rz*.5f:m->z-m->rz*.5f,
                       m->red,m->green,m->blue,shifts[index/4u]+m->ambient);
}
static Vertex contact_reference(const Ellipsoid *m,unsigned index){
 const float xx[]={m->x-m->rx*.7071f,m->x+m->rx*.7071f,m->x-m->rx,m->x+m->rx};
 const float zz[]={m->z-m->rz,m->z+m->rz,m->z-m->rz*.7071f,m->z+m->rz*.7071f};
 static const unsigned xs[]={0,1,1,0,2,0,0,2,1,3,3,1};
 static const unsigned zs[]={0,0,1,1,2,0,1,3,0,2,3,1};
 return make_reference(xx[xs[index]],m->y,zz[zs[index]],
                       m->red,m->green,m->blue,m->ambient);
}
static int check_hand_props(const Ellipsoid *m,int record,int matching){
 int passed=1;
 unsigned initial;
 for(unsigned i=0;i<66u;i++)expected[i]=hand_reference(m,i);
 initial=matching?expected[0].color:~0u;
 begin_check(GL_TRIANGLES,3u,22u,m->ambient,record,initial);
 expected_ends[0]=24u;expected_ends[1]=48u;expected_ends[2]=66u;
 expected_modes[2]=GL_QUAD_STRIP;
 baby_hand(m->x,m->y,m->z);
 finish_check(24u,record,initial);
 if(conversions!=22u||palette_calculations!=5u){
  fprintf(stderr,"Hand: expected 22/5 conversions/palette, got %u/%u\n",
          conversions,palette_calculations);passed=0;
 }
 for(unsigned i=0;i<24u;i++)expected[i]=block_reference(m,i);
 initial=matching?expected[0].color:~0u;
 begin_check(GL_QUADS,1u,24u,m->ambient,record,initial);
 block(m->x,m->y,m->z,m->rx,m->ry,m->rz,m->red,m->green,m->blue);
 finish_check(6u,record,initial);
 if(conversions!=6u||palette_calculations!=6u){
  fprintf(stderr,"Box: expected 6/6 conversions/palette, got %u/%u\n",
          conversions,palette_calculations);passed=0;
 }
 for(unsigned i=0;i<12u;i++)expected[i]=contact_reference(m,i);
 initial=matching?expected[0].color:~0u;
 begin_check(GL_QUADS,1u,12u,m->ambient,record,initial);
 floor_contact(m->x,m->y,m->z,m->rx,m->rz,m->red,m->green,m->blue);
 finish_check(3u,record,initial);
 if(conversions!=9u||palette_calculations!=1u){
  fprintf(stderr,"Contact: expected 9/1 conversions/palette, got %u/%u\n",
          conversions,palette_calculations);passed=0;
 }
 return passed;
}
/* Independent room-tail fixtures: 28 quads then three 18-vertex strips.
 * Cold capture, warm replay and ambient changes must match exactly. */
static void check_room_tail_cache(void){
 static const int ambient_values[]={-6,0,2,0};
 room_tail_meta.valid=0;
 allow_replay=1;
 for(unsigned a=0;a<sizeof(ambient_values)/sizeof(ambient_values[0]);a++){
  int ambient=ambient_values[a];
  unsigned index=0;
  for(unsigned i=0;i<10u;i++){
   float x=i<6u?-.27f+(int)i*.42f:2.16f+(int)(i-6u)*.26f;
   float y=i<6u?2.34f+(i&1u)*.08f:1.28f;
   float z=i<6u?-3.015f:-2.774f;
   float sx=i<6u?.11f:.09f,sy=i<6u?.11f:.13f;
   for(unsigned j=0;j<4u;j++)
    expected[index++]=make_reference(x+((j==1u||j==2u)?sx*.5f:-sx*.5f),
                     y+(j>=2u?sy*.5f:-sy*.5f),z,27,i<6u?25:26,
                     i<6u?19:22,ambient);
  }
  Ellipsoid props[]={
   {2.56f,-1.04f,1.54f,.39f,.36f,.40f,25,20,20,ambient},
   {2.56f,-.70f,1.54f,.30f,.32f,.31f,19,24,26,ambient},
   {-2.34f,-1.05f,1.68f,.46f,.36f,.39f,24,21,16,ambient},
   {-2.68f,-1.00f,1.03f,.22f,.22f,.20f,20,26,21,ambient}
  };
  for(unsigned i=0;i<3u;i++)for(unsigned j=0;j<24u;j++)
   expected[index++]=block_reference(&props[i],j);
  for(unsigned j=0;j<54u;j++)expected[index++]=reference_vertex(&props[3],j);
  assert(index==166u);
  for(unsigned warm=0;warm<2u;warm++){
   begin_check(GL_QUADS,4u,0u,ambient,0,~0u);
   expected_count=166u;
   expected_ends[0]=112u;
   for(unsigned j=1;j<4u;j++){
    expected_modes[j]=GL_QUAD_STRIP;expected_ends[j]=112u+j*18u;
   }
   room_quad_batch=1u;replays=0;
   room_tail_draw();
   assert(vertices==166u&&begins==4u&&ends==4u);
   assert(frame_vertices==166u&&frame_polygons==52u);
   assert(room_quad_batch==1u&&last_vertex_color==current_color);
   assert(room_tail_meta.valid&&room_tail_fifo[0]<512u&&!room_fifo_overflow);
   if(warm)assert(replays==1u&&conversions==0u&&palette_calculations==0u);
   else assert(replays==0u&&conversions>0u);
   check_fifo(room_tail_fifo,room_tail_fifo[0]+1u,~0u);
  }
 }
 room_quad_batch=0u;allow_replay=0;
 puts("PASS: room tail 166 vertices / 52 polygons, cold and warm palette fixtures");
}
/* Reuse the independently checked ellipsoid and hand equations. A
 * warm limb must replay exactly its cold vertex and color stream even
 * when another limb was drawn in between or the lighting changes. */
static void check_limb_caches(void){
 static const int ambient_values[]={0,-6,2,0};
 Ellipsoid shapes[LIMB_COUNT]={
  {0,0,0,.14f,.18f,.15f,28,17,5,0},
  {0,0,0,.205f,.22f,.195f,17,25,26,0},
  {0,0,0,.14f,.18f,.14f,31,23,19,0},
  {-.18f,-.25f,.305f,0,0,0,31,24,20,0},
  {.18f,-.25f,.305f,0,0,0,31,24,20,0}
 };
 allow_replay=1;
 for(unsigned id=0;id<LIMB_COUNT;id++)limb_meta[id].valid=0;
 for(unsigned a=0;a<sizeof(ambient_values)/sizeof(ambient_values[0]);a++){
  for(unsigned warm=0;warm<2u;warm++){
   for(unsigned id=0;id<LIMB_COUNT;id++){
    unsigned hand=id>=LIMB_HAND_LEFT;
    unsigned count=hand?66u:54u;
    shapes[id].ambient=ambient_values[a];
    for(unsigned j=0;j<count;j++)
     expected[j]=hand?hand_reference(&shapes[id],j):reference_vertex(&shapes[id],j);
    begin_check(hand?GL_TRIANGLES:GL_QUAD_STRIP,3u,hand?22u:18u,
                ambient_values[a],0,~0u);
    if(hand){
     expected_ends[0]=24u;expected_ends[1]=48u;expected_ends[2]=66u;
     expected_modes[2]=GL_QUAD_STRIP;
    }
    room_quad_batch=0u;replays=0;
    limb_mesh(id);
    assert(vertices==count&&begins==3u&&ends==3u);
    assert(frame_vertices==count&&frame_polygons==24u);
    assert(last_vertex_color==current_color);
    assert(limb_meta[id].valid&&limb_meta[id].ambient==ambient_values[a]);
    assert(limb_fifo[id][0]<256u&&!room_fifo_overflow&&!room_fifo_recording);
    if(warm)assert(replays==1u&&conversions==0u&&palette_calculations==0u);
    else assert(replays==0u&&conversions==22u&&palette_calculations==5u);
    check_fifo(limb_fifo[id],limb_fifo[id][0]+1u,~0u);
   }
  }
 }
 allow_replay=0;
 puts("PASS: five fixed limb meshes, cold/warm interleaved streams and ambient invalidation");
}
/* Build a reference for the two complete matrix-free model groups using
 * the original per-mesh equations, including the original quad winding.
 * Record exact BEGIN boundaries as well as effective colors and vertices. */
static void group_batch(int mode,unsigned count){
 assert(expected_batches<MAX_TEST_BATCHES);
 assert(expected_count+count<=MAX_TEST_VERTICES);
 expected_modes[expected_batches]=mode;
 expected_count+=count;
 expected_ends[expected_batches++]=expected_count;
}
static void group_ellipsoid(const Ellipsoid *m,int rounded){
 unsigned index=expected_count;
 unsigned n=rounded?130u:54u;
 for(unsigned j=0;j<(rounded?5u:3u);j++)
  group_batch(GL_QUAD_STRIP,rounded?26u:18u);
 for(unsigned j=0;j<n;j++)
  expected[index+j]=rounded?reference_head(m,j):reference_vertex(m,j);
}
static void group_oval(const Oval *m){
 unsigned index=expected_count;
 group_batch(GL_TRIANGLES,24u);
 for(unsigned j=0;j<24u;j++)expected[index+j]=reference_oval(m,j);
}
static void group_mark(float x,float y,float z,float sx,float sy,
                       int red,int green,int blue,int ambient){
 unsigned index=expected_count;
 group_batch(GL_QUADS,4u);
 for(unsigned j=0;j<4u;j++)
  expected[index+j]=make_reference(x+((j==1u||j==2u)?sx*.5f:-sx*.5f),
        y+(j>=2u?sy*.5f:-sy*.5f),z,red,green,blue,ambient);
}
static void group_fringe(float x,float y,float z,float sx,float sy,float skew,int ambient){
 unsigned index=expected_count;
 group_batch(GL_QUADS,4u);
 expected[index]=make_reference(x-sx*.5f,y+sy*.5f,z-.016f,17,11,8,ambient+1);
 expected[index+1u]=make_reference(x+sx*.5f,y+sy*.5f,z-.016f,17,11,8,ambient+1);
 expected[index+2u]=make_reference(x+sx*.43f+skew,y-sy*.5f,z+.009f,15,10,8,ambient-1);
 expected[index+3u]=make_reference(x-sx*.43f+skew,y-sy*.5f,z+.009f,15,10,8,ambient-1);
}
static void build_group_reference(int head,int ambient){
 expected_count=expected_batches=0;
 if(!head){
  Ellipsoid shapes[]={
   {0,-.75f,-.07f,.46f,.31f,.34f,17,25,26,ambient},
   {-.32f,-.93f,.14f,.245f,.22f,.27f,16,24,26,ambient},
   {.32f,-.93f,.14f,.245f,.22f,.27f,16,24,26,ambient},
   {-.365f,-1.08f,.36f,.235f,.13f,.24f,29,27,22,ambient},
   {.365f,-1.08f,.36f,.235f,.13f,.24f,29,27,22,ambient}
  };
  for(unsigned j=0;j<5u;j++)group_ellipsoid(&shapes[j],0);
  group_mark(-.365f,-1.105f,.599f,.25f,.035f,23,24,21,ambient);
  group_mark(.365f,-1.105f,.599f,.25f,.035f,23,24,21,ambient);
 }else{
  const Ellipsoid skull={0,.54f,.045f,.61f,.615f,.45f,30,22,19,ambient};
  const Ellipsoid ears[]={
   {-.575f,.49f,.065f,.105f,.145f,.09f,31,23,19,ambient},
   {.575f,.49f,.065f,.105f,.145f,.09f,31,23,19,ambient}
  };
  const Oval inset[]={
   {-.590f,.495f,.155f,.043f,.080f,26,16,14,2,ambient},
   {.590f,.495f,.155f,.043f,.080f,26,16,14,2,ambient}
  };
  const Ellipsoid crown={0,.54f,.035f,.625f,.63f,.465f,16,11,8,ambient};
  const Ellipsoid clip={-.39f,1.018f,.365f,.075f,.069f,.029f,29,14,20,ambient};
  group_ellipsoid(&skull,1);
  for(unsigned j=0;j<2u;j++)group_ellipsoid(&ears[j],0);
  for(unsigned j=0;j<2u;j++)group_oval(&inset[j]);
  unsigned index=expected_count;
  for(unsigned j=0;j<3u;j++)group_batch(GL_QUAD_STRIP,26u);
  for(unsigned j=0;j<78u;j++)expected[index+j]=crown_reference(&crown,j);
  group_fringe(-.19f,.948f,.44f,.29f,.105f,.045f,ambient);
  group_fringe(.16f,.959f,.438f,.28f,.095f,-.04f,ambient);
  group_fringe(-.015f,1.008f,.436f,.16f,.077f,-.025f,ambient);
  index=expected_count;group_batch(GL_TRIANGLES,36u);
  for(unsigned j=0;j<36u;j++)expected[index+j]=relief_reference(&clip,j);
 }
 assert(expected_count==(head?412u:278u));
 assert(expected_batches==(head?20u:17u));
}
static void check_body_caches(void){
 static const int lights[]={0,-6,2,0};
 baby_lower_meta.valid=baby_head_meta.valid=0;
 allow_replay=1;
 for(unsigned a=0;a<sizeof(lights)/sizeof(lights[0]);a++){
  for(unsigned warm=0;warm<2u;warm++)for(int head=0;head<2;head++){
   LocalMeshFifo *meta=head?&baby_head_meta:&baby_lower_meta;
   const uint32_t *fifo=head?baby_head_fifo:baby_lower_fifo;
   unsigned capacity=head?1536u:1024u;
   begin_check(GL_QUADS,0u,0u,lights[a],0,~0u);
   build_group_reference(head,lights[a]);
   room_quad_batch=0u;replays=0;
   if(head)baby_head_mesh();else baby_lower_mesh();
   assert(vertices==expected_count&&begins==expected_batches&&ends==expected_batches);
   assert(frame_vertices==expected_count&&frame_polygons==(head?175u:122u));
   assert(last_vertex_color==current_color);
   assert(meta->valid&&meta->ambient==lights[a]);
   assert(fifo[0]<capacity&&!room_fifo_overflow&&!room_fifo_recording);
   if(warm)assert(replays==1u&&conversions==0u&&palette_calculations==0u);
   else assert(replays==0u&&conversions>0u&&palette_calculations>0u);
   check_fifo(fifo,fifo[0]+1u,~0u);
  }
 }
 allow_replay=0;
 puts("PASS: body/head 690 vertices / 297 polygons; exact cold and warm streams");
}
int main(void){
 static const Ellipsoid fixtures[]={
  /* Diagonal X coordinates touch fixed-point boundaries where a change
   * in multiplication grouping moves the result by one unit. */
  {-0x1.7e9a8p-7f,-.67291f,-1.48031f,0x1.03f49ap-1f,.1397f,.2731f,3,24,31,-5},
  {0x1.8aee1cp-1f,.4031f,.1765f,0x1.571bd8p-3f,.5859f,.6193f,11,29,1,4},
 };
 static const Oval ovals[]={
  /* Pocket, partly closed eye, negative fractional coordinates and a
   * saturated palette with no color transitions. All retain their depth. */
  {0,-.39f,.316f,.235f,.225f,30,29,24,-2,0},
  {-.205f,.5642f,.480f,.106f,.0228515625f,31,30,27,-1,-4},
  {-.381194f,.177101f,-.249999f,.073311f,.004981f,1,17,31,3,5},
  {.21517f,-.2837f,-.7169f,.0009f,.0013f,31,31,31,2,7}
 };
 static const Ellipsoid heads[]={
  {0,.54f,.045f,.61f,.615f,.45f,30,22,19,0},
  /* Regrouping (radius*.66f)*.866f changes this X from 1063 to 1062. */
  {-0x1.9c0f7p-4f,-.21837f,-.72519f,0x1.42986p-1f,.41273f,.3197f,21,13,5,2},
  {-.013317f,-.67291f,-1.48031f,.507791f,.1397f,.2731f,3,24,31,-5},
  {.7719f,.4031f,.1765f,.167533f,.5859f,.6193f,11,29,1,4},
  {-.25f,.125f,-.0625f,.01f,.02f,.03f,0,0,0,-16}
 };
 int passed=1;
 for(unsigned i=0;i<sizeof(fixtures)/sizeof(fixtures[0]);i++){
  passed&=check_ellipse(&fixtures[i],i+1u,0);
  passed&=check_ellipse(&fixtures[i],i+1u,1);
 }
 for(int record=0;record<=1;record++)for(int matching=0;matching<=1;matching++){
  for(unsigned i=0;i<sizeof(ovals)/sizeof(ovals[0]);i++)
   passed&=check_oval(&ovals[i],i+1u,record,matching);
  for(unsigned i=0;i<sizeof(heads)/sizeof(heads[0]);i++)
   passed&=check_head(&heads[i],i+1u,record,matching);
  for(unsigned i=0;i<sizeof(heads)/sizeof(heads[0]);i++)
   passed&=check_crown_relief(&heads[i],record,matching);
  for(unsigned i=0;i<sizeof(heads)/sizeof(heads[0]);i++)
   passed&=check_hand_props(&heads[i],record,matching);
 }
 check_room_tail_cache();
 check_limb_caches();
 check_body_caches();
 if(!passed)return 1;
 puts("PASS: exact vertices, boundaries and inherited colors in immediate/FIFO "
      "output: ellipsoid 54/22, oval 24/20, rounded mesh 130/56 "
      "(vertices/conversions); two oval palette calculations; crown 78/89, relief 36/28");
 return 0;
}
