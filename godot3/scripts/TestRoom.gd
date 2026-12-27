extends Node2D
var vehicle
var drive_axis = 0.0
var cloud_offset = 0.0
var wheel_nodes = []
var part_bodies = []
var part_visuals = []
var wheel_indices = []
var jointed_indices = {}

func _ready():
    _make_world()
    _spawn_saved_build()
    _make_ui()
    set_process(true)

func _draw():
    draw_rect(Rect2(Vector2.ZERO,Vector2(960,540)),Color("#72c9f5"),true)
    draw_rect(Rect2(0,0,960,365),Color("#8cdbfa"),true)
    for i in range(4):
        var x = fposmod(i*270.0-cloud_offset*0.25,1100.0)-70.0
        _draw_cloud(Vector2(x,95+i%2*75),1.0)
    draw_rect(Rect2(0,432,960,108),Color("#7c9b45"),true)
    draw_rect(Rect2(0,432,960,18),Color("#b4d66b"),true)
    draw_line(Vector2(0,432),Vector2(960,432),Color("#e0f4a0"),4)
    for x in range(0,960,44):
        draw_line(Vector2(x,454),Vector2(x+22,540),Color(0.30,0.48,0.22,0.45),2)
    draw_rect(Rect2(0,0,960,58),Color("#236c9c"),true)

func _draw_cloud(pos,scale_value):
    var c = Color(1,1,1,0.92)
    draw_circle(pos,20*scale_value,c)
    draw_circle(pos+Vector2(22,-10)*scale_value,25*scale_value,c)
    draw_circle(pos+Vector2(49,0)*scale_value,19*scale_value,c)
    draw_rect(Rect2(pos+Vector2(0,-1)*scale_value,Vector2(49,20)*scale_value),c,true)

func _make_world():
    var ground = $World/Ground
    ground.position = Vector2(480,452)
    var shape = $World/Ground/CollisionShape2D
    var rect = RectangleShape2D.new()
    rect.extents = Vector2(520,20)
    shape.shape = rect

func _spawn_saved_build():
    part_bodies.clear()
    part_visuals.clear()
    wheel_nodes.clear()
    wheel_indices.clear()
    jointed_indices.clear()
    if BuildData.parts.empty():
        _make_sample_vehicle()
        return

    var world_offset = Vector2(0,73)
    for index in range(BuildData.parts.size()):
        var data = BuildData.parts[index]
        var is_wheel = data.kind == "wheel" or data.kind == "wheel_large" or data.kind == "wheel_small"
        var body = RigidBody2D.new()
        body.name = "PartBody" + str(index)
        body.position = data.position + world_offset
        body.rotation = data.rotation
        body.mass = 2.4 if is_wheel else 4.0
        body.friction = 1.2
        body.bounce = 0.0
        body.linear_damp = 0.12
        body.angular_damp = 0.35
        body.can_sleep = false
        add_child(body)
        part_bodies.append(body)

        var visual = preload("res://scenes/Part.tscn").instance()
        visual.configure(data.kind, data.label)
        visual.position = Vector2.ZERO
        visual.rotation = 0.0
        visual.show_collision_outline = true
        body.add_child(visual)
        part_visuals.append(visual)

        if is_wheel:
            var circle_shape = CircleShape2D.new()
            circle_shape.radius = 21.0 if data.kind == "wheel_small" else 29.0
            var wheel_collision = CollisionShape2D.new()
            wheel_collision.shape = circle_shape
            body.add_child(wheel_collision)
            wheel_nodes.append(body)
            wheel_indices.append(index)
        else:
            for polygon_points in visual.get_collision_polygons():
                var collision = CollisionPolygon2D.new()
                collision.build_mode = CollisionPolygon2D.BUILD_SOLIDS
                collision.polygon = polygon_points
                body.add_child(collision)

    # Only explicit saved BuildRoom connections create physical joints.
    for link in BuildData.connections:
        var ai = int(link.get("a", -1))
        var bi = int(link.get("b", -1))
        var asi = int(link.get("as", -1))
        var bsi = int(link.get("bs", -1))
        if ai < 0 or bi < 0 or ai >= part_bodies.size() or bi >= part_bodies.size():
            continue
        var sockets_a = part_visuals[ai].get_world_sockets()
        var sockets_b = part_visuals[bi].get_world_sockets()
        if asi < 0 or bsi < 0 or asi >= sockets_a.size() or bsi >= sockets_b.size():
            continue
        var joint = PinJoint2D.new()
        joint.name = "SavedJoint_%d_%d" % [ai, bi]
        joint.position = (sockets_a[asi] + sockets_b[bsi]) * 0.5
        add_child(joint)
        joint.node_a = joint.get_path_to(part_bodies[ai])
        joint.node_b = joint.get_path_to(part_bodies[bi])
        joint.disable_collision = true
        jointed_indices[ai] = true
        jointed_indices[bi] = true
        part_visuals[ai].visible_socket_indices.append(asi)
        part_visuals[bi].visible_socket_indices.append(bsi)
        part_visuals[ai].update()
        part_visuals[bi].update()

    # The first saved part is the drive anchor; connected pieces follow through joints.
    if not part_bodies.empty():
        vehicle = part_bodies[0]
    else:
        vehicle = null

