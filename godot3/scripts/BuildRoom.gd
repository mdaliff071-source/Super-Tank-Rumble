extends Node2D
const PART_SCENE = preload("res://scenes/Part.tscn")
var parts = []
var selected = null
var dragging = false
var drag_offset = Vector2.ZERO
var touch_points = {}
var last_angle = 0.0
var joints = []
var status_label
var canvas_rect = Rect2(232,72,712,448)

func _ready():
    _make_ui()
    _add_part("frame","Frame")
    _add_part("wheel","Wheel")
    _add_part("wheel","Wheel")
    parts[0].position = Vector2(575,285)
    parts[1].position = Vector2(480,365)
    parts[2].position = Vector2(670,365)
    update()

func _draw():
    draw_rect(Rect2(Vector2.ZERO,Vector2(960,540)),Color(0.035,0.055,0.08),true)
    draw_rect(Rect2(0,0,960,58),Color(0.07,0.11,0.16),true)
    draw_rect(canvas_rect,Color(0.055,0.085,0.12),true)
    for x in range(244,945,24):
        draw_line(Vector2(x,76),Vector2(x,516),Color(0.14,0.20,0.25,0.55),1)
    for y in range(84,518,24):
        draw_line(Vector2(236,y),Vector2(940,y),Color(0.14,0.20,0.25,0.55),1)
    draw_rect(canvas_rect,Color(0.32,0.48,0.60,0.7),false,2)
    for j in joints:
        draw_circle(j.point,8,Color(0.30,0.95,0.77))
        draw_circle(j.point,3,Color(0.90,1.0,0.96))
    if selected != null and is_instance_valid(selected):
        draw_arc(selected.position,selected.hit_radius+8,0,PI*2,48,Color(0.35,0.92,1.0),2,true)

func _make_ui():
    var layer = CanvasLayer.new()
    add_child(layer)
    var root = Control.new()
    root.rect_min_size = Vector2(960,540)
    root.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    layer.add_child(root)
    var title = Label.new()
    title.text = "POLYGON WORKSHOP  /  BUILD ROOM"
    title.rect_position = Vector2(18,15)
    title.add_color_override("font_color",Color(0.88,0.95,1))
    root.add_child(title)
    _button(root,"TEST ROOM",Rect2(818,9,124,40),"_open_test")
    _button(root,"ROTATE 15°",Rect2(686,9,120,40),"_rotate_selected")
    _button(root,"REMOVE",Rect2(578,9,96,40),"_remove_selected")
    var panel = ColorRect.new()
    panel.rect_position = Vector2(12,72)
    panel.rect_size = Vector2(206,448)
    panel.color = Color(0.075,0.11,0.16,0.98)
    root.add_child(panel)
    var cat = Label.new()
    cat.text = "PART CATALOGUE"
    cat.rect_position = Vector2(25,82)
    cat.add_color_override("font_color",Color(0.55,0.84,0.98))
    root.add_child(cat)
    var entries = [["FRAME / CHASSIS","frame"],["ARMOUR PANEL","armour"],["ENGINE MODULE","engine"],["WHEEL","wheel"],["SUSPENSION","spring"],["TRACK UNIT","track"],["BATTERY","battery"],["LIGHT / DECOR","light"]]
    for i in range(entries.size()):
        var b = Button.new()
        b.text = "+  "+entries[i][0]
        b.rect_position = Vector2(22,112+i*43)
        b.rect_size = Vector2(186,36)
        b.focus_mode = Control.FOCUS_NONE
        b.connect("pressed",self,"_add_part",[entries[i][1],entries[i][0]])
        root.add_child(b)
    status_label = Label.new()
    status_label.text = "Tap a part to select  •  Drag to move  •  Two fingers to rotate"
    status_label.rect_position = Vector2(250,494)
    status_label.rect_size = Vector2(680,24)
    status_label.add_color_override("font_color",Color(0.70,0.82,0.90))
    root.add_child(status_label)
    var hint = Label.new()
    hint.text = "SNAP SOCKETS: bring two socket dots close together"
    hint.rect_position = Vector2(25,472)
    hint.rect_size = Vector2(190,40)
    hint.autowrap = true
    hint.add_color_override("font_color",Color(0.50,0.68,0.78))
    root.add_child(hint)

