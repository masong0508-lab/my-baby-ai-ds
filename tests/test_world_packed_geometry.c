#include <assert.h>
#include <stdio.h>

/* Exercise the private ellipsoid emitter and its actual ARM9 recorder. */
#include "../source/world.c"

enum { STRIP_COUNT=3, VERTICES_PER_STRIP=18, ELLIPSE_VERTICES=54 };

typedef struct {
 float x,y,z,rx,ry,rz;
 int red,green,blue,ambient;
} Ellipsoid;

typedef struct {
 v16 x,y,z;
 unsigned color;
} Vertex;

static Vertex expected[ELLIPSE_VERTICES];
static unsigned vertices,begins,ends,conversions,current_color,color_writes;

v16 floattov16(float value){
 conversions++;
 return (v16)(value*4096.0f);
}

void test_gl_begin(int mode){
 assert(mode==GL_QUAD_STRIP&&begins==ends&&begins<STRIP_COUNT);
 assert(vertices==begins*VERTICES_PER_STRIP);
 begins++;
}

void test_gl_color(unsigned color){
 assert(color!=current_color);
 current_color=color;
 color_writes++;
}

void glVertex3v16(v16 x,v16 y,v16 z){
 assert(vertices<ELLIPSE_VERTICES&&begins==ends+1u);
 const Vertex *vertex=&expected[vertices++];
 assert(x==vertex->x&&y==vertex->y&&z==vertex->z);
 assert(current_color==vertex->color);
}

void test_gl_end(void){
 assert(begins==ends+1u&&vertices==begins*VERTICES_PER_STRIP);
 ends++;
}

void test_gl_matrix_barrier(void){assert(0&&"unexpected matrix command");}
void test_gl_flush(void){assert(0&&"unexpected frame submission");}
void glCallList(const uint32_t *words){
 (void)words;
 assert(0&&"unexpected display-list replay");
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
static void check_fifo(const uint32_t *words,unsigned size){
 unsigned cursor=1,index=0,strips=0,color=~0u,writes=0;
 while(cursor<size){
  uint32_t commands=words[cursor++];
  for(unsigned slot=0;slot<4;slot++,commands>>=8){
   switch(commands&0xffu){
   case 0:
    assert(cursor==size&&commands==0u);
    break;
   case FIFO_BEGIN:
    assert(strips<STRIP_COUNT&&index==strips*VERTICES_PER_STRIP);
    assert(cursor<size&&words[cursor++]==GL_QUAD_STRIP);
    strips++;
    break;
   case FIFO_COLOR:
    assert(cursor<size&&words[cursor]!=color);
    color=words[cursor++];
    writes++;
    break;
   case FIFO_VERTEX16: {
    assert(index<strips*VERTICES_PER_STRIP&&cursor+1u<size);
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
 assert(strips==STRIP_COUNT&&index==ELLIPSE_VERTICES&&writes==color_writes);
}

static int check_ellipse(const Ellipsoid *mesh,unsigned fixture,int record){
 for(unsigned i=0;i<ELLIPSE_VERTICES;i++)expected[i]=reference_vertex(mesh,i);
 conversions=vertices=begins=ends=color_writes=0;
 /* The unrecorded draw starts with a preceding mesh's matching color. */
 const unsigned initial_color=record?~0u:expected[0].color;
 current_color=last_vertex_color=initial_color;
 frame_vertices=frame_polygons=0;
 nursery_ambient=mesh->ambient;
 room_fifo_used=1u;
 room_fifo_slot=0u;
 room_fifo_overflow=0;
 room_fifo_recording=record;

 ellipse(mesh->x,mesh->y,mesh->z,mesh->rx,mesh->ry,mesh->rz,
         mesh->red,mesh->green,mesh->blue);

 assert(vertices==ELLIPSE_VERTICES&&begins==STRIP_COUNT&&ends==STRIP_COUNT);
 assert(frame_vertices==ELLIPSE_VERTICES&&frame_polygons==24u);
 assert(last_vertex_color==current_color);
 unsigned expected_writes=0,color=initial_color;
 for(unsigned i=0;i<ELLIPSE_VERTICES;i++){
  if(expected[i].color!=color)expected_writes++;
  color=expected[i].color;
 }
 assert(color_writes==expected_writes);
 assert(!room_fifo_overflow);
 if(record)check_fifo(room_fifo,room_fifo_used);
 else assert(room_fifo_used==1u);

 if(conversions!=22u){
  fprintf(stderr,"Ellipsoid %u (%s): geometry and colors match, "
          "expected 22 conversions, got %u\n",fixture,
          record?"recorded FIFO":"immediate",conversions);
  return 0;
 }
 return 1;
}

int main(void){
 static const Ellipsoid fixtures[]={
  /* Diagonal X coordinates touch fixed-point boundaries where a change
   * in multiplication grouping moves the result by one unit. */
  {-0x1.7e9a8p-7f,-.67291f,-1.48031f,0x1.03f49ap-1f,.1397f,.2731f,3,24,31,-5},
  {0x1.8aee1cp-1f,.4031f,.1765f,0x1.571bd8p-3f,.5859f,.6193f,11,29,1,4},
 };
 int passed=1;
 for(unsigned i=0;i<sizeof(fixtures)/sizeof(fixtures[0]);i++){
  passed&=check_ellipse(&fixtures[i],i+1u,0);
  passed&=check_ellipse(&fixtures[i],i+1u,1);
 }
 if(!passed)return 1;
 puts("PASS: 54 ellipsoid vertices, strip boundaries and colors match in "
      "immediate and packed FIFO output (22 conversions per draw)");
 return 0;
}