func _make_sample_vehicle():
    BuildData.parts = [
        {"kind":"frame","label":"Frame","position":Vector2(420,260),"rotation":0.0},
        {"kind":"white_armour","label":"White Armour","position":Vector2(420,210),"rotation":0.0},
        {"kind":"wheel_large","label":"Large Wheel","position":Vector2(365,330),"rotation":0.0},
        {"kind":"wheel_large","label":"Large Wheel","position":Vector2(475,330),"rotation":0.0}
    ]
    BuildData.connections = [
        {"a":0,"as":0,"b":1,"bs":2},
        {"a":0,"as":2,"b":2,"bs":1},
        {"a":0,"as":3,"b":3,"bs":0}
    ]
    _spawn_saved_build()

func _make_ui():
    var layer = CanvasLayer.new()
    add_child(layer)
    var root = Control.new()
    root.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    layer.add_child(root)
    var title = Label.new()
    title.text = "TEST ROOM  /  VEHICLE PHYSICS"
    title.rect_position = Vector2(18,15)
    title.add_color_override("font_color",Color.white)
    root.add_child(title)
    _button(root,"BUILD ROOM",Rect2(808,9,134,40),"_back_to_build")
    _button(root,"RESET",Rect2(690,9,108,40),"_reset")
    var left = Button.new()
    left.text = "◀ DRIVE"
    left.rect_position = Vector2(28,454)
    left.rect_size = Vector2(150,58)
    left.connect("button_down",self,"_set_drive",[-1.0])
    left.connect("button_up",self,"_set_drive",[0.0])
    root.add_child(left)
    var right = Button.new()
    right.text = "DRIVE ▶"
    right.rect_position = Vector2(190,454)
    right.rect_size = Vector2(150,58)
    right.connect("button_down",self,"_set_drive",[1.0])
    right.connect("button_up",self,"_set_drive",[0.0])
    root.add_child(right)
    var note = Label.new()
    note.text = "Saved joints connect parts. Red outline = PNG collision boundary."
    note.rect_position = Vector2(360,470)
    note.add_color_override("font_color",Color("#173d50"))
    root.add_child(note)

func _button(parent,caption,rect,method):
    var b = Button.new()
    b.text = caption
    b.rect_position = rect.position
    b.rect_size = rect.size
    b.connect("pressed",self,method)
    parent.add_child(b)

func _set_drive(axis):
    drive_axis = axis

func _physics_process(delta):
    cloud_offset += delta * 16.0
    if vehicle != null and is_instance_valid(vehicle):
        vehicle.sleeping = false
        var target_speed = drive_axis * 230.0
        vehicle.linear_velocity.x = lerp(vehicle.linear_velocity.x, target_speed, min(1.0, delta * 6.0))
        for i in range(wheel_nodes.size()):
            var part_index = wheel_indices[i]
            var wheel = wheel_nodes[i]
            if is_instance_valid(wheel) and jointed_indices.has(part_index):
                wheel.sleeping = false
                wheel.angular_velocity = drive_axis * 8.0
        for visual in part_visuals:
            if is_instance_valid(visual) and visual.get_parent() != null and jointed_indices.has(part_visuals.find(visual)):
                visual.set_motion_speed(drive_axis * 8.0)
    update()

func _process(delta):
    pass

func _reset():
    get_tree().reload_current_scene()

func _back_to_build():
    get_tree().change_scene("res://scenes/BuildRoom.tscn")
