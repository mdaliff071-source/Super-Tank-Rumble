#include <jni.h>
#include <GLES2/gl2.h>
#include <android/log.h>
#include <cstdio>
#include <cmath>
#include <ctime>
#include <vector>
#include <string>
#include "BuilderCore.h"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,"TankBuilder",__VA_ARGS__)
using namespace builder;

static BuilderCore core;
static uint32_t selectedId=0;
static GLuint program=0;
static GLint colorLoc=-1;
static int viewW=1,viewH=1;
static float panX=0,panY=0,zoom=1;
static const int SUB=48;
static const float CELL=1.0f; // 1 world unit per screen-space build pixel for precise placement
static const int BUILD_W=12, BUILD_H=8;
static const char* VS="attribute vec2 p; uniform vec4 c; varying vec4 v; void main(){gl_Position=vec4(p,0.,1.);v=c;}";
static const char* FS="precision mediump float; varying vec4 v; void main(){gl_FragColor=v;}";

static float nowSeconds(){timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return (float)ts.tv_sec+(float)ts.tv_nsec/1000000000.0f;}
static GLuint shader(GLenum t,const char* src){GLuint s=glCreateShader(t);glShaderSource(s,1,&src,0);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[512];glGetShaderInfoLog(s,512,0,log);LOGE("%s",log);glDeleteShader(s);return 0;}return s;}
static void init(){if(program)return;GLuint v=shader(GL_VERTEX_SHADER,VS),f=shader(GL_FRAGMENT_SHADER,FS);if(!v||!f)return;program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glBindAttribLocation(program,0,"p");glLinkProgram(program);GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);if(!ok){char log[512];glGetProgramInfoLog(program,512,0,log);LOGE("link: %s",log);glDeleteProgram(program);program=0;}glDeleteShader(v);glDeleteShader(f);if(program)colorLoc=glGetUniformLocation(program,"c");}
static void clip(float x,float y,float* ox,float* oy){x=(x-panX)*zoom;y=(y-panY)*zoom;*ox=x/(float)viewW*2.0f-1.0f;*oy=1.0f-y/(float)viewH*2.0f;}
static void screenGrid(float sx,float sy,int* gx,int* gy){*gx=(int)floorf((sx/zoom+panX)/CELL);*gy=(int)floorf((sy/zoom+panY)/CELL);}
static void draw(const std::vector<GLfloat>& v,GLenum mode,float r,float g,float b,float a=1.0f){if(v.empty()||!program)return;glUseProgram(program);glUniform4f(colorLoc,r,g,b,a);glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,v.data());glDrawArrays(mode,0,(GLsizei)v.size()/2);glDisableVertexAttribArray(0);}
static void lineWorld(float x1,float y1,float x2,float y2,float r,float g,float b){float a,c,d,e;clip(x1,y1,&a,&c);clip(x2,y2,&d,&e);draw({a,c,d,e},GL_LINES,r,g,b);}
static void rectWorld(float x,float y,float w,float h,float r,float g,float b){float x0,y0,x1,y1;clip(x,y,&x0,&y0);clip(x+w,y+h,&x1,&y1);draw({x0,y0,x1,y0,x1,y1,x0,y1},GL_TRIANGLE_FAN,r,g,b);}
static void circleWorld(float cx,float cy,float radius,float r,float g,float b,bool filled=false){std::vector<GLfloat> v;const int n=20;if(filled){float px,py;clip(cx,cy,&px,&py);v.push_back(px);v.push_back(py);}for(int i=0;i<=n;++i){float a=6.2831853f*(float)i/(float)n;float x=cx+cosf(a)*radius,y=cy+sinf(a)*radius,px,py;clip(x,y,&px,&py);v.push_back(px);v.push_back(py);}draw(v,filled?GL_TRIANGLE_FAN:GL_LINE_STRIP,r,g,b);}
static void drawPart(const PlacedPart& p,const PartDef& d,float t){
 const float x=p.x*CELL,y=p.y*CELL,w=(p.rotation%2?d.height:d.width)*CELL,h=(p.rotation%2?d.width:d.height)*CELL;
 const std::string& id=p.definitionId; const float cx=x+w*.5f,cy=y+h*.5f;
 const bool selected=p.instanceId==selectedId;
 // Soft contact shadow and layered silhouette; avoid the old generic square tile.
 rectWorld(x+7,y+h-5,w-14,5,.025f,.035f,.05f);
 if(id.find("track")!=std::string::npos){
  float rad=fminf(w,h)*.34f;
  // Continuous rubber/steel belt with tread pads and exposed rollers.
  circleWorld(cx,cy,fminf(w,h)*.43f,.055f,.065f,.078f,true);
  circleWorld(cx,cy,fminf(w,h)*.34f,.31f,.35f,.39f,true);
  circleWorld(cx,cy,fminf(w,h)*.27f,.10f,.13f,.16f,true);
  int pads= id.find("wide")!=std::string::npos?14:11;
  for(int i=0;i<pads;i++){float a=6.2831853f*i/pads+t*.12f;float px=cx+cosf(a)*rad,py=cy+sinf(a)*rad;circleWorld(px,py,3.0f,.62f,.67f,.71f,true);}
  for(int i=0;i<3;i++){float px=x+w*(.25f+i*.25f);circleWorld(px,cy,fminf(w,h)*.16f,.12f,.15f,.18f,true);circleWorld(px,cy,fminf(w,h)*.095f,.66f,.70f,.73f,false);}
 } else if(id.find("wheel")!=std::string::npos||id.find("sprocket")!=std::string::npos||id.find("stabilizer")!=std::string::npos){
  float r=fminf(w,h)*.43f;
  circleWorld(cx,cy,r,.035f,.045f,.055f,true);circleWorld(cx,cy,r*.84f,.24f,.28f,.32f,true);
  circleWorld(cx,cy,r*.66f,.09f,.12f,.15f,true);circleWorld(cx,cy,r*.54f,.48f,.53f,.57f,false);
  for(int i=0;i<8;i++){float a=t*1.25f+i*.785398f;float ox=cx+cosf(a)*r*.39f,oy=cy+sinf(a)*r*.39f;circleWorld(ox,oy,2.2f,.82f,.86f,.89f,true);}
  circleWorld(cx,cy,r*.18f,.76f,.80f,.84f,true);circleWorld(cx,cy,r*.09f,.12f,.15f,.18f,true);
 } else if(id.find("spring")!=std::string::npos||id.find("suspension")!=std::string::npos||id.find("shock_absorber")!=std::string::npos){
  float squeeze=1.0f+.10f*sinf(t*3.1f),left=cx-w*.27f,right=cx+w*.27f,top=cy-h*.28f*squeeze,bottom=cy+h*.28f*squeeze;
  rectWorld(cx-w*.32f,top-4,w*.64f,5,.38f,.43f,.48f);rectWorld(cx-w*.32f,bottom,w*.64f,5,.38f,.43f,.48f);
  float px=left,py=top;for(int i=1;i<=12;i++){float nx=left+(right-left)*i/12.0f,ny=(i%2?bottom:top);lineWorld(px,py,nx,ny,.78f,.84f,.89f);lineWorld(px+1,py+1,nx+1,ny+1,.25f,.31f,.37f);px=nx;py=ny;}
  circleWorld(cx,cy,4,.95f,.72f,.25f,true);
 } else if(id.find("engine")!=std::string::npos||id.find("battery")!=std::string::npos||id.find("motor")!=std::string::npos||id.find("generator")!=std::string::npos||id.find("power_core")!=std::string::npos||id.find("fuel_tank")!=std::string::npos){
  rectWorld(x+w*.12f,y+h*.18f,w*.76f,h*.64f,.12f,.17f,.22f);
  rectWorld(x+w*.18f,y+h*.23f,w*.64f,h*.54f,id.find("battery")!=std::string::npos?.18f:.42f,id.find("battery")!=std::string::npos?.48f:.22f,id.find("battery")!=std::string::npos?.58f:.14f);
  for(int i=0;i<4;i++){float fx=x+w*(.25f+i*.16f);lineWorld(fx,y+h*.30f,fx,y+h*.68f,.72f,.78f,.82f);}
  float pulse=.5f+.5f*sinf(t*4.0f);circleWorld(cx,cy,CELL*(.055f+.035f*pulse),1.0f,.52f,.18f,true);
  circleWorld(x+w*.22f,y+h*.28f,2.3f,.88f,.91f,.94f,true);circleWorld(x+w*.78f,y+h*.72f,2.3f,.88f,.91f,.94f,true);
  if(id.find("battery")!=std::string::npos||id=="energy_cell"){
   for(int i=0;i<4;i++)rectWorld(x+w*(.25f+i*.13f),y+h*.42f,w*.075f,h*.18f,.32f,.94f,.68f);
   lineWorld(x+w*.34f,y+h*.18f,x+w*.66f,y+h*.18f,.82f,.90f,.94f);
  } else if(id.find("motor")!=std::string::npos){
   circleWorld(cx,cy,fminf(w,h)*.22f,.08f,.13f,.17f,true);circleWorld(cx,cy,fminf(w,h)*.15f,.70f,.78f,.82f,false);
   for(int i=0;i<6;i++){float a=i*1.0472f;lineWorld(cx,cy,cx+cosf(a)*w*.23f,cy+sinf(a)*h*.23f,.78f,.86f,.90f);}
  } else if(id=="generator"){
   for(int i=0;i<5;i++){float px=x+w*(.24f+i*.13f);circleWorld(px,cy,3.2f,.93f,.70f,.24f,false);}
   lineWorld(x+w*.18f,y+h*.28f,x+w*.82f,y+h*.28f,.78f,.86f,.90f);
  } else if(id=="power_core"){
   circleWorld(cx,cy,fminf(w,h)*.28f,.16f,.48f,.60f,false);
   circleWorld(cx,cy,fminf(w,h)*.16f,.40f,.92f,1.0f,true);
  } else if(id=="fuel_tank"){
   circleWorld(x+w*.20f,cy,h*.22f,.62f,.70f,.74f,true);circleWorld(x+w*.80f,cy,h*.22f,.62f,.70f,.74f,true);
   lineWorld(x+w*.20f,y+h*.30f,x+w*.80f,y+h*.30f,.82f,.88f,.91f);
   lineWorld(x+w*.20f,y+h*.70f,x+w*.80f,y+h*.70f,.82f,.88f,.91f);
  } else {
   for(int i=0;i<3;i++)lineWorld(x+w*(.25f+i*.22f),y+h*.28f,x+w*(.25f+i*.22f),y+h*.72f,.75f,.84f,.89f);
  }
 } else if(id.find("armour")!=std::string::npos||id.find("armor")!=std::string::npos||id.find("hull")!=std::string::npos||id.find("plate")!=std::string::npos||id.find("shield")!=std::string::npos||id.find("dome")!=std::string::npos||id.find("bumper")!=std::string::npos||id.find("corner_guard")!=std::string::npos){
  // Bevelled armour plate with inset panel and rivets.
  std::vector<GLfloat> poly;float pts[8]={x+w*.12f,y+h*.08f,x+w*.88f,y+h*.08f,x+w*.96f,y+h*.22f,x+w*.88f,y+h*.92f};
  for(int i=0;i<4;i++){float px,py;clip(pts[i*2],pts[i*2+1],&px,&py);poly.push_back(px);poly.push_back(py);}
  draw(poly,GL_TRIANGLE_FAN,.34f,.41f,.49f);
  lineWorld(x+w*.18f,y+h*.22f,x+w*.82f,y+h*.22f,.78f,.84f,.89f);
  lineWorld(x+w*.18f,y+h*.78f,x+w*.82f,y+h*.78f,.20f,.25f,.31f);
  for(int i=0;i<4;i++)circleWorld(x+w*(.22f+i*.19f),cy,2.4f,.91f,.75f,.34f,true);
  if(id=="front_armour"){lineWorld(x+w*.50f,y+h*.12f,x+w*.50f,y+h*.88f,.90f,.94f,.96f);lineWorld(x+w*.22f,y+h*.50f,x+w*.50f,y+h*.20f,.72f,.80f,.86f);}
  else if(id=="rear_armour"){for(int i=0;i<4;i++)lineWorld(x+w*.22f,y+h*(.32f+i*.11f),x+w*.78f,y+h*(.32f+i*.11f),.17f,.23f,.29f);}
  else if(id=="side_armour"){lineWorld(x+w*.22f,y+h*.35f,x+w*.78f,y+h*.35f,.88f,.92f,.94f);lineWorld(x+w*.22f,y+h*.65f,x+w*.78f,y+h*.65f,.18f,.24f,.30f);}
  else if(id=="top_armour"){circleWorld(cx,cy,fminf(w,h)*.20f,.16f,.22f,.28f,true);circleWorld(cx,cy,fminf(w,h)*.14f,.70f,.77f,.82f,false);}
  else if(id=="steel_plate"||id=="titanium_plate"){for(int i=0;i<5;i++)lineWorld(x+w*(.16f+i*.14f),y+h*.25f,x+w*(.30f+i*.14f),y+h*.75f,.76f,.83f,.88f);}
  else if(id=="reinforced_shield"){lineWorld(x+w*.25f,y+h*.18f,x+w*.75f,y+h*.18f,.95f,.80f,.32f);lineWorld(x+w*.25f,y+h*.82f,x+w*.75f,y+h*.82f,.95f,.80f,.32f);}
  else if(id=="bumper"){for(int i=0;i<5;i++)circleWorld(x+w*(.20f+i*.15f),y+h*.82f,3.5f,.16f,.22f,.28f,true);}
  else if(id=="corner_guard"){lineWorld(x+w*.18f,y+h*.18f,x+w*.82f,y+h*.82f,.91f,.78f,.35f);lineWorld(x+w*.82f,y+h*.18f,x+w*.18f,y+h*.82f,.91f,.78f,.35f);}
  else if(id=="protective_dome"){circleWorld(cx,cy,fminf(w,h)*.28f,.18f,.60f,.74f,false);circleWorld(cx,cy,fminf(w,h)*.18f,.38f,.82f,.91f,false);}
 } else if(id.find("frame")!=std::string::npos||id.find("modular")!=std::string::npos){
  // Open structural beam: no filled box, only rails, cross braces and fasteners.
  float thick=fmaxf(4.0f,fminf(w,h)*.12f);
  rectWorld(x+3,y+3,w-6,thick,.20f,.31f,.40f);rectWorld(x+3,y+h-thick-3,w-6,thick,.20f,.31f,.40f);
  rectWorld(x+3,y+3,thick,h-6,.30f,.42f,.52f);rectWorld(x+w-thick-3,y+3,thick,h-6,.30f,.42f,.52f);
  lineWorld(x+thick,y+thick,x+w-thick,y+h-thick,.66f,.75f,.82f);
  lineWorld(x+w-thick,y+thick,x+thick,y+h-thick,.66f,.75f,.82f);
  for(int i=0;i<4;i++)circleWorld(x+w*(.18f+i*.21f),cy,2.0f,.94f,.72f,.27f,true);
 } else if(id=="rotating_pivot"){
  circleWorld(cx,cy,CELL*.34f,.07f,.10f,.13f,true);circleWorld(cx,cy,CELL*.28f,.83f,.65f,.19f,true);
  circleWorld(cx,cy,CELL*.21f,.17f,.20f,.23f,true);circleWorld(cx,cy,CELL*.12f,.93f,.78f,.30f,true);
  float a=t*1.35f;lineWorld(cx,cy,cx+cosf(a)*CELL*.36f,cy+sinf(a)*CELL*.36f,1.0f,.84f,.30f);
  circleWorld(cx+cosf(a)*CELL*.36f,cy+sinf(a)*CELL*.36f,4.0f,1.0f,.90f,.45f,true);
  for(int i=0;i<6;i++){float q=i*1.0472f;circleWorld(cx+cosf(q)*CELL*.25f,cy+sinf(q)*CELL*.25f,2.0f,.95f,.85f,.47f,true);}
 } else if(id.find("cooling_fan")!=std::string::npos){
  circleWorld(cx,cy,fminf(w,h)*.39f,.09f,.14f,.19f,true);circleWorld(cx,cy,fminf(w,h)*.32f,.47f,.56f,.63f,false);
  for(int i=0;i<5;i++){float a=t*2.6f+i*1.256637f;lineWorld(cx,cy,cx+cosf(a)*w*.30f,cy+sinf(a)*h*.30f,.72f,.83f,.88f);circleWorld(cx+cosf(a)*w*.25f,cy+sinf(a)*h*.25f,3.0f,.30f,.41f,.49f,true);}
  circleWorld(cx,cy,5,.88f,.91f,.93f,true);
 } else if(id.find("radar")!=std::string::npos||id.find("scanner")!=std::string::npos||id.find("antenna")!=std::string::npos){
  rectWorld(cx-w*.18f,y+h*.62f,w*.36f,h*.18f,.20f,.29f,.37f);lineWorld(cx,y+h*.62f,cx,y+h*.18f,.78f,.84f,.88f);
  float a=t*1.4f;lineWorld(cx, y+h*.20f,cx+cosf(a)*w*.38f,y+h*.20f+sinf(a)*h*.20f,.26f,.91f,.96f);
  circleWorld(cx,y+h*.20f,4.0f,.92f,.78f,.28f,true);
 } else if(id.find("exhaust")!=std::string::npos||id.find("smoke")!=std::string::npos){
  rectWorld(cx-w*.20f,y+h*.30f,w*.40f,h*.48f,.20f,.26f,.31f);rectWorld(cx-w*.12f,y+h*.20f,w*.24f,h*.18f,.48f,.54f,.59f);
  for(int i=0;i<4;i++){float rise=fmodf(t*.32f+i*.24f,1.0f);circleWorld(cx+ sinf(t*1.7f+i)*w*.12f,y+h*.16f-rise*h*.30f,2.5f+rise*3.0f,.48f,.58f,.66f);}
 } else if(id.find("flag")!=std::string::npos){
  lineWorld(cx-w*.22f,y+h*.86f,cx-w*.22f,y+h*.12f,.70f,.77f,.82f);
  rectWorld(cx-w*.20f,y+h*.14f,w*.48f,h*.25f,.84f,.24f,.20f);
  lineWorld(cx-w*.16f,y+h*.20f,cx+w*.22f,y+h*.32f,1.0f,.82f,.30f);
 } else if(id.find("light")!=std::string::npos||id.find("neon")!=std::string::npos){
  float pulse=.65f+.35f*sinf(t*3.8f);circleWorld(cx,cy,fminf(w,h)*.31f,.18f,.52f,.80f,true);circleWorld(cx,cy,fminf(w,h)*.22f,.32f,.78f,1.0f,true);circleWorld(cx,cy,fminf(w,h)*.12f,pulse,pulse,1.0f,true);
 } else if(id=="repair_module"){
  rectWorld(x+w*.10f,y+h*.18f,w*.80f,h*.64f,.12f,.23f,.29f);
  rectWorld(x+w*.18f,y+h*.26f,w*.64f,h*.48f,.18f,.43f,.48f);
  rectWorld(cx-w*.07f,cy-h*.25f,w*.14f,h*.50f,.86f,.94f,.91f);
  rectWorld(cx-w*.25f,cy-h*.07f,w*.50f,h*.14f,.86f,.94f,.91f);
  circleWorld(x+w*.20f,y+h*.25f,2.5f,1.0f,.76f,.28f,true);
  circleWorld(x+w*.80f,y+h*.75f,2.5f,1.0f,.76f,.28f,true);
 } else if(id=="shield_generator"||id=="energy_shield"){
  circleWorld(cx,cy,fminf(w,h)*.43f,.08f,.19f,.28f,true);
  circleWorld(cx,cy,fminf(w,h)*.36f,.18f,.60f,.76f,false);
  circleWorld(cx,cy,fminf(w,h)*.25f,.35f,.82f,.96f,false);
  circleWorld(cx,cy,fminf(w,h)*.12f,.18f,.40f,.54f,true);
  float pulse=.5f+.5f*sinf(t*3.0f);
  circleWorld(cx,cy,fminf(w,h)*(.45f+.025f*pulse),.22f,.75f,.94f,false);
 } else if(id=="speed_booster"||id=="jump_module"){
  rectWorld(x+w*.14f,y+h*.24f,w*.72f,h*.52f,.14f,.20f,.27f);
  rectWorld(x+w*.22f,y+h*.31f,w*.56f,h*.38f,.30f,.43f,.50f);
  for(int i=0;i<3;i++){float yy=y+h*(.38f+i*.12f);lineWorld(x+w*.30f,yy,x+w*.68f,yy,.88f,.94f,.96f);}
  if(id=="jump_module"){lineWorld(cx,y+h*.20f,cx,y+h*.05f,.98f,.78f,.28f);lineWorld(cx,y+h*.05f,cx-w*.10f,y+h*.16f,.98f,.78f,.28f);lineWorld(cx,y+h*.05f,cx+w*.10f,y+h*.16f,.98f,.78f,.28f);}
 } else if(id=="repair_drone"){
  circleWorld(cx,cy,CELL*.19f,.18f,.29f,.37f,true);
  circleWorld(cx,cy,CELL*.10f,.48f,.76f,.82f,true);
  for(int i=0;i<4;i++){float a=t*.65f+i*1.570796f;float px=cx+cosf(a)*w*.30f,py=cy+sinf(a)*h*.30f;lineWorld(cx,cy,px,py,.65f,.76f,.82f);circleWorld(px,py,4.5f,.13f,.22f,.28f,true);circleWorld(px,py,2.6f,.72f,.86f,.92f,true);}
 } else if(id=="magnetic_pickup"){
  circleWorld(cx,cy,fminf(w,h)*.34f,.12f,.22f,.30f,false);
  lineWorld(cx-w*.25f,cy-h*.18f,cx-w*.25f,cy+h*.18f,.82f,.36f,.25f);
  lineWorld(cx+w*.25f,cy-h*.18f,cx+w*.25f,cy+h*.18f,.82f,.36f,.25f);
  lineWorld(cx-w*.25f,cy+h*.18f,cx+w*.25f,cy+h*.18f,.82f,.36f,.25f);
  circleWorld(cx-w*.25f,cy-h*.18f,3,.95f,.72f,.28f,true);circleWorld(cx+w*.25f,cy-h*.18f,3,.95f,.72f,.28f,true);
 } else if(id=="energy_collector"){
  rectWorld(x+w*.12f,y+h*.28f,w*.76f,h*.46f,.10f,.20f,.30f);
  for(int i=0;i<4;i++){float px=x+w*(.22f+i*.18f);lineWorld(px,y+h*.32f,px,y+h*.68f,.32f,.84f,.94f);}
  float pulse=.5f+.5f*sinf(t*3.8f);circleWorld(cx,cy,3+4*pulse,.40f,.94f,1.0f,true);
 } else if(id=="auto_balancer"){
  lineWorld(cx,y+h*.18f,cx,y+h*.80f,.68f,.77f,.82f);
  lineWorld(x+w*.20f,cy,x+w*.80f,cy,.68f,.77f,.82f);
  circleWorld(x+w*.20f,cy,6,.28f,.56f,.70f,true);circleWorld(x+w*.80f,cy,6,.28f,.56f,.70f,true);
  circleWorld(cx,cy,7,.92f,.75f,.28f,true);
 } else if(id=="cooling_system"){
  rectWorld(x+w*.10f,y+h*.18f,w*.80f,h*.64f,.13f,.20f,.25f);
  for(int i=0;i<6;i++){float px=x+w*(.20f+i*.12f);lineWorld(px,y+h*.27f,px,y+h*.73f,.68f,.81f,.86f);}
  circleWorld(x+w*.18f,y+h*.25f,3,.95f,.70f,.26f,true);circleWorld(x+w*.82f,y+h*.75f,3,.95f,.70f,.26f,true);
 } else if(id=="stealth_module"){
  lineWorld(x+w*.12f,cy,x+w*.32f,y+h*.22f,.40f,.58f,.70f);
  lineWorld(x+w*.32f,y+h*.22f,x+w*.68f,y+h*.22f,.40f,.58f,.70f);
  lineWorld(x+w*.68f,y+h*.22f,x+w*.88f,cy,.40f,.58f,.70f);
  lineWorld(x+w*.88f,cy,x+w*.68f,y+h*.78f,.40f,.58f,.70f);
  lineWorld(x+w*.68f,y+h*.78f,x+w*.32f,y+h*.78f,.40f,.58f,.70f);
  lineWorld(x+w*.32f,y+h*.78f,x+w*.12f,cy,.40f,.58f,.70f);
  circleWorld(cx,cy,5,.26f,.76f,.90f,true);
 } else if(id=="spoilers"){
  rectWorld(x+w*.12f,y+h*.56f,w*.76f,h*.14f,.18f,.23f,.29f);
  lineWorld(x+w*.22f,y+h*.56f,x+w*.32f,y+h*.20f,.70f,.78f,.84f);
  lineWorld(x+w*.78f,y+h*.56f,x+w*.68f,y+h*.20f,.70f,.78f,.84f);
  rectWorld(x+w*.22f,y+h*.14f,w*.56f,h*.12f,.34f,.43f,.50f);
 } else if(id=="decorative_spikes"){
  rectWorld(x+w*.12f,y+h*.65f,w*.76f,h*.16f,.22f,.29f,.35f);
  for(int i=0;i<4;i++){float px=x+w*(.20f+i*.19f);lineWorld(px,y+h*.65f,px+w*.08f, y+h*.18f,.78f,.83f,.87f);lineWorld(px+w*.08f,y+h*.18f,px+w*.16f,y+h*.65f,.78f,.83f,.87f);}
 } else if(id=="number_plates"||id=="emblems"){
  circleWorld(cx,cy,fminf(w,h)*.38f,.12f,.18f,.24f,true);
  circleWorld(cx,cy,fminf(w,h)*.29f,.72f,.78f,.82f,false);
  for(int i=0;i<3;i++)rectWorld(cx-w*.18f+i*w*.12f,cy-h*.08f,w*.055f,h*.16f,.12f,.20f,.25f);
  circleWorld(cx,cy,3,.98f,.75f,.24f,true);
 } else if(id=="animated_flames"){
  for(int i=0;i<5;i++){float fx=x+w*(.18f+i*.16f),rise=.12f+.06f*sinf(t*6+i);circleWorld(fx,y+h*(.62f-rise),3.5f,.98f,.36f,.10f,true);circleWorld(fx,y+h*(.62f-rise*.7f),1.8f,1.0f,.78f,.22f,true);}
 } else if(id=="paint_patterns"){
  rectWorld(x+w*.10f,y+h*.18f,w*.80f,h*.64f,.15f,.21f,.28f);
  for(int i=0;i<5;i++){float px=x+w*(.18f+i*.14f);lineWorld(px,y+h*.24f,px+w*.16f,y+h*.76f,(i%2)?.20f:.85f,(i%2)?.75f:.42f,(i%2)?.92f:.20f);}
 } else {
  // Distinct neutral fallback for non-special decorative modules.
  rectWorld(x+w*.12f,y+h*.22f,w*.76f,h*.56f,.16f,.25f,.34f);
  rectWorld(x+w*.18f,y+h*.28f,w*.64f,h*.44f,.33f,.47f,.58f);
  lineWorld(x+w*.22f,y+h*.36f,x+w*.78f,y+h*.36f,.82f,.89f,.93f);
  float pulse=.5f+.5f*sinf(t*2.8f);circleWorld(cx,cy+h*.12f,2.5f,1.0f,.55f+.35f*pulse,.20f,true);
 }
 // Socket ports are always visible and align with the actual part definition.
 for(const auto& s:d.sockets){
  int sw=d.width,sh=d.height;int sx=s.x,sy=s.y;
  for(int k=0;k<(p.rotation%4);k++){int nx=sh-sy,ny=sx;sx=nx;sy=ny;int tmp=sw;sw=sh;sh=tmp;}
  float px=x+sx*CELL,py=y+sy*CELL;
  circleWorld(px,py,6.0f,.025f,.045f,.065f,true);
  circleWorld(px,py,3.4f,.98f,.76f,.18f,true);
  circleWorld(px,py,1.4f,.12f,.18f,.22f,true);
 }
 if(selected){circleWorld(cx,cy,3.2f,.35f,.95f,1.0f,true);}
}


extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceCreated(JNIEnv*,jclass){init();glClearColor(.12f,.40f,.68f,1);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceChanged(JNIEnv*,jclass,jint w,jint h){viewW=w>0?w:1;viewH=h>0?h:1;glViewport(0,0,viewW,viewH);zoom=fmaxf(.65f,fminf(1.35f,fminf((float)viewW/(BUILD_W*48.0f),(float)viewH/(BUILD_H*48.0f))*1.18f));panX=0;panY=0;}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_render(JNIEnv*,jclass){
 glClear(GL_COLOR_BUFFER_BIT);init();if(!program)return;
 // Compact 12 x 8 build area. Its limits are enforced invisibly; no enclosing box is drawn.
 std::vector<GLfloat> grid;
 for(int x=0;x<=BUILD_W*SUB;x+=12){float a,b,c,d;clip(x*CELL,0,&a,&b);clip(x*CELL,BUILD_H*SUB*CELL,&c,&d);grid.insert(grid.end(),{a,b,c,d});}
 for(int y=0;y<=BUILD_H*SUB;y+=12){float a,b,c,d;clip(0,y*CELL,&a,&b);clip(BUILD_W*SUB*CELL,y*CELL,&c,&d);grid.insert(grid.end(),{a,b,c,d});}
 draw(grid,GL_LINES,.22f,.53f,.78f,.52f);
 float t=nowSeconds();
 for(const auto& j:core.joints()){float wx=j.position.x*CELL,wy=j.position.y*CELL;circleWorld(wx,wy,9.0f/zoom,.015f,.035f,.05f,true);circleWorld(wx,wy,6.8f/zoom,1.0f,.72f,.12f,true);circleWorld(wx,wy,3.2f/zoom,.10f,.20f,.25f,true);circleWorld(wx,wy,1.4f/zoom,1.0f,.93f,.58f,true);}
 for(const auto& p:core.parts()){const PartDef* d=core.getDefinition(p.definitionId);if(d)drawPart(p,*d,t);}
}
extern "C" JNIEXPORT jint JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_hitTest(JNIEnv*,jclass,jfloat sx,jfloat sy){
 for(auto it=core.parts().rbegin();it!=core.parts().rend();++it){const PartDef* d=core.getDefinition(it->definitionId);if(!d)continue;int w=it->rotation%2?d->height:d->width,h=it->rotation%2?d->width:d->height;float x=(it->x*CELL-panX)*zoom,y=(it->y*CELL-panY)*zoom;if(sx>=x&&sy>=y&&sx<x+w*CELL*zoom&&sy<y+h*CELL*zoom){selectedId=it->instanceId;return (jint)it->instanceId;}}return 0;
}
extern "C" JNIEXPORT jintArray JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_screenToGrid(JNIEnv* e,jclass,jfloat sx,jfloat sy){int x,y;screenGrid(sx,sy,&x,&y);jint a[2]={x,y};jintArray out=e->NewIntArray(2);e->SetIntArrayRegion(out,0,2,a);return out;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_registerPart(JNIEnv* e,jclass,jstring s,jint w,jint h,jfloat m){
 const char* id=e->GetStringUTFChars(s,0);PartDef d;d.id=id;d.width=w*SUB;d.height=h*SUB;d.mass=m;
 d.sockets={{d.width/2,0,UP},{d.width,d.height/2,RIGHT},{d.width/2,d.height,DOWN},{0,d.height/2,LEFT}};
 bool ok=core.registerPart(d);e->ReleaseStringUTFChars(s,id);return ok?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT jint JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_place(JNIEnv* e,jclass,jstring s,jint x,jint y){const char* id=e->GetStringUTFChars(s,0);const PartDef* d=core.getDefinition(id);bool inside=d&&x>=0&&y>=0&&x+d->width<=BUILD_W*SUB&&y+d->height<=BUILD_H*SUB;uint32_t out=0;bool ok=inside&&core.place(id,x,y,&out);e->ReleaseStringUTFChars(s,id);return ok?(jint)out:0;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_move(JNIEnv*,jclass,jint id,jint x,jint y){for(const auto& p:core.parts())if(p.instanceId==(uint32_t)id){const PartDef* d=core.getDefinition(p.definitionId);int w=d?(p.rotation%2?d->height:d->width):0,h=d?(p.rotation%2?d->width:d->height):0;if(!d||x<0||y<0||x+w>BUILD_W*SUB||y+h>BUILD_H*SUB)return JNI_FALSE;return core.movePart((uint32_t)id,x,y)?JNI_TRUE:JNI_FALSE;}return JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_rotate(JNIEnv*,jclass,jint id,jint r){for(const auto& p:core.parts())if(p.instanceId==(uint32_t)id){const PartDef* d=core.getDefinition(p.definitionId);if(!d)return JNI_FALSE;int rot=((p.rotation+r)%4+4)%4,w=(rot%2?d->height:d->width),h=(rot%2?d->width:d->height);if(p.x<0||p.y<0||p.x+w>BUILD_W*SUB||p.y+h>BUILD_H*SUB)return JNI_FALSE;return core.rotatePart((uint32_t)id,r)?JNI_TRUE:JNI_FALSE;}return JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_remove(JNIEnv*,jclass,jint id){bool ok=core.removePart((uint32_t)id);if(ok&&selectedId==(uint32_t)id)selectedId=0;return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jstring JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_stats(JNIEnv* e,jclass){BuildStats s=core.stats();char b[220];std::snprintf(b,sizeof(b),R"({"mass":%.2f,"centerX":%.2f,"centerY":%.2f,"parts":%d,"groups":%d,"joints":%d})",s.totalMass,s.centerX/SUB,s.centerY/SUB,s.partCount,s.connectedGroups,s.jointCount);return e->NewStringUTF(b);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_panZoom(JNIEnv*,jclass,jfloat dx,jfloat dy,jfloat z){panX+=dx;panY+=dy;if(z>.2f&&z<4)zoom=z;}

extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_gestureTransform(JNIEnv*,jclass,jfloat dx,jfloat dy,jfloat factor){
 if(factor>0.01f&&factor<100.0f)zoom=fmaxf(.30f,fminf(3.5f,zoom*factor));
 panX-=dx/zoom;panY-=dy/zoom;
}
