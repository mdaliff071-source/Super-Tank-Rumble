extends Node2D

# Sprite-only part renderer. PNG assets live in res://assets/parts/.
export(String) var part_kind = "armor_green"
export(String) var part_label = "Green Armor"
var sockets = []
var hit_radius = 58.0
var sprite = null
var motion_speed = 0.0
var elapsed = 0.0
var base_sprite_scale = Vector2.ONE

const TEXTURES = {
    "armor_green":"res://assets/parts/armor_green.png",
    "armor_blue":"res://assets/parts/armor_blue.png",
    "armor_yellow":"res://assets/parts/armor_yellow.png",
    "armor_red":"res://assets/parts/armor_red.png",
    "turret_shell":"res://assets/parts/turret_shell.png",
    "power_module":"res://assets/parts/power_module.png",
    "engine":"res://assets/parts/engine.png",
    "energy_cell":"res://assets/parts/energy_cell.png",
    "wheel_large":"res://assets/parts/wheel_large.png",
    "wheel_small":"res://assets/parts/wheel_small.png",
    "track_unit":"res://assets/parts/track_unit.png",
    "suspension_spring":"res://assets/parts/suspension_spring.png",
    "joint_hub":"res://assets/parts/joint_hub.png",
    "hinge_arm":"res://assets/parts/hinge_arm.png",
    "exhaust_module":"res://assets/parts/exhaust_module.png",
    "radar_dome":"res://assets/parts/radar_dome.png"
}
const TARGET_SIZES = {
    "armor_green":Vector2(120,78), "armor_blue":Vector2(120,78),
    "armor_yellow":Vector2(120,78), "armor_red":Vector2(120,78),
    "turret_shell":Vector2(112,82), "power_module":Vector2(112,78),
    "engine":Vector2(112,82), "energy_cell":Vector2(82,82),
    "wheel_large":Vector2(66,66), "wheel_small":Vector2(58,58),
    "track_unit":Vector2(130,76), "suspension_spring":Vector2(94,68),
    "joint_hub":Vector2(92,54), "hinge_arm":Vector2(90,76),
    "exhaust_module":Vector2(112,68), "radar_dome":Vector2(78,78)
}

func configure(kind, label):
    if kind == "wheel": kind = "wheel_large"
    elif kind == "white_armour": kind = "armor_blue"
    elif kind == "yellow_armour": kind = "armor_yellow"
    elif kind == "frame": kind = "armor_green"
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
    sprite.texture = texture
    sprite.centered = true
    var target = TARGET_SIZES.get(part_kind, Vector2(110,72))
    var tex_size = texture.get_size()
    var factor = min(target.x / tex_size.x, target.y / tex_size.y)
    sprite.scale = Vector2(factor, factor)
    base_sprite_scale = sprite.scale
    add_child(sprite)
    hit_radius = max(target.x, target.y) * 0.55
    if part_kind == "wheel_large" or part_kind == "wheel_small":
        sockets = [Vector2.ZERO]
        hit_radius = target.x * 0.55
    else:
        sockets = [Vector2(-target.x * 0.42,0), Vector2(target.x * 0.42,0)]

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
        sprite.scale = Vector2(base_sprite_scale.x, base_sprite_scale.y * (1.0 + sin(elapsed * 13.0) * 0.035))

func get_world_sockets():
    var out = []
    for point in sockets:
        out.append(to_global(point))
    return out
