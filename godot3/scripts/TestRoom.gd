extends Node2D
var chassis
var wheel_left
var wheel_right
var drive_axis = 0.0

func _ready():
    _build_physics_demo()
    _make_ui()
    set_process(true)

func _draw():
    draw_rect(Rect2(Vector2.ZERO,Vector2(960,540)),Color(0.035,0.055,0.08),true)
    draw_rect(Rect2(0,0,960,58),Color(0.07,0.11,0.16),true)
    for x in range(0,960,32):
        draw_line(Vector2(x,60),Vector2(x,500),Color(0.10,0.15,0.19,0.35),1)
    draw_rect(Rect2(0,480,960,60),Color(0.16,0.22,0.25),true)
    draw_line(Vector2(0,480),Vector2(960,480),Color(0.42,0.72,0.76),4)
    if chassis!=null and is_instance_valid(chassis):
        draw_line(chassis.position+Vector2(-70,15),wheel_left.position,Color(0.20,0.88,0.76),5)
        draw_line(chassis.position+Vector2(70,15),wheel_right.position,Color(0.20,0.88,0.76),5)

func _build_physics_demo():
    var ground = StaticBody2D.new()
    ground.position = Vector2(480,500)
    var shape = CollisionShape2D.new()
    var rect = RectangleShape2D.new()
    rect.extents = Vector2(520,20)
    shape.shape = rect
    ground.add_child(shape)
    add_child(ground)
    chassis = _make_body("Chassis",Vector2(480,300),PoolVector2Array([Vector2(-112,-28),Vector2(-92,-48),Vector2(92,-48),Vector2(112,-28),Vector2(112,24),Vector2(-112,24)]),Color(0.20,0.56,0.82),3.0)
    wheel_left = _make_wheel("LeftWheel",Vector2(405,380))
    wheel_right = _make_wheel("RightWheel",Vector2(555,380))
    _pin(wheel_left,Vector2(405,380))
    _pin(wheel_right,Vector2(555,380))
    var deco = Polygon2D.new()
    deco.polygon = PoolVector2Array([Vector2(-52,-35),Vector2(30,-35),Vector2(48,-18),Vector2(48,5),Vector2(-52,5)])
    deco.color = Color(0.72,0.48,0.22)
    chassis.add_child(deco)

func _make_body(body_name,pos,poly,color,mass_value):
    var body = RigidBody2D.new()
    body.name = body_name
    body.position = pos
    body.mass = mass_value
    body.friction = 1.0
    body.linear_damp = 0.2
    body.angular_damp = 0.7
    var visual = Polygon2D.new()
    visual.polygon = poly
    visual.color = color
    body.add_child(visual)
    var rim = Line2D.new()
    rim.points = poly
    rim.closed = true
    rim.width = 4
    rim.default_color = Color(0.88,0.94,0.98)
    body.add_child(rim)
    var collision = CollisionPolygon2D.new()
    collision.polygon = poly
    body.add_child(collision)
    add_child(body)
    return body

func _make_wheel(body_name,pos):
    var points = PoolVector2Array()
    for i in range(20):
        var a = PI*2.0*float(i)/20.0
        points.append(Vector2(cos(a),sin(a))*32)
    var wheel = _make_body(body_name,pos,points,Color(0.20,0.24,0.28),1.4)
    return wheel

func _pin(body,anchor):
    var pin = PinJoint2D.new()
    pin.position = anchor
    pin.node_a = chassis.get_path()
    pin.node_b = body.get_path()
    pin.softness = 0.08
    add_child(pin)

func _make_ui():
    var layer = CanvasLayer.new()
    add_child(layer)
    var root = Control.new()
    root.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    layer.add_child(root)
    var title = Label.new()
    title.text = "TEST ROOM  /  2D RIGID-BODY PHYSICS"
    title.rect_position = Vector2(18,15)
    title.add_color_override("font_color",Color(0.88,0.95,1))
    root.add_child(title)
    _button(root,"BUILD ROOM",Rect2(808,9,134,40),"_back_to_build")
    _button(root,"RESET",Rect2(690,9,108,40),"_reset")
    var left = Button.new()
    left.text = "◀ DRIVE"
    left.rect_position = Vector2(28,432)
    left.rect_size = Vector2(150,56)
    left.connect("button_down",self,"_set_drive",[-1.0])
    left.connect("button_up",self,"_set_drive",[0.0])
    root.add_child(left)
    var right = Button.new()
    right.text = "DRIVE ▶"
    right.rect_position = Vector2(190,432)
    right.rect_size = Vector2(150,56)
    right.connect("button_down",self,"_set_drive",[1.0])
    right.connect("button_up",self,"_set_drive",[0.0])
    root.add_child(right)
    var note = Label.new()
    note.text = "Wheels rotate freely on pin joints. Hold DRIVE to push the chassis."
    note.rect_position = Vector2(360,450)
    note.add_color_override("font_color",Color(0.72,0.84,0.91))
    root.add_child(note)

func _button(parent,text_value,rect,method):
    var b = Button.new()
    b.text = text_value
    b.rect_position = rect.position
    b.rect_size = rect.size
    b.connect("pressed",self,method)
    parent.add_child(b)

func _set_drive(axis):
    drive_axis = axis

func _process(delta):
    if chassis!=null and is_instance_valid(chassis) and drive_axis!=0.0:
        chassis.apply_central_force(Vector2(drive_axis*620.0,0))
    update()

func _reset():
    get_tree().reload_current_scene()

func _back_to_build():
    get_tree().change_scene("res://scenes/BuildRoom.tscn")
