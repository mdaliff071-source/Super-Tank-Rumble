extends Node2D

# Sprite-only part renderer. Four visible mechanical joint locks are drawn
# over every PNG part; the PNG artwork itself is unchanged.
export(String) var part_kind = "armor_green"
export(String) var part_label = "Green Armor"
var sockets = []
var hit_radius = 58.0
var sprite = null
var motion_speed = 0.0
var elapsed = 0.0
var base_sprite_scale = Vector2.ONE
var joint_half_size = Vector2(42, 27)
var collision_polygons = []
var visible_socket_indices = []
export(bool) var show_collision_outline = false

const TEXTURES = {
    "armor_green":"res://assets/parts/armor_green.png",
    "frame_hull":"res://assets/parts/frame_hull.png",
    "armor_blue":"res://assets/parts/armor_plate_blue.png",
    "armor_yellow":"res://assets/parts/armor_yellow.png",
    "armor_red":"res://assets/parts/armor_red.png",
    "power_module":"res://assets/parts/battery_module.png",
    "engine":"res://assets/parts/engine_module.png",
    "energy_cell":"res://assets/parts/energy_cell.png",
    "wheel_large":"res://assets/parts/wheel_center_pivot.png",
    "wheel_small":"res://assets/parts/wheel_small.png",
    "track_unit":"res://assets/parts/track_unit.png",
    "suspension_spring":"res://assets/parts/suspension_spring.png",
    "joint_hub":"res://assets/parts/joint_hub.png",
    "hinge_arm":"res://assets/parts/hinge_arm.png",
    "exhaust_module":"res://assets/parts/exhaust_module.png",
    "radar_dome":"res://assets/parts/sensor_dome.png"
}
const TARGET_SIZES = {
    # Armor panels: wide, matching their actual horizontal artwork.
    "armor_green":Vector2(156,104), "armor_blue":Vector2(156,104),
    "frame_hull":Vector2(170,112),
    "armor_yellow":Vector2(156,104), "armor_red":Vector2(156,104),
    # Upper assembly and modules.
    "power_module":Vector2(128,92),
    "engine":Vector2(144,96), "energy_cell":Vector2(94,94),
    # Running gear: circular wheels stay square; track remains wide.
    "wheel_large":Vector2(88,88), "wheel_small":Vector2(72,72),
    "track_unit":Vector2(170,94), "suspension_spring":Vector2(112,70),
    # Mechanical connectors and equipment.
    "joint_hub":Vector2(118,68), "hinge_arm":Vector2(108,94),
    "exhaust_module":Vector2(140,82), "radar_dome":Vector2(100,100)
}

func configure(kind, label):
    if kind == "wheel": kind = "wheel_large"
    elif kind == "white_armour": kind = "armor_blue"
    elif kind == "yellow_armour": kind = "armor_yellow"
    elif kind == "frame": kind = "frame_hull"
    elif kind == "spring": kind = "suspension_spring"
    elif kind == "track": kind = "track_unit"
    elif kind == "battery": kind = "energy_cell"
    elif kind == "connector": kind = "joint_hub"
    part_kind = kind
    part_label = label
    _rebuild()

func _ready():
    _rebuild()

func _rebuild():
    for child in get_children():
        remove_child(child)
        child.queue_free()
    sockets.clear()
    sprite = Sprite.new()
    var path = TEXTURES.get(part_kind, TEXTURES["armor_green"])
    var texture = load(path)
    if texture == null:
        push_error("Missing PNG asset: " + path + " (copy sprite pack to godot3/assets/parts/)")
        return
    # Crop transparent padding at runtime without changing or regenerating the PNG.
    # This prevents large empty margins from shrinking the visible artwork.
    var image = texture.get_data()
    var visible_texture = texture
    var tex_size = texture.get_size()
    if image != null:
        image.lock()
        var used_rect = image.get_used_rect()
        image.unlock()
        if used_rect.size.x > 0 and used_rect.size.y > 0:
            var atlas = AtlasTexture.new()
            atlas.atlas = texture
            atlas.region = used_rect
            visible_texture = atlas
            tex_size = used_rect.size
    sprite.texture = visible_texture
    sprite.centered = true
    var target = TARGET_SIZES.get(part_kind, Vector2(110,72))
    var factor = min(target.x / tex_size.x, target.y / tex_size.y)
    sprite.scale = Vector2(factor, factor)
    base_sprite_scale = sprite.scale
    add_child(sprite)
    hit_radius = max(target.x, target.y) * 0.55
    joint_half_size = target * 0.36
    # Four universal corner sockets: top-left, top-right, bottom-left, bottom-right.
    sockets = [
        Vector2(-joint_half_size.x, -joint_half_size.y),
        Vector2(joint_half_size.x, -joint_half_size.y),
        Vector2(-joint_half_size.x, joint_half_size.y),
        Vector2(joint_half_size.x, joint_half_size.y)
    ]
    collision_polygons = _build_collision_polygons()
    update()

