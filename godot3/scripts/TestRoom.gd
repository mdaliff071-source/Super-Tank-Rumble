extends Node2D
var vehicle
var drive_axis = 0.0
var cloud_offset = 0.0
var wheel_nodes = []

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
    wheel_nodes.clear()
    if BuildData.parts.empty():
        _make_sample_vehicle()
        return

    vehicle = RigidBody2D.new()
    vehicle.name = "SavedVehicle"
    vehicle.position = Vector2(480,313)
    vehicle.mass = max(8.0, float(BuildData.parts.size()) * 2.0)
    vehicle.friction = 1.2
    vehicle.linear_damp = 0.12
    vehicle.angular_damp = 1.4
    vehicle.can_sleep = false
    add_child(vehicle)

    var hull_shape = CollisionShape2D.new()
    var hull = RectangleShape2D.new()
    hull.extents = Vector2(105,24)
    hull_shape.shape = hull
    vehicle.add_child(hull_shape)

    var origin = Vector2(480,240)
    for data in BuildData.parts:
        var local_pos = data.position - origin
        if data.kind == "wheel" or data.kind == "wheel_large" or data.kind == "wheel_small":
            _make_physical_wheel(local_pos, data.rotation, data.kind)
            continue

        var part = preload("res://scenes/Part.tscn").instance()
        part.configure(data.kind,data.label)
        part.position = local_pos
        part.rotation = data.rotation
        vehicle.add_child(part)

        var collision = CollisionShape2D.new()
        var body_shape = RectangleShape2D.new()
        var target_size = Vector2(52,34)
        if data.kind == "turret_shell": target_size = Vector2(48,34)
        elif data.kind == "track_unit": target_size = Vector2(58,30)
        elif data.kind == "engine": target_size = Vector2(46,32)
        elif data.kind == "energy_cell": target_size = Vector2(32,32)
        body_shape.extents = target_size
        collision.shape = body_shape
        collision.position = local_pos
        collision.rotation = data.rotation
        vehicle.add_child(collision)

func _make_physical_wheel(local_pos, wheel_rotation, wheel_kind):
    var wheel_body = RigidBody2D.new()
    wheel_body.name = "PhysicsWheel" + str(wheel_nodes.size())
    wheel_body.position = vehicle.position + local_pos
    wheel_body.mass = 2.4
    wheel_body.friction = 2.2
    wheel_body.bounce = 0.0
    wheel_body.linear_damp = 0.08
    wheel_body.angular_damp = 0.04
    wheel_body.can_sleep = false
    add_child(wheel_body)

    var circle_shape = CircleShape2D.new()
    circle_shape.radius = 21.0 if wheel_kind == "wheel_small" else 29.0
    var collision = CollisionShape2D.new()
    collision.shape = circle_shape
    wheel_body.add_child(collision)

    var wheel_visual = preload("res://scenes/Part.tscn").instance()
    var wheel_label = "Small Wheel" if wheel_kind == "wheel_small" else "Large Wheel"
    wheel_visual.configure(wheel_kind, wheel_label)
    wheel_visual.rotation = wheel_rotation
    wheel_body.add_child(wheel_visual)
    wheel_nodes.append(wheel_body)

    var joint = PinJoint2D.new()
    joint.name = "WheelJoint" + str(wheel_nodes.size())
    joint.position = wheel_body.position
    add_child(joint)
    joint.node_a = joint.get_path_to(vehicle)
    joint.node_b = joint.get_path_to(wheel_body)
    joint.disable_collision = true

func _make_sample_vehicle():
    BuildData.parts = [
        {"kind":"frame","label":"Frame","position":Vector2(420,260),"rotation":0.0},
        {"kind":"white_armour","label":"White Armour","position":Vector2(420,210),"rotation":0.0},
        {"kind":"wheel_large","label":"Large Wheel","position":Vector2(365,330),"rotation":0.0},
        {"kind":"wheel_large","label":"Large Wheel","position":Vector2(475,330),"rotation":0.0}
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
    note.text = "Your saved sprite build is loaded here. Hold DRIVE to move."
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
        # Give the chassis a controlled horizontal drive speed. The old force-only
        # approach could fail to overcome the detached/free wheel joint setup.
        var target_speed = drive_axis * 230.0
        vehicle.linear_velocity.x = lerp(vehicle.linear_velocity.x, target_speed, min(1.0, delta * 6.0))

        for wheel in wheel_nodes:
            if is_instance_valid(wheel):
                wheel.sleeping = false
                wheel.linear_velocity.x = vehicle.linear_velocity.x
                wheel.angular_velocity = drive_axis * 8.0

        for child in vehicle.get_children():
            if child.has_method("set_motion_speed"):
                child.set_motion_speed(drive_axis * 8.0)
    update()

func _process(delta):
    pass

func _reset():
    get_tree().reload_current_scene()

func _back_to_build():
    get_tree().change_scene("res://scenes/BuildRoom.tscn")
