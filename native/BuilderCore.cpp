#include "BuilderCore.h"
#include <algorithm>
#include <cmath>

namespace builder {
static int mod4(int n) { n %= 4; return n < 0 ? n + 4 : n; }
static Vec2i rotatePoint(int x, int y, int w, int h, int turns) {
    switch (mod4(turns)) {
        case 1: return Vec2i{h - 1 - y, x};
        case 2: return Vec2i{w - 1 - x, h - 1 - y};
        case 3: return Vec2i{y, w - 1 - x};
        default: return Vec2i{x, y};
    }
}
static Direction rotateDirection(Direction d, int turns) {
    return static_cast<Direction>(mod4(static_cast<int>(d) + turns));
}
bool BuilderCore::registerPart(const PartDef& def) {
    if (def.id.empty() || def.width < 1 || def.height < 1 || def.mass < 0.0f) return false;
    for (const auto& item : definitions_) if (item.id == def.id) return false;
    definitions_.push_back(def);
    return true;
}
const PartDef* BuilderCore::definition(const std::string& id) const {
    for (const auto& d : definitions_) if (d.id == id) return &d;
    return 0;
}
const PlacedPart* BuilderCore::placed(uint32_t id) const {
    for (const auto& p : parts_) if (p.instanceId == id) return &p;
    return 0;
}
bool BuilderCore::canPlace(const std::string& id, int x, int y, uint32_t ignoreId) const {
    const PartDef* d = definition(id);
    if (!d) return false;
    for (const auto& p : parts_) {
        if (p.instanceId == ignoreId) continue;
        const PartDef* other = definition(p.definitionId);
        if (!other) continue;
        int pw = (p.rotation % 2) ? other->height : other->width;
        int ph = (p.rotation % 2) ? other->width : other->height;
        if (x < p.x + pw && x + d->width > p.x &&
            y < p.y + ph && y + d->height > p.y) return false;
    }
    return true;
}
bool BuilderCore::place(const std::string& id, int x, int y, uint32_t* outId) {
    if (!canPlace(id, x, y)) return false;
    PlacedPart p{nextId_++, id, x, y, 0};
    parts_.push_back(p);
    if (outId) *outId = p.instanceId;
    rebuildJoints();
    return true;
}
bool BuilderCore::movePart(uint32_t id, int x, int y) {
    PlacedPart* target = 0;
    for (auto& p : parts_) if (p.instanceId == id) { target = &p; break; }
    if (!target || !canPlace(target->definitionId, x, y, id)) return false;
    target->x = x; target->y = y; rebuildJoints(); return true;
}
bool BuilderCore::rotatePart(uint32_t id, int turns) {
    PlacedPart* target = 0;
    for (auto& p : parts_) if (p.instanceId == id) { target = &p; break; }
    if (!target) return false;
    const PartDef* d = definition(target->definitionId);
    if (!d) return false;
    int next = mod4(target->rotation + turns);
    int w = (next % 2) ? d->height : d->width;
    int h = (next % 2) ? d->width : d->height;
    for (const auto& p : parts_) {
        if (p.instanceId == id) continue;
        const PartDef* other = definition(p.definitionId);
        int ow = (p.rotation % 2) ? other->height : other->width;
        int oh = (p.rotation % 2) ? other->width : other->height;
        if (target->x < p.x + ow && target->x + w > p.x &&
            target->y < p.y + oh && target->y + h > p.y) return false;
    }
    target->rotation = next; rebuildJoints(); return true;
}
bool BuilderCore::removePart(uint32_t id) {
    auto it = std::remove_if(parts_.begin(), parts_.end(), [id](const PlacedPart& p){ return p.instanceId == id; });
    if (it == parts_.end()) return false;
    parts_.erase(it, parts_.end()); rebuildJoints(); return true;
}
void BuilderCore::rebuildJoints() {
    joints_.clear();
    for (size_t i=0; i<parts_.size(); ++i) {
        const PartDef* a = definition(parts_[i].definitionId); if (!a) continue;
        for (size_t j=i+1; j<parts_.size(); ++j) {
            const PartDef* b = definition(parts_[j].definitionId); if (!b) continue;
            for (const auto& sa : a->sockets) {
                Vec2i ra = rotatePoint(sa.x, sa.y, a->width, a->height, parts_[i].rotation);
                Vec2i wa{parts_[i].x + ra.x, parts_[i].y + ra.y};
                Direction da = rotateDirection(sa.direction, parts_[i].rotation);
                for (const auto& sb : b->sockets) {
                    Vec2i rb = rotatePoint(sb.x, sb.y, b->width, b->height, parts_[j].rotation);
                    Vec2i wb{parts_[j].x + rb.x, parts_[j].y + rb.y};
                    Direction db = rotateDirection(sb.direction, parts_[j].rotation);
                    if (wa.x == wb.x && wa.y == wb.y && mod4((int)da - (int)db) == 2) {
                        joints_.push_back(Joint{parts_[i].instanceId, parts_[j].instanceId, wa});
                    }
                }
            }
        }
    }
}
BuildStats BuilderCore::stats() const {
    BuildStats s{0.0f, 0.0f, 0.0f, (int)parts_.size(), 0};
    float weightedX=0.0f, weightedY=0.0f;
    for (const auto& p : parts_) {
        const PartDef* d = definition(p.definitionId); if (!d) continue;
        float m=d->mass; s.totalMass += m;
        weightedX += (p.x + d->width*0.5f)*m;
        weightedY += (p.y + d->height*0.5f)*m;
    }
    if (s.totalMass > 0.0f) { s.centerX=weightedX/s.totalMass; s.centerY=weightedY/s.totalMass; }
    std::vector<uint32_t> visited;
    for (const auto& p : parts_) {
        if (std::find(visited.begin(), visited.end(), p.instanceId) != visited.end()) continue;
        ++s.connectedGroups;
        std::vector<uint32_t> stack(1, p.instanceId);
        while (!stack.empty()) {
            uint32_t current=stack.back(); stack.pop_back();
            if (std::find(visited.begin(), visited.end(), current) != visited.end()) continue;
            visited.push_back(current);
            for (const auto& j : joints_) {
                if (j.a==current) stack.push_back(j.b);
                else if (j.b==current) stack.push_back(j.a);
            }
        }
    }
    return s;
}
void BuilderCore::clear() { parts_.clear(); joints_.clear(); nextId_=1; }
}