func _draw():
    if show_collision_outline:
        for polygon in collision_polygons:
            if polygon.size() >= 3:
                var outline = PoolVector2Array(polygon)
                outline.append(polygon[0])
                draw_polyline(outline, Color(1.0, 0.12, 0.12, 1.0), 2.0, true)
    # Metallic rim + dark recessed center + small cross slot make each lock readable.
    for socket_index in visible_socket_indices:
        if socket_index < 0 or socket_index >= sockets.size():
            continue
        var point = sockets[socket_index]
        draw_circle(point, 7.0, Color("#273b48"))
        draw_circle(point, 5.4, Color("#b8c9d1"))
        draw_circle(point, 3.2, Color("#344b58"))
        draw_line(point + Vector2(-2.0, 0), point + Vector2(2.0, 0), Color("#dce7eb"), 1.2)
        draw_line(point + Vector2(0, -2.0), point + Vector2(0, 2.0), Color("#dce7eb"), 1.2)
    # Moving tread marks make the track belt visibly animate while driving.
    if part_kind == "track_unit" and abs(motion_speed) > 0.01:
        var phase = fposmod(elapsed * motion_speed * 3.0, 16.0)
        for i in range(11):
            var x = -76.0 + float(i) * 16.0 + phase
            draw_line(Vector2(x, -39), Vector2(x + 7, -35), Color("#d6dde0"), 2.0)
            draw_line(Vector2(x, 39), Vector2(x + 7, 35), Color("#d6dde0"), 2.0)

func set_motion_speed(speed):
    motion_speed = speed

func _process(delta):
    elapsed += delta
    if sprite == null:
        return
    if part_kind == "wheel_large" or part_kind == "wheel_small":
        sprite.rotation += motion_speed * delta
    elif part_kind == "engine" and abs(motion_speed) > 0.01:
        sprite.position.y = sin(elapsed * 24.0) * 0.8
    elif part_kind == "suspension_spring":
        # Suspension compresses and rebounds while the vehicle is moving.
        # Keep X scale fixed so the spring does not become wider/narrower.
        var travel = clamp(abs(motion_speed) / 8.0, 0.0, 1.0)
        var bounce = sin(elapsed * 18.0) * travel
        sprite.scale = Vector2(base_sprite_scale.x, base_sprite_scale.y * (1.0 - bounce * 0.085))
        sprite.position.y = bounce * 2.4
    elif part_kind == "track_unit":
        update()

# Build collision polygons from the PNG alpha silhouette.
# Each returned polygon is scaled into this Part node's local coordinates.
func get_collision_polygons():
    return collision_polygons

func _build_collision_polygons():
    var result = []
    var texture_path = TEXTURES.get(part_kind, TEXTURES["armor_green"])
    var source_texture = load(texture_path)
    if source_texture == null:
        return result
    var source_image = source_texture.get_data()
    if source_image == null:
        return result

    source_image.lock()
    var used_rect = source_image.get_used_rect()
    var bitmap = BitMap.new()
    bitmap.create_from_image_alpha(source_image, 0.05)
    source_image.unlock()
    if used_rect.size.x <= 0 or used_rect.size.y <= 0:
        return result
    var source_polygons = bitmap.opaque_to_polygons(Rect2(used_rect.position, used_rect.size), 1.0)
    var target = TARGET_SIZES.get(part_kind, Vector2(110,72))
    var factor = min(target.x / used_rect.size.x, target.y / used_rect.size.y)
    var center = used_rect.position + used_rect.size * 0.5

    for source_polygon in source_polygons:
        if source_polygon.size() < 3:
            continue
        var local_polygon = PoolVector2Array()
        for point in source_polygon:
            local_polygon.append((point - center) * factor)
        result.append(local_polygon)

    if result.empty():
        result.append(PoolVector2Array([
            Vector2(-target.x * 0.5, -target.y * 0.5),
            Vector2(target.x * 0.5, -target.y * 0.5),
            Vector2(target.x * 0.5, target.y * 0.5),
            Vector2(-target.x * 0.5, target.y * 0.5)
        ]))
    return result

func get_world_sockets():
    var out = []
    for point in sockets:
        out.append(to_global(point))
    return out
