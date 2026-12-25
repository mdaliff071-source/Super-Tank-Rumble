#include "BuilderCore.h"
#include <algorithm>
#include <set>

#include <cmath>
#include <string>
using namespace builder;
namespace {
struct P2 { float x,y; };
static std::vector<P2> collisionPolygon(const PartDef& d,int x,int y,int rotation){
 std::vector<P2> p; const std::string& id=d.id;
 bool wheel=id.find("wheel")!=std::string::npos||id.find("sprocket")!=std::string::npos;
 bool panel=id.find("armour")!=std::string::npos||id.find("armor")!=std::string::npos||id.find("plate")!=std::string::npos||id.find("hull")!=std::string::npos||id.find("shield")!=std::string::npos;
 if(wheel){float r=std::min(d.width,d.height)*.46f,cx=d.width*.5f,cy=d.height*.5f;for(int i=0;i<16;i++){float a=6.28318530718f*i/16;p.push_back({cx+std::cos(a)*r,cy+std::sin(a)*r});}}
 else if(panel){float q=std::min(d.width,d.height)*.14f;p={{q,0},{(float)d.width-q,0},{(float)d.width,q},{(float)d.width,(float)d.height-q},{(float)d.width-q,(float)d.height},{q,(float)d.height},{0,(float)d.height-q},{0,q}};}
 else {float q=std::min(d.width,d.height)*.06f;p={{q,0},{(float)d.width-q,0},{(float)d.width,q},{(float)d.width,(float)d.height-q},{(float)d.width-q,(float)d.height},{q,(float)d.height},{0,(float)d.height-q},{0,q}};}
 for(auto& v:p){P2 a=v;switch(((rotation%4)+4)%4){case 1:v={float(d.height)-a.y,a.x};break;case 2:v={float(d.width)-a.x,float(d.height)-a.y};break;case 3:v={a.y,float(d.width)-a.x};break;default:break;}v.x+=x;v.y+=y;}
 return p;
}
static bool separatedOnAxes(const std::vector<P2>& a,const std::vector<P2>& b){
 for(size_t i=0;i<a.size();++i){P2 p=a[i],q=a[(i+1)%a.size()];float ax=-(q.y-p.y),ay=q.x-p.x;float amin=1e30f,amax=-1e30f,bmin=1e30f,bmax=-1e30f;
  for(const auto& v:a){float d=v.x*ax+v.y*ay;amin=std::min(amin,d);amax=std::max(amax,d);}
  for(const auto& v:b){float d=v.x*ax+v.y*ay;bmin=std::min(bmin,d);bmax=std::max(bmax,d);}
  if(amax<=bmin+0.001f||bmax<=amin+0.001f)return true;
 }return false;
}
static bool polygonsOverlap(const std::vector<P2>& a,const std::vector<P2>& b){return !separatedOnAxes(a,b)&&!separatedOnAxes(b,a);}
}
namespace builder {
static int mod360(int n){n%=360;return n<0?n+360:n;}
static Vec2i rotateBoundary(int x,int y,int w,int h,int degrees){
 const float a=degrees*3.14159265358979323846f/180.0f,c=std::cos(a),s=std::sin(a);
 const float cx=w*.5f,cy=h*.5f,dx=x-cx,dy=y-cy;
 return Vec2i{(int)std::lround(cx+dx*c-dy*s),(int)std::lround(cy+dx*s+dy*c)};
}
static float directionDegrees(Direction d){switch(d){case UP:return -90.f;case RIGHT:return 0.f;case DOWN:return 90.f;default:return 180.f;}}
static bool oppositeDirections(Direction a,int ra,Direction b,int rb){
 float diff=std::fmod(directionDegrees(a)+ra-directionDegrees(b)-rb+540.f,360.f)-180.f;
 return std::fabs(std::fabs(diff)-180.f)<35.f;
}
const PartDef* BuilderCore::getDefinition(const std::string& id)const{for(const auto& d:definitions_)if(d.id==id)return &d;return 0;}
int BuilderCore::widthAt(const PartDef& d,int r)const{(void)r;return d.width;}
int BuilderCore::heightAt(const PartDef& d,int r)const{(void)r;return d.height;}
bool BuilderCore::registerPart(const PartDef& d){
 if(d.id.empty()||d.width<1||d.height<1||d.mass<0||getDefinition(d.id))return false;
 for(const auto& s:d.sockets){if(s.x<0||s.x>d.width||s.y<0||s.y>d.height)return false;
  if(s.direction<UP||s.direction>LEFT)return false;
  const bool onBoundary=s.x==0||s.x==d.width||s.y==0||s.y==d.height;
  if(onBoundary){
   const bool facesOutward=(s.x==0&&s.direction==LEFT)||(s.x==d.width&&s.direction==RIGHT)||(s.y==0&&s.direction==UP)||(s.y==d.height&&s.direction==DOWN);
   if(!facesOutward)return false;
  }}
 definitions_.push_back(d);return true;
}
bool BuilderCore::canPlace(const std::string& id,int x,int y,uint32_t ignore,int rotation)const{
 const PartDef* d=getDefinition(id);if(!d)return false;
 // Layered modules may overlap or sit inside another module; the build-room
 // boundary is enforced by the Android adapter, not by the overlap test.
 (void)x;(void)y;(void)ignore;(void)rotation;
 return d!=nullptr;
}
bool BuilderCore::place(const std::string& id,int x,int y,uint32_t* out){if(!canPlace(id,x,y))return false;PlacedPart p{nextId_++,id,x,y,0};parts_.push_back(p);if(out)*out=p.instanceId;rebuildJoints();return true;}
bool BuilderCore::movePart(uint32_t id,int x,int y){for(auto& p:parts_)if(p.instanceId==id){if(!canPlace(p.definitionId,x,y,id,p.rotation))return false;p.x=x;p.y=y;rebuildJoints();return true;}return false;}
bool BuilderCore::rotatePart(uint32_t id,int turns){for(auto& p:parts_)if(p.instanceId==id){const PartDef* d=getDefinition(p.definitionId);if(!d)return false;int r=mod360(p.rotation+turns);
 // Rotation may preserve intentional layered/embedded module overlap.
 p.rotation=r;rebuildJoints();return true;}return false;}
bool BuilderCore::removePart(uint32_t id){auto it=std::remove_if(parts_.begin(),parts_.end(),[id](const PlacedPart& p){return p.instanceId==id;});if(it==parts_.end())return false;parts_.erase(it,parts_.end());rebuildJoints();return true;}
void BuilderCore::rebuildJoints(){std::vector<Joint> previous=joints_;joints_.clear();for(size_t i=0;i<parts_.size();++i){const PartDef* a=getDefinition(parts_[i].definitionId);if(!a)continue;
 for(size_t j=i+1;j<parts_.size();++j){const PartDef* b=getDefinition(parts_[j].definitionId);if(!b)continue;
  for(const auto& sa:a->sockets){Vec2i ra=rotateBoundary(sa.x,sa.y,a->width,a->height,parts_[i].rotation);Vec2i wa{parts_[i].x+ra.x,parts_[i].y+ra.y};Direction da=sa.direction;
   for(const auto& sb:b->sockets){Vec2i rb=rotateBoundary(sb.x,sb.y,b->width,b->height,parts_[j].rotation);Vec2i wb{parts_[j].x+rb.x,parts_[j].y+rb.y};Direction db=sb.direction;
    int dx=wa.x-wb.x,dy=wa.y-wb.y;
    int socketTolerance=std::min(12,std::min(std::min(a->width,a->height),std::min(b->width,b->height))/4);
    if(dx*dx+dy*dy<=socketTolerance*socketTolerance&&oppositeDirections(da,parts_[i].rotation,db,parts_[j].rotation)){
     Vec2i jointPos{(wa.x+wb.x)/2,(wa.y+wb.y)/2};bool strong=true;
     for(const auto& old:previous)if(old.a==parts_[i].instanceId&&old.b==parts_[j].instanceId){
      int ox=old.position.x-jointPos.x,oy=old.position.y-jointPos.y;
      if(ox*ox+oy*oy<=16*16)strong=old.strong;
     }
     bool duplicate=false;for(const auto& old:joints_)if(old.a==parts_[i].instanceId&&old.b==parts_[j].instanceId&&old.position.x==jointPos.x&&old.position.y==jointPos.y)duplicate=true;
     if(!duplicate)joints_.push_back(Joint{parts_[i].instanceId,parts_[j].instanceId,jointPos,strong});
    }}}}}}
bool BuilderCore::setJointStateAt(int x,int y,bool strong,int hitRadius){
 int limit=std::max(12,hitRadius),limit2=limit*limit;
 Joint* nearest=nullptr;int best=limit2+1;
 for(auto& j:joints_){int dx=j.position.x-x,dy=j.position.y-y,d=dx*dx+dy*dy;if(d<=limit2&&d<best){best=d;nearest=&j;}}
 if(nearest){nearest->strong=strong;return true;}
 // A hammer strike can finish a close-but-not-perfect socket alignment.
 for(size_t i=0;i<parts_.size();++i){const PartDef* a=getDefinition(parts_[i].definitionId);if(!a)continue;
  for(size_t k=i+1;k<parts_.size();++k){const PartDef* b=getDefinition(parts_[k].definitionId);if(!b)continue;
   for(const auto& sa:a->sockets){Vec2i ra=rotateBoundary(sa.x,sa.y,a->width,a->height,parts_[i].rotation);Vec2i wa{parts_[i].x+ra.x,parts_[i].y+ra.y};Direction da=sa.direction;
    for(const auto& sb:b->sockets){if(!oppositeDirections(da,parts_[i].rotation,sb.direction,parts_[k].rotation))continue;
     Vec2i rb=rotateBoundary(sb.x,sb.y,b->width,b->height,parts_[k].rotation);Vec2i wb{parts_[k].x+rb.x,parts_[k].y+rb.y};
     int sx=wa.x-wb.x,sy=wa.y-wb.y;int socketTolerance=std::min(12,std::min(std::min(a->width,a->height),std::min(b->width,b->height))/4);if(sx*sx+sy*sy>socketTolerance*socketTolerance)continue;
     Vec2i pos{(wa.x+wb.x)/2,(wa.y+wb.y)/2};int hx=pos.x-x,hy=pos.y-y;
     if(hx*hx+hy*hy<=limit2){joints_.push_back(Joint{parts_[i].instanceId,parts_[k].instanceId,pos,strong});return true;}
    }
   }
  }
 }
 return false;
}
BuildStats BuilderCore::stats()const{BuildStats s{0,0,0,(int)parts_.size(),0,(int)joints_.size()};float wx=0,wy=0;
 for(const auto& p:parts_){const PartDef* d=getDefinition(p.definitionId);if(!d)continue;float m=d->mass;s.totalMass+=m;wx+=(p.x+widthAt(*d,p.rotation)*.5f)*m;wy+=(p.y+heightAt(*d,p.rotation)*.5f)*m;}
 if(s.totalMass>0){s.centerX=wx/s.totalMass;s.centerY=wy/s.totalMass;}std::set<uint32_t> seen;
 for(const auto& p:parts_)if(!seen.count(p.instanceId)){++s.connectedGroups;std::vector<uint32_t> todo(1,p.instanceId);while(!todo.empty()){uint32_t n=todo.back();todo.pop_back();if(!seen.insert(n).second)continue;for(const auto& j:joints_){if(j.a==n)todo.push_back(j.b);else if(j.b==n)todo.push_back(j.a);}}}return s;}
void BuilderCore::clear(){parts_.clear();joints_.clear();nextId_=1;}
}