#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace builder {
struct Vec2i { int x; int y; };
enum Direction { UP=0, RIGHT=1, DOWN=2, LEFT=3 };
// Socket coordinates may be on an outer edge or at an interior mounting point.
struct Socket { int x; int y; Direction direction; };
struct PartDef { std::string id; int width; int height; float mass; std::vector<Socket> sockets; };
struct PlacedPart { uint32_t instanceId; std::string definitionId; int x; int y; int rotation; // degrees, 0..359
};
struct Joint { uint32_t a; uint32_t b; Vec2i position; bool strong; };
struct BuildStats { float totalMass; float centerX; float centerY; int partCount; int connectedGroups; int jointCount; };
class BuilderCore {
public:
 bool registerPart(const PartDef& def);
 bool place(const std::string& definitionId,int x,int y,uint32_t* outId=0);
 bool movePart(uint32_t instanceId,int x,int y);
 bool rotatePart(uint32_t instanceId,int degrees);
 bool removePart(uint32_t instanceId);
 bool canPlace(const std::string& definitionId,int x,int y,uint32_t ignoreId=0,int degrees=0) const;
 const std::vector<PlacedPart>& parts() const { return parts_; }
 const std::vector<Joint>& joints() const { return joints_; }
 const PartDef* getDefinition(const std::string& id) const;
 bool setJointStateAt(int x,int y,bool strong,int hitRadius=12);
 BuildStats stats() const;
 void clear();
private:
 int widthAt(const PartDef& d,int rotation) const;
 int heightAt(const PartDef& d,int rotation) const;
 void rebuildJoints();
 std::vector<PartDef> definitions_;
 std::vector<PlacedPart> parts_;
 std::vector<Joint> joints_;
 uint32_t nextId_=1;
};
}