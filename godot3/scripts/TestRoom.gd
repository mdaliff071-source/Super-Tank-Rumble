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
    vehicle.position = Vector2(480,290)
    vehicle.mass = max(3.0, float(BuildData.parts.size())*1.2)
    vehicle.friction = 1.0
    vehicle.linear_damp = 0.15
    vehicle.angular_damp = 0.8
    add_child(vehicle)
    var origin = Vector2(480,240)
    for data in BuildData.parts:
        var part = preload("res://scenes/Part.tscn").instance()
        part.configure(data.kind,data.label)
        part.position = data.position-origin
        part.rotation = data.rotation
        vehicle.add_child(part)
        if data.kind == "wheel":
            wheel_nodes.append(part)
        var collision = CollisionPolygon2D.new()
        collision.polygon = part.shape_points
        collision.position = part.position
        collision.rotation = part.rotation
        vehicle.add_child(collision)

func _make_sample_vehicle():
    BuildData.parts = [
        {"kind":"frame","label":"Frame","position":Vector2(420,260),"rotation":0.0},
        {"kind":"white_armour","label":"White Armour","position":Vector2(420,210),"rotation":0.0},
        {"kind":"wheel","label":"Wheel","position":Vector2(365,330),"rotation":0.0},
        {"kind":"wheel","label":"Wheel","position":Vector2(475,330),"rotation":0.0}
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
    note.text = "Your saved polygon build is loaded here. Hold DRIVE to move."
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
    if vehicle != null and is_instance_valid(vehicle) and drive_axis != 0.0:
        vehicle.apply_central_force(Vector2(drive_axis * 1800.0, 0.0))
        vehicle.sleeping = false

func _process(delta):
    cloud_offset += delta*16.0
    if vehicle != null and is_instance_valid(vehicle):
        var speed = vehicle.linear_velocity.x
        for wheel in wheel_nodes:
            if is_instance_valid(wheel):
                wheel.rotation += speed * delta / 30.0
    update()

func _reset():
    get_tree().reload_current_scene()

func _back_to_build():
    get_tree().change_scene("res://scenes/BuildRoom.tscn")
