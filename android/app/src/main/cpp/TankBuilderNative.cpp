#include <jni.h>
#include <GLES2/gl2.h>
#include <android/log.h>
#include <cstdio>
#include <vector>
#include "BuilderCore.h"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,"TankBuilder",__VA_ARGS__)
using namespace builder;
static BuilderCore core; static GLuint program=0; static GLint colorLoc=-1; static int viewW=1,viewH=1; static float panX=0,panY=0,zoom=1;
static const char* VS="attribute vec2 p; uniform vec4 c; varying vec4 v; void main(){gl_Position=vec4(p,0.,1.);v=c;}";
static const char* FS="precision mediump float; varying vec4 v; void main(){gl_FragColor=v;}";
static GLuint shader(GLenum t,const char* src){GLuint s=glCreateShader(t);glShaderSource(s,1,&src,0);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[512];glGetShaderInfoLog(s,512,0,log);LOGE("%s",log);glDeleteShader(s);return 0;}return s;}
static void init(){if(program)return;GLuint v=shader(GL_VERTEX_SHADER,VS),f=shader(GL_FRAGMENT_SHADER,FS);if(!v||!f)return;program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glBindAttribLocation(program,0,"p");glLinkProgram(program);glDeleteShader(v);glDeleteShader(f);colorLoc=glGetUniformLocation(program,"c");}
static void lines(const std::vector<GLfloat>& a,float r,float g,float b){if(a.empty())return;glUseProgram(program);glUniform4f(colorLoc,r,g,b,1);glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,a.data());glDrawArrays(GL_LINES,0,(GLsizei)a.size()/2);glDisableVertexAttribArray(0);}
static void clip(float x,float y,float* ox,float* oy){x=(x-panX)*zoom;y=(y-panY)*zoom;*ox=x/(float)viewW*2-1;*oy=1-y/(float)viewH*2;}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceCreated(JNIEnv*,jclass){init();glClearColor(.055f,.075f,.10f,1);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceChanged(JNIEnv*,jclass,jint w,jint h){viewW=w>0?w:1;viewH=h>0?h:1;glViewport(0,0,viewW,viewH);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_render(JNIEnv*,jclass){glClear(GL_COLOR_BUFFER_BIT);init();if(!program)return;std::vector<GLfloat> grid;for(int x=0;x<viewW;x+=32){grid.push_back((float)x/viewW*2-1);grid.push_back(1);grid.push_back((float)x/viewW*2-1);grid.push_back(-1);}for(int y=0;y<viewH;y+=32){grid.push_back(-1);grid.push_back(1-(float)y/viewH*2);grid.push_back(1);grid.push_back(1-(float)y/viewH*2);}lines(grid,.16f,.21f,.27f);for(const auto& p:core.parts()){const PartDef* d=core.getDefinition(p.definitionId);if(!d)continue;int w=p.rotation%2?d->height:d->width,h=p.rotation%2?d->width:d->height;float x0,y0,x1,y1;clip(p.x*48,p.y*48,&x0,&y0);clip((p.x+w)*48,(p.y+h)*48,&x1,&y1);GLfloat q[]={x0,y0,x1,y0,x1,y1,x0,y1};glUseProgram(program);glUniform4f(colorLoc,.20f,.52f,.78f,1);glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,q);glDrawArrays(GL_TRIANGLE_FAN,0,4);glUniform4f(colorLoc,.7f,.85f,1,1);glDrawArrays(GL_LINE_LOOP,0,4);glDisableVertexAttribArray(0);}}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_registerPart(JNIEnv* e,jclass,jstring s,jint w,jint h,jfloat m){const char* id=e->GetStringUTFChars(s,0);PartDef d;d.id=id;d.width=w;d.height=h;d.mass=m;d.sockets={{w/2,0,UP},{w,h/2,RIGHT},{w/2,h,DOWN},{0,h/2,LEFT}};bool ok=core.registerPart(d);e->ReleaseStringUTFChars(s,id);return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jint JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_place(JNIEnv* e,jclass,jstring s,jint x,jint y){const char* id=e->GetStringUTFChars(s,0);uint32_t out=0;bool ok=core.place(id,x,y,&out);e->ReleaseStringUTFChars(s,id);return ok?(jint)out:0;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_move(JNIEnv*,jclass,jint id,jint x,jint y){return core.movePart((uint32_t)id,x,y)?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_rotate(JNIEnv*,jclass,jint id,jint r){return core.rotatePart((uint32_t)id,r)?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_remove(JNIEnv*,jclass,jint id){return core.removePart((uint32_t)id)?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jstring JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_stats(JNIEnv* e,jclass){BuildStats s=core.stats();char b[220];std::snprintf(b,sizeof(b),"{\"mass\":%.2f,\"centerX\":%.2f,\"centerY\":%.2f,\"parts\":%d,\"groups\":%d,\"joints\":%d}",s.totalMass,s.centerX,s.centerY,s.partCount,s.connectedGroups,s.jointCount);return e->NewStringUTF(b);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_panZoom(JNIEnv*,jclass,jfloat dx,jfloat dy,jfloat z){panX+=dx;panY+=dy;if(z>.2f&&z<4)zoom=z;}
