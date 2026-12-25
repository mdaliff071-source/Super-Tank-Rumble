#include <jni.h>
#include <GLES2/gl2.h>
#include <android/log.h>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include <sstream>
#include "BuilderCore.h"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,"TankBuilder2D",__VA_ARGS__)
using namespace builder;
static BuilderCore core;
static uint32_t selectedId=0;
static GLuint program=0,vbo=0;
static GLint mvpLoc=-1,colorLoc=-1;
static int viewW=1,viewH=1;
static float zoom=1.0f,panX=0,panY=0;
static bool partTransform=false;static float partAngle=0,partCX=0,partCY=0,partPivotX=0,partPivotY=0;
static const int SUB=48,BUILD_W=12,BUILD_H=8;
static const float PI=3.14159265358979323846f;
struct V { float x,y,z; };
struct M { float m[16]; };
static std::vector<V> verts;
static M ident(){M m={};m.m[0]=m.m[5]=m.m[10]=m.m[15]=1;return m;}
static M ortho(float l,float r,float b,float t){M m=ident();m.m[0]=2/(r-l);m.m[5]=2/(t-b);m.m[10]=-1;m.m[12]=-(r+l)/(r-l);m.m[13]=-(t+b)/(t-b);return m;}
static float now(){timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec/1e9f;}
static GLuint shader(GLenum type,const char*src){GLuint s=glCreateShader(type);glShaderSource(s,1,&src,0);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char b[512];glGetShaderInfoLog(s,512,0,b);LOGE("%s",b);glDeleteShader(s);return 0;}return s;}
static const char*VS="attribute vec3 aPos; uniform mat4 uMVP; void main(){gl_Position=uMVP*vec4(aPos,1.0);}";
static const char*FS="precision mediump float; uniform vec4 uColor; void main(){gl_FragColor=uColor;}";
static void init(){if(program)return;GLuint a=shader(GL_VERTEX_SHADER,VS),b=shader(GL_FRAGMENT_SHADER,FS);if(!a||!b)return;program=glCreateProgram();glAttachShader(program,a);glAttachShader(program,b);glBindAttribLocation(program,0,"aPos");glLinkProgram(program);GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);if(!ok){char bfr[512];glGetProgramInfoLog(program,512,0,bfr);LOGE("%s",bfr);glDeleteProgram(program);program=0;}glDeleteShader(a);glDeleteShader(b);if(program){mvpLoc=glGetUniformLocation(program,"uMVP");colorLoc=glGetUniformLocation(program,"uColor");glGenBuffers(1,&vbo);}}
static void v(float x,float y){if(partTransform){float dx=x-partPivotX,dy=y-partPivotY,c=cosf(partAngle),s=sinf(partAngle);float rx=dx*c-dy*s,ry=dx*s+dy*c;x=partPivotX+rx;y=partPivotY+ry;}verts.push_back({x,y,0});}
static void tri(float ax,float ay,float bx,float by,float cx,float cy){v(ax,ay);v(bx,by);v(cx,cy);}
static void quad(float x,float y,float w,float h){tri(x,y,x+w,y,x+w,y+h);tri(x,y,x+w,y+h,x,y+h);}
static void circle(float x,float y,float r,int n=24){for(int i=0;i<n;i++){float a=2*PI*i/n,b=2*PI*(i+1)/n;tri(x,y,x+cosf(a)*r,y+sinf(a)*r,x+cosf(b)*r,y+sinf(b)*r);}}
static void ring(float x,float y,float r,float thick,int n=32){for(int i=0;i<n;i++){float a=2*PI*i/n,b=2*PI*(i+1)/n;float x0=x+cosf(a)*r,y0=y+sinf(a)*r,x1=x+cosf(b)*r,y1=y+sinf(b)*r;float ix0=x+cosf(a)*(r-thick),iy0=y+sinf(a)*(r-thick),ix1=x+cosf(b)*(r-thick),iy1=y+sinf(b)*(r-thick);tri(x0,y0,x1,y1,ix1,iy1);tri(x0,y0,ix1,iy1,ix0,iy0);}}
static void line(float x1,float y1,float x2,float y2,float w){float dx=x2-x1,dy=y2-y1,l=sqrtf(dx*dx+dy*dy);if(l<.01f)return;float ox=-dy/l*w*.5f,oy=dx/l*w*.5f;tri(x1+ox,y1+oy,x2+ox,y2+oy,x2-ox,y2-oy);tri(x1+ox,y1+oy,x2-ox,y2-oy,x1-ox,y1-oy);}
static void draw(float r,float g,float b,float a=1,GLenum mode=GL_TRIANGLES){if(verts.empty()||!program||!vbo)return;M m=ortho(0,(float)viewW,(float)viewH,0);glUseProgram(program);glUniformMatrix4fv(mvpLoc,1,GL_FALSE,m.m);glUniform4f(colorLoc,r,g,b,a);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,(GLsizeiptr)(verts.size()*sizeof(V)),verts.data(),GL_DYNAMIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(V),(const void*)0);glDrawArrays(mode,0,(GLsizei)verts.size());glDisableVertexAttribArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);GLenum err=glGetError();if(err!=GL_NO_ERROR)LOGE("draw GL error: 0x%x",err);verts.clear();}
static float sx(float x){float scale=std::min(viewW/(float)(BUILD_W*SUB),viewH/(float)(BUILD_H*SUB))*zoom;return (viewW-BUILD_W*SUB*scale)*.5f+(x+panX)*scale;}
static float sy(float y){float scale=std::min(viewW/(float)(BUILD_W*SUB),viewH/(float)(BUILD_H*SUB))*zoom;return (viewH-BUILD_H*SUB*scale)*.5f+(y+panY)*scale;}
static float sc(){return std::min(viewW/(float)(BUILD_W*SUB),viewH/(float)(BUILD_H*SUB))*zoom;}
static void rect(float x,float y,float w,float h,float r,float g,float b){quad(sx(x),sy(y),w*sc(),h*sc());draw(r,g,b);}
static void circ(float x,float y,float rad,float r,float g,float b){circle(sx(x),sy(y),rad*sc());draw(r,g,b);}
static void ringc(float x,float y,float rad,float thick,float r,float g,float b){ring(sx(x),sy(y),rad*sc(),thick*sc());draw(r,g,b);}
static void drawFloor(){float s=sc();quad(0,0,(float)viewW,(float)viewH);draw(.22f,.58f,.88f);rect(0,0,BUILD_W*SUB,BUILD_H*SUB,.25f,.62f,.91f);for(int x=0;x<=BUILD_W*SUB;x+=SUB)line(sx(x),sy(0),sx(x),sy(BUILD_H*SUB),1.15f);draw(.38f,.72f,.96f);for(int y=0;y<=BUILD_H*SUB;y+=SUB)line(sx(0),sy(y),sx(BUILD_W*SUB),sy(y),1.15f);draw(.38f,.72f,.96f);(void)s;}
static void drawPart(const PlacedPart&p,const PartDef&d,float t){
 float w=d.width,h=d.height,x=p.x,y=p.y;
 partAngle=p.rotation*PI/180.0f;partCX=x+w*.5f;partCY=y+h*.5f;partPivotX=sx(partCX);partPivotY=sy(partCY);partTransform=true;
 std::string id=p.definitionId;
 // Soft contact shadow, underlay and inset face give each part layered depth.
 rect(x+3,y+5,w-6,h-6,.025f,.035f,.045f);
 bool frame=id.find("frame")!=std::string::npos||id.find("modular")!=std::string::npos;
 bool track=id.find("track")!=std::string::npos;
 bool wheel=id.find("wheel")!=std::string::npos||id.find("sprocket")!=std::string::npos;
 bool panel=id.find("armour")!=std::string::npos||id.find("armor")!=std::string::npos||id.find("plate")!=std::string::npos||id.find("hull")!=std::string::npos||id.find("shield")!=std::string::npos;
 if(frame){
  float q=std::max(5.0f,std::min(w,h)*.13f);
  rect(x,y,w,q,.12f,.23f,.30f);rect(x,y+h-q,w,q,.16f,.29f,.37f);rect(x,y+q,q,h-2*q,.14f,.26f,.34f);rect(x+w-q,y+q,q,h-2*q,.14f,.26f,.34f);
  rect(x+q,y+q,w-2*q,h-2*q,.055f,.085f,.105f);
  line(sx(x+q),sy(y+q),sx(x+w-q),sy(y+q),2.0f);draw(.36f,.51f,.58f);
 }else if(track){
  rect(x+2,y+2,w-4,h-4,.055f,.065f,.075f);ringc(x+w*.5f,y+h*.5f,std::min(w,h)*.42f,3,.24f,.29f,.32f);
  int n=std::max(5,(int)(w/22));for(int i=0;i<n;i++){float px=x+(i+.5f)*w/n;rect(px-2,y+3,4,h-6,.28f,.33f,.36f);}
  for(int i=0;i<3;i++){float px=x+w*(.22f+i*.28f);circ(px,y+h*.5f,std::min(h*.24f,10.0f),.36f,.41f,.44f);ringc(px,y+h*.5f,std::min(h*.24f,10.0f),2,.72f,.77f,.78f);circ(px,y+h*.5f,3,.12f,.16f,.18f);}
 }else if(wheel){
  float r=std::min(w,h)*.43f;circ(x+w*.5f,y+h*.5f,r,.09f,.12f,.14f);ringc(x+w*.5f,y+h*.5f,r*.86f,4,.40f,.46f,.49f);ringc(x+w*.5f,y+h*.5f,r*.55f,3,.68f,.73f,.75f);circ(x+w*.5f,y+h*.5f,r*.22f,.18f,.23f,.26f);
  for(int i=0;i<8;i++){float a=i*PI/4;line(sx(x+w*.5f),sy(y+h*.5f),sx(x+w*.5f+cosf(a)*r*.68f),sy(y+h*.5f+sinf(a)*r*.68f),2);draw(.67f,.72f,.74f);}
 }else if(panel){
  rect(x+2,y+2,w-4,h-4,.17f,.24f,.29f);rect(x+6,y+6,w-12,h-12,.29f,.39f,.45f);line(sx(x+8),sy(y+8),sx(x+w-8),sy(y+8),2);draw(.64f,.72f,.75f);
  for(int i=0;i<4;i++){circ(x+w*(.18f+i*.21f),y+h*.5f,2.4f,.86f,.68f,.35f);}
 }else if(id.find("spring")!=std::string::npos||id.find("suspension")!=std::string::npos){
  line(sx(x+w*.5f),sy(y+3),sx(x+w*.5f),sy(y+h-3),4);draw(.28f,.34f,.37f);
  for(int i=0;i<7;i++){float yy=y+h*(.15f+i*.1f);line(sx(x+w*.25f),sy(yy),sx(x+w*.75f),sy(yy+(i%2?4:-4)),3);draw(.72f,.78f,.80f);}
 }else if(id.find("cannon")!=std::string::npos||id.find("turret")!=std::string::npos||id.find("launcher")!=std::string::npos||id.find("mortar")!=std::string::npos||id.find("blaster")!=std::string::npos){
  // Decorative cannon assembly only: detailed barrels and mount, no firing logic.
  rect(x+3,y+h*.60f,w-6,h*.28f,.10f,.13f,.15f);
  rect(x+w*.24f,y+h*.48f,w*.48f,h*.38f,.25f,.31f,.34f);
  circ(x+w*.48f,y+h*.64f,std::min(w,h)*.20f,.48f,.54f,.56f);
  ringc(x+w*.48f,y+h*.64f,std::min(w,h)*.20f,3,.78f,.82f,.82f);
  int barrels=(id.find("triple")!=std::string::npos||id.find("three")!=std::string::npos)?3:((id.find("double")!=std::string::npos||id.find("twin")!=std::string::npos)?2:1);
  float tubeH=std::max(5.0f,h*.12f),startX=x+w*.43f,endX=x+w*.94f;
  for(int i=0;i<barrels;i++){
   float cy=y+h*.28f+(i-(barrels-1)*.5f)*h*.19f;
   rect(startX,cy-tubeH*.5f,endX-startX,tubeH,.20f,.27f,.30f);
   rect(startX+4,cy-tubeH*.27f,endX-startX-8,tubeH*.54f,.48f,.55f,.57f);
   circ(endX,cy,tubeH*.56f,.12f,.16f,.18f);
   ringc(endX,cy,tubeH*.48f,1.6f,.76f,.81f,.82f);
  }
 }else if(id.find("engine")!=std::string::npos||id.find("motor")!=std::string::npos||id.find("battery")!=std::string::npos||id.find("generator")!=std::string::npos||id.find("fuel_tank")!=std::string::npos||id.find("power_core")!=std::string::npos){
  rect(x+3,y+3,w-6,h-6,.10f,.16f,.20f);rect(x+7,y+7,w-14,h-14,.25f,.36f,.41f);
  for(int i=0;i<5;i++)rect(x+w*(.2f+i*.13f),y+h*.2f,3,h*.6f,.68f,.74f,.75f);
  circ(x+w*.5f,y+h*.5f,5,.15f,.58f,.65f);ringc(x+w*.5f,y+h*.5f,8,2,.62f,.80f,.81f);
 }else if(id.find("fan")!=std::string::npos||id.find("cooling")!=std::string::npos){
  circ(x+w*.5f,y+h*.5f,std::min(w,h)*.36f,.10f,.17f,.20f);for(int i=0;i<5;i++){float a=t*1.1f+i*2*PI/5;line(sx(x+w*.5f),sy(y+h*.5f),sx(x+w*.5f+cosf(a)*w*.27f),sy(y+h*.5f+sinf(a)*h*.27f),5);draw(.58f,.75f,.78f);}circ(x+w*.5f,y+h*.5f,4,.86f,.90f,.88f);
 }else if(id.find("radar")!=std::string::npos||id.find("antenna")!=std::string::npos||id.find("scanner")!=std::string::npos){
  circ(x+w*.5f,y+h*.5f,std::min(w,h)*.30f,.12f,.20f,.24f);ringc(x+w*.5f,y+h*.5f,std::min(w,h)*.30f,2,.35f,.78f,.82f);float a=t*.9f;line(sx(x+w*.5f),sy(y+h*.5f),sx(x+w*.5f+cosf(a)*w*.28f),sy(y+h*.5f+sinf(a)*h*.28f),2);draw(.35f,.94f,.90f);
 }else{
  rect(x+3,y+3,w-6,h-6,.16f,.24f,.29f);rect(x+7,y+7,w-14,h-14,.31f,.43f,.48f);line(sx(x+8),sy(y+9),sx(x+w-8),sy(y+9),2);draw(.67f,.75f,.76f);
 }
 // Gold connector sockets, rendered as separate visible attachment points.
 for(const auto&s:d.sockets){float px=x+s.x,py=y+s.y;circ(px,py,4.2f,.10f,.12f,.13f);ringc(px,py,4.0f,1.6f,.91f,.68f,.29f);circ(px,py,1.3f,.98f,.86f,.55f);}
 if(p.instanceId==selectedId){line(sx(x-3),sy(y-3),sx(x+w+3),sy(y-3),2);line(sx(x+w+3),sy(y-3),sx(x+w+3),sy(y+h+3),2);line(sx(x+w+3),sy(y+h+3),sx(x-3),sy(y+h+3),2);line(sx(x-3),sy(y+h+3),sx(x-3),sy(y-3),2);draw(.20f,.88f,1.0f);}
 partTransform=false;
}
static bool screenToWorld(float px,float py,float*outX,float*outY){float s=sc();if(s<=0)return false;*outX=(px-(viewW-BUILD_W*SUB*s)*.5f)/s-panX;*outY=(py-(viewH-BUILD_H*SUB*s)*.5f)/s-panY;return true;}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceCreated(JNIEnv*,jclass){program=0;vbo=0;mvpLoc=-1;colorLoc=-1;verts.clear();init();glClearColor(.22f,.58f,.88f,1);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceChanged(JNIEnv*,jclass,jint w,jint h){viewW=std::max(1,(int)w);viewH=std::max(1,(int)h);glViewport(0,0,viewW,viewH);zoom=1;panX=panY=0;}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_render(JNIEnv*,jclass){glClear(GL_COLOR_BUFFER_BIT);init();if(!program)return;drawFloor();float t=now();for(const auto&p:core.parts()){const PartDef*d=core.getDefinition(p.definitionId);if(!d)continue;PlacedPart visual=p;for(const auto&j:core.joints())if(!j.strong&&j.b==p.instanceId){visual.x+=(int)roundf(sinf(t*4.0f)*1.2f);visual.y+=(int)roundf((1.0f+sinf(t*6.0f))*1.6f);break;}drawPart(visual,*d,t);}for(const auto&j:core.joints()){float wobble=j.strong?0.0f:sinf(t*8.0f)*2.2f;circle(sx(j.position.x+wobble),sy(j.position.y),j.strong?2.8f*sc():3.4f*sc(),16);draw(j.strong?.98f:.95f,j.strong?.78f:.38f,j.strong?.38f:.18f);if(!j.strong){ringc(j.position.x+wobble,j.position.y,5.0f,1.2f,.95f,.35f,.18f);}}}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_setJointState(JNIEnv*,jclass,jfloat px,jfloat py,jboolean strong){float x,y;if(!screenToWorld(px,py,&x,&y))return JNI_FALSE;int hitRadius=(int)ceilf(26.0f/std::max(.001f,sc()));return core.setJointStateAt((int)roundf(x),(int)roundf(y),strong==JNI_TRUE,hitRadius)?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jint JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_hitTest(JNIEnv*,jclass,jfloat px,jfloat py){float x,y;if(!screenToWorld(px,py,&x,&y))return 0;for(auto it=core.parts().rbegin();it!=core.parts().rend();++it){const PartDef*d=core.getDefinition(it->definitionId);if(!d)continue;int w=d->width,h=d->height;float a=-it->rotation*PI/180.0f,dx=x-(it->x+w*.5f),dy=y-(it->y+h*.5f);float lx=w*.5f+dx*cosf(a)-dy*sinf(a),ly=h*.5f+dx*sinf(a)+dy*cosf(a);if(lx>=0&&ly>=0&&lx<w&&ly<h){selectedId=it->instanceId;return (jint)it->instanceId;}}return 0;}
extern "C" JNIEXPORT jintArray JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_screenToGrid(JNIEnv*e,jclass,jfloat px,jfloat py){float x=0,y=0;screenToWorld(px,py,&x,&y);jint a[2]={(int)floorf(x),(int)floorf(y)};jintArray out=e->NewIntArray(2);e->SetIntArrayRegion(out,0,2,a);return out;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_registerPart(JNIEnv*e,jclass,jstring s,jint w,jint h,jfloat m){const char*id=e->GetStringUTFChars(s,0);PartDef d;d.id=id;d.width=w*SUB;d.height=h*SUB;d.mass=m;bool wheel=d.id.find("wheel")!=std::string::npos||d.id.find("sprocket")!=std::string::npos;if(wheel){int cx=d.width/2,cy=d.height/2;d.sockets={{cx,cy,UP},{cx,cy,RIGHT},{cx,cy,DOWN},{cx,cy,LEFT}};}else{
  // Four clean outer mounting sockets on ordinary parts.
  d.sockets={{d.width/2,0,UP},{d.width,d.height/2,RIGHT},{d.width/2,d.height,DOWN},{0,d.height/2,LEFT}};
  // Interior mounts are only generated for structural frames and hulls.
  // Keeping this sparse avoids quadratic socket scans and excessive draw calls.
  const bool structural=d.id.find("frame")!=std::string::npos ||
      d.id.find("hull")!=std::string::npos || d.id.find("armour")!=std::string::npos ||
      d.id.find("armor")!=std::string::npos || d.id.find("modular")!=std::string::npos;
  if(structural && d.width>=SUB && d.height>=SUB){
   const int step=SUB;
   for(int py=step/2;py<d.height;py+=step)for(int px=step/2;px<d.width;px+=step){
    d.sockets.push_back({px,py,UP});d.sockets.push_back({px,py,RIGHT});
    d.sockets.push_back({px,py,DOWN});d.sockets.push_back({px,py,LEFT});
   }
  }
 }bool ok=core.registerPart(d);e->ReleaseStringUTFChars(s,id);return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jint JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_place(JNIEnv*e,jclass,jstring s,jint x,jint y){const char*id=e->GetStringUTFChars(s,0);const PartDef*d=core.getDefinition(id);bool inside=d&&x>=0&&y>=0&&x+d->width<=BUILD_W*SUB&&y+d->height<=BUILD_H*SUB;uint32_t out=0;bool ok=inside&&core.place(id,x,y,&out);e->ReleaseStringUTFChars(s,id);return ok?(jint)out:0;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_move(JNIEnv*,jclass,jint id,jint x,jint y){for(const auto&p:core.parts())if(p.instanceId==(uint32_t)id){const PartDef*d=core.getDefinition(p.definitionId);int w=d?d->width:0,h=d?d->height:0;if(!d||x<0||y<0||x+w>BUILD_W*SUB||y+h>BUILD_H*SUB)return JNI_FALSE;return core.movePart((uint32_t)id,x,y)?JNI_TRUE:JNI_FALSE;}return JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_rotate(JNIEnv*,jclass,jint id,jint r){for(const auto&p:core.parts())if(p.instanceId==(uint32_t)id){const PartDef*d=core.getDefinition(p.definitionId);if(!d)return JNI_FALSE;int rot=((p.rotation+r)%360+360)%360;float a=rot*PI/180.0f;float bw=fabsf(cosf(a))*d->width+fabsf(sinf(a))*d->height,bh=fabsf(sinf(a))*d->width+fabsf(cosf(a))*d->height;float cx=p.x+d->width*.5f,cy=p.y+d->height*.5f;if(cx-bw*.5f<0||cy-bh*.5f<0||cx+bw*.5f>BUILD_W*SUB||cy+bh*.5f>BUILD_H*SUB)return JNI_FALSE;return core.rotatePart((uint32_t)id,r)?JNI_TRUE:JNI_FALSE;}return JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_remove(JNIEnv*,jclass,jint id){bool ok=core.removePart((uint32_t)id);if(ok&&selectedId==(uint32_t)id)selectedId=0;return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jstring JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_stats(JNIEnv*e,jclass){BuildStats s=core.stats();char b[220];std::snprintf(b,sizeof(b),R"({"mass":%.2f,"centerX":%.2f,"centerY":%.2f,"parts":%d,"groups":%d,"joints":%d})",s.totalMass,s.centerX/SUB,s.centerY/SUB,s.partCount,s.connectedGroups,s.jointCount);return e->NewStringUTF(b);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_panZoom(JNIEnv*,jclass,jfloat dx,jfloat dy,jfloat z){panX+=dx;panY+=dy;if(z>.2f&&z<4)zoom=z;}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_gestureTransform(JNIEnv*,jclass,jfloat dx,jfloat dy,jfloat factor){if(factor>.01f&&factor<100)zoom=std::max(.65f,std::min(2.2f,zoom*factor));panX-=dx/zoom;panY-=dy/zoom;}

extern "C" JNIEXPORT jstring JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_snapshot(JNIEnv*e,jclass){
 std::ostringstream o;o<<"{\\"parts\\":[";bool first=true;
 for(const auto&p:core.parts()){const PartDef*d=core.getDefinition(p.definitionId);if(!d)continue;if(!first)o<<",";first=false;
  const bool wheel=p.definitionId.find("wheel")!=std::string::npos||p.definitionId.find("sprocket")!=std::string::npos;
  const bool engine=p.definitionId.find("engine")!=std::string::npos||p.definitionId.find("motor")!=std::string::npos||p.definitionId.find("generator")!=std::string::npos;
  o<<"{\\"id\\":\\""<<p.definitionId<<"\\",\\"instance\\":"<<p.instanceId<<",\\"x\\":"<<p.x<<",\\"y\\":"<<p.y<<",\\"w\\":"<<d->width<<",\\"h\\":"<<d->height<<",\\"rotation\\":"<<p.rotation<<",\\"mass\\":"<<d->mass<<",\\"shape\\":\\""<<(wheel?"circle":"polygon")<<"\\",\\"engine\\":"<<(engine?"true":"false")<<"}";
 }
 o<<"],\\"joints\\":[";first=true;
 for(const auto&j:core.joints()){if(!first)o<<",";first=false;o<<"{\\"a\\":"<<j.a<<",\\"b\\":"<<j.b<<",\\"x\\":"<<j.position.x<<",\\"y\\":"<<j.position.y<<",\\"strong\\":"<<(j.strong?"true":"false")<<"}";}
 o<<"]}";return e->NewStringUTF(o.str().c_str());
}