func _button(parent,text_value,rect,method):
    var b = Button.new()
    b.text = text_value
    b.rect_position = rect.position
    b.rect_size = rect.size
    b.focus_mode = Control.FOCUS_NONE
    b.connect("pressed",self,method)
    parent.add_child(b)

func _add_part(kind,label="Part"):
    var p = PART_SCENE.instance()
    p.configure(kind,label)
    p.position = Vector2(560+rand_range(-30,30),265+rand_range(-24,24))
    add_child(p)
    parts.append(p)
    _select(p)
    update()

func _select(p):
    selected = p
    status_label.text = "Selected: %s  •  Drag to move  •  Two fingers or ROTATE to turn" % p.part_label
    update()

func _pick_part(pos):
    for i in range(parts.size()-1,-1,-1):
        var p = parts[i]
        if is_instance_valid(p) and p.to_local(pos).length() <= p.hit_radius:
            return p
    return null

func _input(event):
    if event is InputEventScreenTouch:
        if event.pressed:
            touch_points[event.index] = event.position
            if touch_points.size()==1 and canvas_rect.has_point(event.position):
                _begin_drag(event.position)
            elif touch_points.size()==2 and selected != null:
                var vals = touch_points.values()
                last_angle = (vals[1]-vals[0]).angle()
                dragging = false
        else:
            touch_points.erase(event.index)
            if touch_points.size()==0:
                if dragging: _try_attach(selected)
                dragging = false
    elif event is InputEventScreenDrag:
        touch_points[event.index] = event.position
        if touch_points.size()>=2 and selected != null:
            var vals = touch_points.values()
            var a = (vals[1]-vals[0]).angle()
            selected.rotation += wrapf(a-last_angle,-PI,PI)
            last_angle = a
            update()
        elif dragging and selected != null:
            selected.position = event.position+drag_offset
            update()
    elif event is InputEventMouseButton and event.button_index==BUTTON_LEFT:
        if event.pressed and canvas_rect.has_point(event.position):
            _begin_drag(event.position)
        elif not event.pressed:
            if dragging: _try_attach(selected)
            dragging = false
    elif event is InputEventMouseMotion and dragging and selected != null and Input.is_mouse_button_pressed(BUTTON_LEFT):
        selected.position = event.position+drag_offset
        update()

func _begin_drag(pos):
    var p = _pick_part(pos)
    if p != null:
        _select(p)
        dragging = true
        drag_offset = p.position-pos
    else:
        selected = null
        dragging = false
        update()

func _rotate_selected():
    if selected != null:
        selected.rotation += deg2rad(15)
        update()

func _remove_selected():
    if selected == null: return
    parts.erase(selected)
    selected.queue_free()
    selected = null
    joints.clear()
    update()

func _try_attach(p):
    if p == null: return
    var best = null
    var best_dist = 22.0
    var best_a = Vector2.ZERO
    var best_b = Vector2.ZERO
    for other in parts:
        if other==p: continue
        for a in p.get_world_sockets():
            for b in other.get_world_sockets():
                var d = a.distance_to(b)
                if d<best_dist:
                    best_dist = d
                    best = other
                    best_a = a
                    best_b = b
    if best != null:
        p.position += best_b-best_a
        var duplicate = false
        for j in joints:
            if (j.p1==p and j.p2==best) or (j.p1==best and j.p2==p):
                duplicate = true
        if not duplicate:
            joints.append({"p1":p,"p2":best,"point":best_b})
        status_label.text = "Socket connected  •  %d visible joint(s)" % joints.size()
    update()

func _open_test():
    get_tree().change_scene("res://scenes/TestRoom.tscn")
