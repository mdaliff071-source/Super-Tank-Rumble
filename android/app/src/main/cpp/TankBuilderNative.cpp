#include <jni.h>
#include <GLES2/gl2.h>
#include <android/log.h>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include "BuilderCore.h"

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,"TankBuilder3D",__VA_ARGS__)
using namespace builder;

static BuilderCore core;
static uint32_t selectedId=0;
static GLuint program=0;
static GLint mvpLoc=-1,colorLoc=-1,lightLoc=-1,eyeLoc=-1;
static int viewW=1,viewH=1;
static float panX=0,panY=0,zoom=1.0f;
static float orbitYaw=0.0f,orbitPitch=0.72f;
static const int SUB=48,BUILD_W=12,BUILD_H=8;
static const float PI=3.14159265358979323846f;

struct V3 { float x,y,z; };
struct Mat { float m[16]; };
struct Vertex { GLfloat p[3]; GLfloat n[3]; };
static std::vector<Vertex> mesh;

static V3 v3(float x,float y,float z){V3 v={x,y,z};return v;}
static V3 add(V3 a,V3 b){return v3(a.x+b.x,a.y+b.y,a.z+b.z);}
static V3 sub(V3 a,V3 b){return v3(a.x-b.x,a.y-b.y,a.z-b.z);}
static V3 mul(V3 a,float s){return v3(a.x*s,a.y*s,a.z*s);}
static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V3 cross(V3 a,V3 b){return v3(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static V3 norm(V3 a){float l=sqrtf(dot(a,a));return l>0.00001f?mul(a,1.0f/l):v3(0,0,1);}
static Mat identity(){Mat r={};r.m[0]=r.m[5]=r.m[10]=r.m[15]=1;return r;}
static Mat multiply(const Mat&a,const Mat&b){Mat r={};for(int c=0;c<4;c++)for(int row=0;row<4;row++)for(int k=0;k<4;k++)r.m[c*4+row]+=a.m[k*4+row]*b.m[c*4+k];return r;}
static Mat perspective(float fovy,float aspect,float nearZ,float farZ){Mat r={};float f=1.0f/tanf(fovy*.5f);r.m[0]=f/aspect;r.m[5]=f;r.m[10]=(farZ+nearZ)/(nearZ-farZ);r.m[11]=-1;r.m[14]=(2*farZ*nearZ)/(nearZ-farZ);return r;}
static Mat lookAt(V3 eye,V3 center,V3 up){V3 f=norm(sub(center,eye)),s=norm(cross(f,up)),u=cross(s,f);Mat r=identity();r.m[0]=s.x;r.m[4]=s.y;r.m[8]=s.z;r.m[1]=u.x;r.m[5]=u.y;r.m[9]=u.z;r.m[2]=-f.x;r.m[6]=-f.y;r.m[10]=-f.z;r.m[12]=-dot(s,eye);r.m[13]=-dot(u,eye);r.m[14]=dot(f,eye);return r;}
static bool invert(const Mat&a,Mat&o){
 const float*m=a.m;float inv[16];
 inv[0]=m[5]*m[10]*m[15]-m[5]*m[11]*m[14]-m[9]*m[6]*m[15]+m[9]*m[7]*m[14]+m[13]*m[6]*m[11]-m[13]*m[7]*m[10];
 inv[4]=-m[4]*m[10]*m[15]+m[4]*m[11]*m[14]+m[8]*m[6]*m[15]-m[8]*m[7]*m[14]-m[12]*m[6]*m[11]+m[12]*m[7]*m[10];
 inv[8]=m[4]*m[9]*m[15]-m[4]*m[11]*m[13]-m[8]*m[5]*m[15]+m[8]*m[7]*m[13]+m[12]*m[5]*m[11]-m[12]*m[7]*m[9];
 inv[12]=-m[4]*m[9]*m[14]+m[4]*m[10]*m[13]+m[8]*m[5]*m[14]-m[8]*m[6]*m[13]-m[12]*m[5]*m[10]+m[12]*m[6]*m[9];
 inv[1]=-m[1]*m[10]*m[15]+m[1]*m[11]*m[14]+m[9]*m[2]*m[15]-m[9]*m[3]*m[14]-m[13]*m[2]*m[11]+m[13]*m[3]*m[10];
 inv[5]=m[0]*m[10]*m[15]-m[0]*m[11]*m[14]-m[8]*m[2]*m[15]+m[8]*m[3]*m[14]+m[12]*m[2]*m[11]-m[12]*m[3]*m[10];
 inv[9]=-m[0]*m[9]*m[15]+m[0]*m[11]*m[13]+m[8]*m[1]*m[15]-m[8]*m[3]*m[13]-m[12]*m[1]*m[9]+m[12]*m[3]*m[8];
 inv[13]=m[0]*m[9]*m[14]-m[0]*m[10]*m[13]-m[8]*m[1]*m[14]+m[8]*m[2]*m[13]+m[12]*m[1]*m[10]-m[12]*m[2]*m[9];
 inv[2]=m[1]*m[6]*m[15]-m[1]*m[7]*m[14]-m[5]*m[2]*m[15]+m[5]*m[3]*m[14]+m[13]*m[2]*m[7]-m[13]*m[3]*m[6];
 inv[6]=-m[0]*m[6]*m[15]+m[0]*m[7]*m[14]+m[4]*m[2]*m[15]-m[4]*m[3]*m[14]-m[12]*m[2]*m[7]+m[12]*m[3]*m[6];
 inv[10]=m[0]*m[5]*m[15]-m[0]*m[7]*m[13]-m[4]*m[1]*m[15]+m[4]*m[3]*m[13]+m[12]*m[1]*m[7]-m[12]*m[3]*m[5];
 inv[14]=-m[0]*m[5]*m[14]+m[0]*m[6]*m[13]+m[4]*m[1]*m[14]-m[4]*m[2]*m[13]-m[12]*m[1]*m[6]+m[12]*m[2]*m[5];
 inv[3]=-m[1]*m[6]*m[11]+m[1]*m[7]*m[10]+m[5]*m[2]*m[11]-m[5]*m[3]*m[10]-m[9]*m[2]*m[7]+m[9]*m[3]*m[6];
 inv[7]=m[0]*m[6]*m[11]-m[0]*m[7]*m[10]-m[4]*m[2]*m[11]+m[4]*m[3]*m[10]+m[8]*m[2]*m[7]-m[8]*m[3]*m[6];
 inv[11]=-m[0]*m[5]*m[11]+m[0]*m[7]*m[9]+m[4]*m[1]*m[11]-m[4]*m[3]*m[9]-m[8]*m[1]*m[7]+m[8]*m[3]*m[5];
 inv[15]=m[0]*m[5]*m[10]-m[0]*m[6]*m[9]-m[4]*m[1]*m[10]+m[4]*m[2]*m[9]+m[8]*m[1]*m[6]-m[8]*m[2]*m[5];
 float det=m[0]*inv[0]+m[1]*inv[4]+m[2]*inv[8]+m[3]*inv[12];if(fabsf(det)<1e-8f)return false;for(int i=0;i<16;i++)o.m[i]=inv[i]/det;return true;
}
static float nowSeconds(){timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return (float)ts.tv_sec+(float)ts.tv_nsec/1000000000.0f;}
static GLuint compileShader(GLenum type,const char*src){GLuint s=glCreateShader(type);glShaderSource(s,1,&src,0);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[512];glGetShaderInfoLog(s,512,0,log);LOGE("shader: %s",log);glDeleteShader(s);return 0;}return s;}
static const char*VS="attribute vec3 aPos; attribute vec3 aNormal; uniform mat4 uMVP; varying vec3 vN; varying vec3 vP; void main(){vN=aNormal;vP=aPos;gl_Position=uMVP*vec4(aPos,1.0);}";
static const char*FS="precision mediump float; uniform vec4 uColor; uniform vec3 uLight; uniform vec3 uEye; varying vec3 vN; varying vec3 vP; void main(){vec3 n=normalize(vN);vec3 l=normalize(uLight);float diff=max(dot(n,l),0.0);vec3 viewDir=normalize(uEye-vP);vec3 h=normalize(l+viewDir);float spec=pow(max(dot(n,h),0.0),24.0)*0.22;float shade=0.34+0.66*diff;vec3 col=uColor.rgb*shade+vec3(spec);gl_FragColor=vec4(col,uColor.a);}";
static void init(){if(program)return;GLuint vs=compileShader(GL_VERTEX_SHADER,VS),fs=compileShader(GL_FRAGMENT_SHADER,FS);if(!vs||!fs)return;program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);glBindAttribLocation(program,0,"aPos");glBindAttribLocation(program,1,"aNormal");glLinkProgram(program);GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);if(!ok){char log[512];glGetProgramInfoLog(program,512,0,log);LOGE("link: %s",log);glDeleteProgram(program);program=0;}glDeleteShader(vs);glDeleteShader(fs);if(program){mvpLoc=glGetUniformLocation(program,"uMVP");colorLoc=glGetUniformLocation(program,"uColor");lightLoc=glGetUniformLocation(program,"uLight");eyeLoc=glGetUniformLocation(program,"uEye");}}
static void vertex(V3 p,V3 n){Vertex v={{p.x,p.y,p.z},{n.x,n.y,n.z}};mesh.push_back(v);}
static void tri(V3 a,V3 b,V3 c,V3 n){vertex(a,n);vertex(b,n);vertex(c,n);}
static void quad(V3 a,V3 b,V3 c,V3 d,V3 n){tri(a,b,c,n);tri(a,c,d,n);}
static void cube(float x,float y,float z,float w,float d,float h){
 float x0=x,x1=x+w,y0=y,y1=y+d,z0=z,z1=z+h;
 quad(v3(x0,y0,z1),v3(x1,y0,z1),v3(x1,y1,z1),v3(x0,y1,z1),v3(0,0,1));
 quad(v3(x0,y1,z0),v3(x1,y1,z0),v3(x1,y0,z0),v3(x0,y0,z0),v3(0,0,-1));
 quad(v3(x0,y0,z0),v3(x1,y0,z0),v3(x1,y0,z1),v3(x0,y0,z1),v3(0,-1,0));
 quad(v3(x1,y1,z0),v3(x0,y1,z0),v3(x0,y1,z1),v3(x1,y1,z1),v3(0,1,0));
 quad(v3(x0,y1,z0),v3(x0,y0,z0),v3(x0,y0,z1),v3(x0,y1,z1),v3(-1,0,0));
 quad(v3(x1,y0,z0),v3(x1,y1,z0),v3(x1,y1,z1),v3(x1,y0,z1),v3(1,0,0));
}
static void cylinderZ(float cx,float cy,float z,float radius,float height,int seg=16){
 for(int i=0;i<seg;i++){float a=2*PI*i/seg,b=2*PI*(i+1)/seg;V3 p0=v3(cx+cosf(a)*radius,cy+sinf(a)*radius,z),p1=v3(cx+cosf(b)*radius,cy+sinf(b)*radius,z),q0=v3(p0.x,p0.y,z+height),q1=v3(p1.x,p1.y,z+height);V3 n=norm(v3(cosf(a)+cosf(b),sinf(a)+sinf(b),0));quad(p0,p1,q1,q0,n);tri(v3(cx,cy,z+height),q1,q0,v3(0,0,1));tri(v3(cx,cy,z),p0,p1,v3(0,0,-1));}
}
static void cylinderY(float cx,float y,float cz,float radius,float depth,int seg=16){
 for(int i=0;i<seg;i++){float a=2*PI*i/seg,b=2*PI*(i+1)/seg;V3 p0=v3(cx+cosf(a)*radius,y,cz+sinf(a)*radius),p1=v3(cx+cosf(b)*radius,y,cz+sinf(b)*radius),q0=v3(p0.x,y+depth,p0.z),q1=v3(p1.x,y+depth,p1.z);V3 n=norm(v3(cosf(a)+cosf(b),0,sinf(a)+sinf(b)));quad(p0,p1,q1,q0,n);tri(v3(cx,y,cz),p1,p0,v3(0,-1,0));tri(v3(cx,y+depth,cz),q0,q1,v3(0,1,0));}
}
static Mat viewProjection(V3* eyeOut=0){float cx=BUILD_W*SUB*.5f+panX,cy=BUILD_H*SUB*.5f+panY;float dist=1000.0f/zoom;V3 target=v3(cx,cy,0);float cp=cosf(orbitPitch),sp=sinf(orbitPitch);V3 eye=v3(cx+sinf(orbitYaw)*cp*dist,cy-cosf(orbitYaw)*cp*dist,sp*dist+220.0f);if(eyeOut)*eyeOut=eye;Mat view=lookAt(eye,target,v3(0,0,1));Mat proj=perspective(0.72f,(float)viewW/(float)viewH,8.0f,6000.0f);return multiply(proj,view);}
static void submit(const Mat&vp,float r,float g,float b,float a=1.0f,GLenum mode=GL_TRIANGLES){
 if(mesh.empty()||!program)return;V3 eye;viewProjection(&eye);glUseProgram(program);glUniformMatrix4fv(mvpLoc,1,GL_FALSE,vp.m);glUniform4f(colorLoc,r,g,b,a);glUniform3f(lightLoc,-.45f,-.55f,1.0f);glUniform3f(eyeLoc,eye.x,eye.y,eye.z);glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),&mesh[0].p[0]);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),&mesh[0].n[0]);glDrawArrays(mode,0,(GLsizei)mesh.size());glDisableVertexAttribArray(0);glDisableVertexAttribArray(1);mesh.clear();
}
static void box(const Mat&vp,float x,float y,float z,float w,float d,float h,float r,float g,float b){cube(x,y,z,w,d,h);submit(vp,r,g,b);}
static void ringWheel(const Mat&vp,float cx,float cy,float cz,float radius,float depth,float r,float g,float b){
 cylinderY(cx,cy,cz,radius,depth,18);submit(vp,r,g,b);
 cylinderY(cx,cy,cz,radius*.68f,depth*1.04f,16);submit(vp,.12f,.16f,.19f);
 cylinderY(cx,cy-.6f,cz,radius*.28f,depth+1.2f,12);submit(vp,.68f,.73f,.76f);
}
static void drawPart3D(const PlacedPart&p,const PartDef&d,const Mat&vp,float t){
 float w=(p.rotation%2?d.height:d.width),h=(p.rotation%2?d.width:d.height),x=p.x,y=p.y;
 float z=3.0f,baseH=12.0f;std::string id=p.definitionId;
 bool frame=id.find("frame")!=std::string::npos||id.find("modular")!=std::string::npos;
 bool track=id.find("track")!=std::string::npos;
 bool wheel=id.find("wheel")!=std::string::npos||id.find("sprocket")!=std::string::npos||id.find("stabilizer")!=std::string::npos;
 bool armour=id.find("armour")!=std::string::npos||id.find("armor")!=std::string::npos||id.find("plate")!=std::string::npos||id.find("hull")!=std::string::npos||id.find("shield")!=std::string::npos;
 if(frame){float q=fmaxf(5.0f,fminf(w,h)*.10f);box(vp,x,y,z,w,q,baseH,.20f,.34f,.45f);box(vp,x,y+h-q,z,w,q,baseH,.24f,.40f,.51f);box(vp,x,y+q,z,q,h-2*q,baseH,.29f,.45f,.56f);box(vp,x+w-q,y+q,z,q,h-2*q,baseH,.29f,.45f,.56f);box(vp,x+q,y+h*.48f,z+baseH*.55f,w-2*q,5,4,.58f,.68f,.73f);}
 else if(track){box(vp,x+2,y+2,z,w-4,h-4,baseH*.65f,.055f,.07f,.085f);int n=std::max(5,(int)(w/30));for(int i=0;i<n;i++){float px=x+8+(w-16)*(i+.5f)/n;box(vp,px-3,y+2,z+baseH*.65f-1,6,h-4,4,.27f,.31f,.34f);}for(int side=0;side<2;side++)for(int i=0;i<3;i++){float px=x+w*(.22f+i*.28f);ringWheel(vp,px,y+(side? h-4:0),z+baseH*.32f,std::min(h*.20f,16.0f),5,.37f,.42f,.46f);}}
 else if(wheel){float rad=std::min(w,h)*.42f;ringWheel(vp,x+w*.5f,y+h*.5f,z+rad,rad,std::max(5.0f,std::min(w,h)*.12f),.35f,.40f,.44f);for(int i=0;i<8;i++){float a=2*PI*i/8;box(vp,x+w*.5f+cosf(a)*rad*.58f-2,y+h*.5f+sinf(a)*rad*.58f-2,z+rad*1.5f,4,4,3,.77f,.81f,.83f);}}
 else if(armour){float hh=baseH*1.5f;box(vp,x+2,y+2,z,w-4,h-4,hh,.28f,.36f,.44f);box(vp,x+6,y+6,z+hh,w-12,h-12,3,.47f,.56f,.63f);box(vp,x+w*.16f,y+h*.18f,z+hh+3,w*.68f,3,2,.72f,.79f,.82f);for(int i=0;i<4;i++)cylinderZ(x+w*(.18f+i*.21f),y+h*.5f,z+hh+3,2.2f,2,8);submit(vp,.83f,.69f,.34f);}
 else if(id.find("spring")!=std::string::npos||id.find("suspension")!=std::string::npos){box(vp,x+w*.12f,y+h*.42f,z,w*.76f,h*.16f,5,.28f,.33f,.37f);for(int i=0;i<8;i++)box(vp,x+w*(.18f+i*.085f),y+h*(i%2?.30f:.52f),z+5,w*.08f,h*.18f,5,.72f,.78f,.81f);}
 else if(id.find("engine")!=std::string::npos||id.find("motor")!=std::string::npos||id.find("battery")!=std::string::npos||id.find("generator")!=std::string::npos||id.find("fuel_tank")!=std::string::npos||id.find("power_core")!=std::string::npos){float hh=baseH*1.5f;box(vp,x+3,y+3,z,w-6,h-6,hh,.13f,.19f,.24f);box(vp,x+7,y+7,z+hh,w-14,h-14,5,id.find("battery")!=std::string::npos?.16f:.43f,id.find("battery")!=std::string::npos?.49f:.25f,id.find("battery")!=std::string::npos?.60f:.16f);for(int i=0;i<5;i++)box(vp,x+w*(.18f+i*.14f),y+h*.18f,z+hh+5,3,h*.64f,3,.72f,.79f,.82f);if(id.find("motor")!=std::string::npos)ringWheel(vp,x+w*.5f,y+h*.5f,z+hh+10,std::min(w,h)*.20f,5,.60f,.68f,.72f);}
 else if(id.find("fan")!=std::string::npos){cylinderZ(x+w*.5f,y+h*.5f,z,w*.24f,baseH,16);submit(vp,.12f,.20f,.25f);for(int i=0;i<5;i++){float a=t*1.2f+i*2*PI/5;box(vp,x+w*.5f+cosf(a)*w*.16f-3,y+h*.5f+sinf(a)*h*.16f-8,z+baseH,6,16,3,.58f,.72f,.77f);}cylinderZ(x+w*.5f,y+h*.5f,z+baseH,w*.07f,4,12);submit(vp,.85f,.89f,.91f);}
 else if(id.find("radar")!=std::string::npos||id.find("antenna")!=std::string::npos||id.find("scanner")!=std::string::npos){box(vp,x+w*.40f,y+h*.40f,z,w*.20f,h*.20f,baseH,.22f,.31f,.38f);box(vp,x+w*.48f,y+h*.48f,z+baseH,w*.04f,h*.04f,28,.72f,.78f,.81f);float a=t*.9f;cylinderZ(x+w*.5f,y+h*.5f,z+baseH+26,5,3,12);submit(vp,.30f,.86f,.92f);box(vp,x+w*.5f+cosf(a)*w*.25f-2,y+h*.5f+sinf(a)*h*.25f-2,z+baseH+28,4,4,3,.34f,.92f,.98f);}
 else if(id.find("flag")!=std::string::npos){box(vp,x+w*.46f,y+h*.46f,z,w*.06f,h*.06f,baseH+24,.65f,.70f,.73f);box(vp,x+w*.50f,y+h*.48f,z+baseH+16,w*.42f,h*.06f,10,.82f,.22f,.18f);}
 else if(id.find("light")!=std::string::npos||id.find("neon")!=std::string::npos){cylinderZ(x+w*.5f,y+h*.5f,z,w*.28f,baseH,16);submit(vp,.10f,.35f,.48f);cylinderZ(x+w*.5f,y+h*.5f,z+baseH,w*.19f,4,16);submit(vp,.34f,.82f,1.0f);}
 else {float hh=baseH*1.2f;box(vp,x+3,y+3,z,w-6,h-6,hh,.19f,.29f,.37f);box(vp,x+7,y+7,z+hh,w-14,h-14,3,.43f,.55f,.63f);}
 // Physical connector studs at the definition's socket positions.
 int sw=d.width,sh=d.height;for(const auto&s:d.sockets){int sx=s.x,sy=s.y;for(int k=0;k<(p.rotation%4);k++){int nx=sh-sy,ny=sx;sx=nx;sy=ny;int tmp=sw;sw=sh;sh=tmp;}cylinderZ(x+sx,y+sy,z+baseH+2,4.0f,3.0f,10);submit(vp,.90f,.69f,.27f);sw=(p.rotation%2?d.height:d.width);sh=(p.rotation%2?d.width:d.height);}
 if(p.instanceId==selectedId){box(vp,x-3,y-3,z+baseH+9,w+6,2,2,.10f,.85f,1.0f);box(vp,x-3,y+h+1,z+baseH+9,w+6,2,2,.10f,.85f,1.0f);box(vp,x-3,y,z+baseH+9,2,h,2,.10f,.85f,1.0f);box(vp,x+w+1,y,z+baseH+9,2,h,2,.10f,.85f,1.0f);}
}
static void drawFloor(const Mat&vp){
 // Matte floor and a restrained, finite workshop grid.
 cube(0,0,-9,BUILD_W*SUB,BUILD_H*SUB,8);submit(vp,.105f,.16f,.21f);
 mesh.clear();for(int x=0;x<=BUILD_W*SUB;x+=SUB){V3 a=v3(x,0,-.5f),b=v3(x,BUILD_H*SUB,-.5f);V3 n=v3(0,0,1);tri(a,b,add(b,v3(.6f,0,0)),n);tri(a,add(b,v3(.6f,0,0)),add(a,v3(.6f,0,0)),n);}for(int y=0;y<=BUILD_H*SUB;y+=SUB){V3 a=v3(0,y,-.4f),b=v3(BUILD_W*SUB,y,-.4f);tri(a,b,add(b,v3(0,.6f,0)),v3(0,0,1));tri(a,add(b,v3(0,.6f,0)),add(a,v3(0,.6f,0)),v3(0,0,1));}submit(vp,.23f,.34f,.42f);
}
static bool screenRay(float sx,float sy,V3* hit){Mat vp=viewProjection();Mat inv;if(!invert(vp,inv))return false;float nx=2*sx/(float)viewW-1,ny=1-2*sy/(float)viewH;auto unproject=[&](float z){float x=inv.m[0]*nx+inv.m[4]*ny+inv.m[8]*z+inv.m[12],y=inv.m[1]*nx+inv.m[5]*ny+inv.m[9]*z+inv.m[13],zz=inv.m[2]*nx+inv.m[6]*ny+inv.m[10]*z+inv.m[14],w=inv.m[3]*nx+inv.m[7]*ny+inv.m[11]*z+inv.m[15];return v3(x/w,y/w,zz/w);};V3 a=unproject(-1),b=unproject(1),d=sub(b,a);if(fabsf(d.z)<1e-5f)return false;float t=-a.z/d.z;if(t<0)return false;*hit=add(a,mul(d,t));return true;}

extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceCreated(JNIEnv*,jclass){init();glClearColor(.035f,.065f,.09f,1);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDisable(GL_CULL_FACE);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_surfaceChanged(JNIEnv*,jclass,jint w,jint h){viewW=w>0?w:1;viewH=h>0?h:1;glViewport(0,0,viewW,viewH);zoom=1.0f;panX=panY=0;}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_render(JNIEnv*,jclass){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);init();if(!program)return;Mat vp=viewProjection();drawFloor(vp);float t=nowSeconds();for(const auto&j:core.joints()){cylinderZ(j.position.x,j.position.y,12,5,3,10);submit(vp,1.0f,.72f,.20f);}for(const auto&p:core.parts()){const PartDef*d=core.getDefinition(p.definitionId);if(d)drawPart3D(p,*d,vp,t);}}
extern "C" JNIEXPORT jint JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_hitTest(JNIEnv*,jclass,jfloat sx,jfloat sy){V3 q;if(!screenRay(sx,sy,&q))return 0;for(auto it=core.parts().rbegin();it!=core.parts().rend();++it){const PartDef*d=core.getDefinition(it->definitionId);if(!d)continue;int w=it->rotation%2?d->height:d->width,h=it->rotation%2?d->width:d->height;if(q.x>=it->x&&q.y>=it->y&&q.x<it->x+w&&q.y<it->y+h){selectedId=it->instanceId;return (jint)it->instanceId;}}return 0;}
extern "C" JNIEXPORT jintArray JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_screenToGrid(JNIEnv*e,jclass,jfloat sx,jfloat sy){V3 q;int x=0,y=0;if(screenRay(sx,sy,&q)){x=(int)floorf(q.x);y=(int)floorf(q.y);}jint a[2]={x,y};jintArray out=e->NewIntArray(2);e->SetIntArrayRegion(out,0,2,a);return out;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_registerPart(JNIEnv*e,jclass,jstring s,jint w,jint h,jfloat m){const char*id=e->GetStringUTFChars(s,0);PartDef d;d.id=id;d.width=w*SUB;d.height=h*SUB;d.mass=m;d.sockets={{d.width/2,0,UP},{d.width,d.height/2,RIGHT},{d.width/2,d.height,DOWN},{0,d.height/2,LEFT}};bool ok=core.registerPart(d);e->ReleaseStringUTFChars(s,id);return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jint JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_place(JNIEnv*e,jclass,jstring s,jint x,jint y){const char*id=e->GetStringUTFChars(s,0);const PartDef*d=core.getDefinition(id);bool inside=d&&x>=0&&y>=0&&x+d->width<=BUILD_W*SUB&&y+d->height<=BUILD_H*SUB;uint32_t out=0;bool ok=inside&&core.place(id,x,y,&out);e->ReleaseStringUTFChars(s,id);return ok?(jint)out:0;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_move(JNIEnv*,jclass,jint id,jint x,jint y){for(const auto&p:core.parts())if(p.instanceId==(uint32_t)id){const PartDef*d=core.getDefinition(p.definitionId);int w=d?(p.rotation%2?d->height:d->width):0,h=d?(p.rotation%2?d->width:d->height):0;if(!d||x<0||y<0||x+w>BUILD_W*SUB||y+h>BUILD_H*SUB)return JNI_FALSE;return core.movePart((uint32_t)id,x,y)?JNI_TRUE:JNI_FALSE;}return JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_rotate(JNIEnv*,jclass,jint id,jint r){for(const auto&p:core.parts())if(p.instanceId==(uint32_t)id){const PartDef*d=core.getDefinition(p.definitionId);if(!d)return JNI_FALSE;int rot=((p.rotation+r)%4+4)%4,w=rot%2?d->height:d->width,h=rot%2?d->width:d->height;if(p.x<0||p.y<0||p.x+w>BUILD_W*SUB||p.y+h>BUILD_H*SUB)return JNI_FALSE;return core.rotatePart((uint32_t)id,r)?JNI_TRUE:JNI_FALSE;}return JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_remove(JNIEnv*,jclass,jint id){bool ok=core.removePart((uint32_t)id);if(ok&&selectedId==(uint32_t)id)selectedId=0;return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jstring JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_stats(JNIEnv*e,jclass){BuildStats s=core.stats();char b[220];std::snprintf(b,sizeof(b),R"({"mass":%.2f,"centerX":%.2f,"centerY":%.2f,"parts":%d,"groups":%d,"joints":%d})",s.totalMass,s.centerX/SUB,s.centerY/SUB,s.partCount,s.connectedGroups,s.jointCount);return e->NewStringUTF(b);}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_panZoom(JNIEnv*,jclass,jfloat dx,jfloat dy,jfloat z){panX+=dx;panY+=dy;if(z>.2f&&z<4)zoom=z;}
extern "C" JNIEXPORT void JNICALL Java_com_mdaliff_tankbuilder_NativeBuilder_gestureTransform(JNIEnv*,jclass,jfloat dx,jfloat dy,jfloat factor){if(factor>.01f&&factor<100.0f)zoom=std::max(.45f,std::min(2.6f,zoom*factor));panX-=dx/zoom;panY-=dy/zoom;}
