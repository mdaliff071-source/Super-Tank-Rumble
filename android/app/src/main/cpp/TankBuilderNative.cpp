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
static const float CELL=48.0f;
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
 const std::string& id=p.definitionId;
 float cr=.20f,cg=.48f,cb=.68f;
 if(id.find("white")!=std::string::npos){cr=.82f;cg=.86f;cb=.89f;}
 else if(id.find("yellow")!=std::string::npos){cr=.92f;cg=.68f;cb=.12f;}
 else if(id.find("armour")!=std::string::npos||id.find("armor")!=std::string::npos){cr=.52f;cg=.59f;cb=.65f;}
 else if(id.find("spring")!=std::string::npos){cr=.76f;cg=.78f;cb=.82f;}
 else if(id.find("engine")!=std::string::npos){cr=.76f;cg=.32f;cb=.16f;}
 else if(id.find("wheel")!=std::string::npos||id.find("track")!=std::string::npos){cr=.22f;cg=.25f;cb=.29f;}
 rectWorld(x+3,y+3,w-6,h-6,cr,cg,cb);
 std::vector<GLfloat> outline;float ax,ay,bx,by;clip(x+3,y+3,&ax,&ay);clip(x+w-3,y+h-3,&bx,&by);
 outline={ax,ay,bx,ay,bx,by,ax,by,ax,ay};draw(outline,GL_LINE_STRIP,p.instanceId==selectedId?1.0f:.78f,p.instanceId==selectedId?.78f:.86f,p.instanceId==selectedId?.25f:.94f);
 const float cx=x+w*.5f,cy=y+h*.5f;
 if(id=="rotating_pivot"){
  circleWorld(cx,cy,CELL*.29f,.12f,.16f,.20f,true);
  circleWorld(cx,cy,CELL*.24f,.96f,.72f,.20f,false);
  circleWorld(cx,cy,CELL*.10f,.95f,.82f,.40f,true);
  float a=sinf(t*1.25f)*.72f;
  lineWorld(cx,cy,cx+cosf(a)*CELL*.34f,cy+sinf(a)*CELL*.34f,1.0f,.78f,.24f);
  circleWorld(cx+cosf(a)*CELL*.34f,cy+sinf(a)*CELL*.34f,CELL*.055f,1.0f,.84f,.40f,true);
 } else if(id.find("spring")!=std::string::npos){
  float squeeze=1.0f+.12f*sinf(t*3.0f);float left=cx-CELL*.25f,right=cx+CELL*.25f,top=cy-CELL*.27f*squeeze,bottom=cy+CELL*.27f*squeeze;
  lineWorld(left,top,right,top,.88f,.91f,.96f);
  float px=left,py=top;for(int i=1;i<=8;i++){float nx=left+(right-left)*(float)i/8.0f,ny=(i%2?bottom:top);lineWorld(px,py,nx,ny,.92f,.94f,.98f);px=nx;py=ny;}lineWorld(left,bottom,right,bottom,.88f,.91f,.96f);
 } else if(id.find("wheel")!=std::string::npos){
  float rad=fminf(w,h)*.34f;circleWorld(cx,cy,rad,.08f,.10f,.12f,true);circleWorld(cx,cy,rad*.72f,.65f,.70f,.74f,false);
  float a=t*1.8f;for(int i=0;i<6;i++){float q=a+i*1.04719755f;lineWorld(cx,cy,cx+cosf(q)*rad*.65f,cy+sinf(q)*rad*.65f,.82f,.85f,.88f);}circleWorld(cx,cy,rad*.16f,.16f,.19f,.22f,true);
 } else if(id.find("engine")!=std::string::npos){
  for(int i=0;i<3;i++){float fx=x+w*(.28f+i*.22f);lineWorld(fx,y+h*.22f,fx,y+h*.78f,.98f,.60f,.28f);}
  float pulse=.5f+.5f*sinf(t*4.0f);circleWorld(cx,cy,CELL*(.06f+.035f*pulse),1.0f,.48f,.15f,true);
 } else if(id.find("track")!=std::string::npos){
  for(int i=1;i<6;i++){float tx=x+w*i/6.0f;lineWorld(tx,y+h*.18f,tx,y+h*.82f,.48f,.53f,.58f);}
 } else if(id.find("frame")!=std::string::npos||id.find("hull")!=std::string::npos){
  lineWorld(x+w*.18f,y+h*.25f,x+w*.82f,y+h*.25f,.75f,.84f,.91f);
  lineWorld(x+w*.18f,y+h*.75f,x+w*.82f,y+h*.75f,.75f,.84f,.91f);
 }
}

extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceCreated(JNIEnv*,jclass){init();glClearColor(.055f,.075f,.10f,1);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceChanged(JNIEnv*,jclass,jint w,jint h){viewW=w>0?w:1;viewH=h>0?h:1;glViewport(0,0,viewW,viewH);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_render(JNIEnv*,jclass){
 glClear(GL_COLOR_BUFFER_BIT);init();if(!program)return;
 std::vector<GLfloat> grid;int gx0=(int)floorf(panX/CELL)-1,gx1=(int)ceilf((panX+viewW/zoom)/CELL)+1,gy0=(int)floorf(panY/CELL)-1,gy1=(int)ceilf((panY+viewH/zoom)/CELL)+1;
 for(int x=gx0;x<=gx1;x++){float a,b,c,d;clip(x*CELL,gy0*CELL,&a,&b);clip(x*CELL,gy1*CELL,&c,&d);grid.insert(grid.end(),{a,b,c,d});}
 for(int y=gy0;y<=gy1;y++){float a,b,c,d;clip(gx0*CELL,y*CELL,&a,&b);clip(gx1*CELL,y*CELL,&c,&d);grid.insert(grid.end(),{a,b,c,d});}
 draw(grid,GL_LINES,.15f,.20f,.26f);
 float t=nowSeconds();
 for(const auto& j:core.joints()){float x,y;clip(j.position.x*CELL,j.position.y*CELL,&x,&y);circleWorld(j.position.x*CELL,j.position.y*CELL,5.5f/zoom,.18f,.94f,.72f,true);}
 for(const auto& p:core.parts()){const PartDef* d=core.getDefinition(p.definitionId);if(d)drawPart(p,*d,t);}
}
extern "C" JNIEXPORT jint JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_hitTest(JNIEnv*,jclass,jfloat sx,jfloat sy){
 for(auto it=core.parts().rbegin();it!=core.parts().rend();++it){const PartDef* d=core.getDefinition(it->definitionId);if(!d)continue;int w=it->rotation%2?d->height:d->width,h=it->rotation%2?d->width:d->height;float x=(it->x*CELL-panX)*zoom,y=(it->y*CELL-panY)*zoom;if(sx>=x&&sy>=y&&sx<x+w*CELL*zoom&&sy<y+h*CELL*zoom){selectedId=it->instanceId;return (jint)it->instanceId;}}return 0;
}
extern "C" JNIEXPORT jintArray JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_screenToGrid(JNIEnv* e,jclass,jfloat sx,jfloat sy){int x,y;screenGrid(sx,sy,&x,&y);jint a[2]={x,y};jintArray out=e->NewIntArray(2);e->SetIntArrayRegion(out,0,2,a);return out;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_registerPart(JNIEnv* e,jclass,jstring s,jint w,jint h,jfloat m){
 const char* id=e->GetStringUTFChars(s,0);PartDef d;d.id=id;d.width=w;d.height=h;d.mass=m;
 d.sockets={{w/2,0,UP},{w,h/2,RIGHT},{w/2,h,DOWN},{0,h/2,LEFT}};
 bool ok=core.registerPart(d);e->ReleaseStringUTFChars(s,id);return ok?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT jint JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_place(JNIEnv* e,jclass,jstring s,jint x,jint y){const char* id=e->GetStringUTFChars(s,0);uint32_t out=0;bool ok=core.place(id,x,y,&out);e->ReleaseStringUTFChars(s,id);return ok?(jint)out:0;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_move(JNIEnv*,jclass,jint id,jint x,jint y){return core.movePart((uint32_t)id,x,y)?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_rotate(JNIEnv*,jclass,jint id,jint r){return core.rotatePart((uint32_t)id,r)?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_remove(JNIEnv*,jclass,jint id){bool ok=core.removePart((uint32_t)id);if(ok&&selectedId==(uint32_t)id)selectedId=0;return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jstring JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_stats(JNIEnv* e,jclass){BuildStats s=core.stats();char b[220];std::snprintf(b,sizeof(b),"{\\"mass\\":%.2f,\\"centerX\\":%.2f,\\"centerY\\":%.2f,\\"parts\\":%d,\\"groups\\":%d,\\"joints\\":%d}",s.totalMass,s.centerX,s.centerY,s.partCount,s.connectedGroups,s.jointCount);return e->NewStringUTF(b);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_panZoom(JNIEnv*,jclass,jfloat dx,jfloat dy,jfloat z){panX+=dx;panY+=dy;if(z>.2f&&z<4)zoom=z;}
