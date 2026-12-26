extends Node2D
const PART_SCENE = preload("res://scenes/Part.tscn")
var parts = []
var selected = null
var dragging = false
var drag_offset = Vector2.ZERO
var touch_points = {}
var last_angle = 0.0
var status_label
var canvas_rect = Rect2(18, 82, 924, 318)

func _ready():
    _make_ui()
    _restore_build()
    update()

func _draw():
    draw_rect(Rect2(Vector2.ZERO, Vector2(960, 540)), Color("#147fc8"), true)
    draw_rect(Rect2(0, 0, 960, 64), Color("#07558f"), true)
    draw_rect(Rect2(0, 64, 960, 358), Color("#168bd2"), true)
    for i in range(18):
        var x = float(i) * 58.0
        draw_line(Vector2(x, 70), Vector2(x + 120, 420), Color(0.65,0.88,1,0.08), 2)
    draw_rect(canvas_rect, Color("#62b8ed"), true)
    for x in range(24, 945, 24):
        draw_line(Vector2(x, 84), Vector2(x, 398), Color(0.10,0.39,0.64,0.32), 1)
    for y in range(96, 400, 24):
        draw_line(Vector2(20, y), Vector2(940, y), Color(0.10,0.39,0.64,0.32), 1)
    draw_rect(canvas_rect, Color("#b9e7ff"), false, 3)
    if selected != null and is_instance_valid(selected):
        draw_arc(selected.position, selected.hit_radius + 8, 0, PI * 2, 48, Color("#fff36a"), 3, true)

func _make_ui():
    var root = Control.new()
    root.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    $HUDLayer.add_child(root)
    var title = Label.new()
    title.text = "VEHICLE WORKSHOP  /  BUILD"
    title.rect_position = Vector2(18, 18)
    title.add_color_override("font_color", Color.white)
    root.add_child(title)
    _button(root, "TEST", Rect2(838, 10, 104, 42), "_open_test")
    _button(root, "ROTATE", Rect2(730, 10, 100, 42), "_rotate_selected")
    _button(root, "REMOVE", Rect2(622, 10, 100, 42), "_remove_selected")
    var tray = ColorRect.new()
    tray.rect_position = Vector2(0, 422)
    tray.rect_size = Vector2(960, 118)
    tray.color = Color("#064777")
    tray.mouse_filter = Control.MOUSE_FILTER_IGNORE
    root.add_child(tray)
    var heading = Label.new()
    heading.text = "PNG SPRITE PARTS  •  TAP TO ADD"
    heading.rect_position = Vector2(18, 426)
    heading.add_color_override("font_color", Color("#d5f1ff"))
    root.add_child(heading)
    var scroll = ScrollContainer.new()
    scroll.rect_position = Vector2(12, 452)
    scroll.rect_size = Vector2(936, 78)
    root.add_child(scroll)
    var row = HBoxContainer.new()
    row.rect_min_size = Vector2(0, 68)
    row.add_constant_override("separation", 9)
    scroll.add_child(row)
    var entries = [["GREEN ARMOR","armor_green"],["BLUE ARMOR","armor_blue"],["YELLOW ARMOR","armor_yellow"],["RED ARMOR","armor_red"],["TURRET SHELL","turret_shell"],["ENGINE","engine"],["LARGE WHEEL","wheel_large"],["SMALL WHEEL","wheel_small"],["TRACK","track_unit"],["SUSPENSION","suspension_spring"],["JOINT HUB","joint_hub"],["HINGE ARM","hinge_arm"],["POWER MODULE","power_module"],["ENERGY CELL","energy_cell"],["RADAR","radar_dome"],["EXHAUST","exhaust_module"]]
    for entry in entries:
        var b = Button.new()
        b.text = entry[0]
        b.rect_min_size = Vector2(142, 60)
        b.focus_mode = Control.FOCUS_NONE
        b.connect("pressed", self, "_add_part", [entry[1], entry[0]])
        row.add_child(b)
    status_label = Label.new()
    status_label.text = "Build area: add parts, drag to move, use two fingers to rotate."
    status_label.rect_position = Vector2(20, 398)
    status_label.rect_size = Vector2(900, 22)
    status_label.add_color_override("font_color", Color.white)
    root.add_child(status_label)

func _button(parent, caption, rect, method):
    var b = Button.new()
    b.text = caption
    b.rect_position = rect.position
    b.rect_size = rect.size
    b.focus_mode = Control.FOCUS_NONE
    b.connect("pressed", self, method)
    parent.add_child(b)

func _add_part(kind, label):
    var p = PART_SCENE.instance()
    p.configure(kind, label)
    p.position = Vector2(460 + rand_range(-35,35), 230 + rand_range(-25,25))
    add_child(p)
    parts.append(p)
    _select(p)
    _save_build()

func _restore_build():
    for data in BuildData.parts:
        var p = PART_SCENE.instance()
        p.configure(data.kind, data.label)
        p.position = data.position
        p.rotation = data.rotation
        add_child(p)
        parts.append(p)

func _save_build():
    var saved = []
    for p in parts:
        if is_instance_valid(p):
            saved.append({"kind":p.part_kind, "label":p.part_label, "position":p.position, "rotation":p.rotation})
    BuildData.parts = saved

func _select(p):
    selected = p
    status_label.text = "Selected: %s  •  Drag / rotate / attach" % p.part_label
    update()

func _pick_part(pos):
    for i in range(parts.size()-1, -1, -1):
        var p = parts[i]
        if is_instance_valid(p) and p.to_local(pos).length() <= p.hit_radius:
            return p
    return null

func _input(event):
    if event is InputEventScreenTouch:
        if event.pressed:
            touch_points[event.index] = event.position
            if touch_points.size() == 1 and canvas_rect.has_point(event.position):
                _begin_drag(event.position)
            elif touch_points.size() == 2 and selected != null:
                var vals = touch_points.values()
                last_angle = (vals[1]-vals[0]).angle()
                dragging = false
        else:
            touch_points.erase(event.index)
            if touch_points.size() == 0:
                dragging = false
                _save_build()
    elif event is InputEventScreenDrag:
        touch_points[event.index] = event.position
        if touch_points.size() >= 2 and selected != null:
            var vals = touch_points.values()
            var angle = (vals[1]-vals[0]).angle()
            selected.rotation += wrapf(angle-last_angle, -PI, PI)
            last_angle = angle
            update()
        elif dragging and selected != null:
            selected.position = event.position + drag_offset
            update()
    elif event is InputEventMouseButton and event.button_index == BUTTON_LEFT:
        if event.pressed and canvas_rect.has_point(event.position):
            _begin_drag(event.position)
        elif not event.pressed:
            dragging = false
            _save_build()
    elif event is InputEventMouseMotion and dragging and selected != null and Input.is_mouse_button_pressed(BUTTON_LEFT):
        selected.position = event.position + drag_offset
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
        _save_build()
        update()

func _remove_selected():
    if selected == null:
        return
    parts.erase(selected)
    selected.queue_free()
    selected = null
    _save_build()
    update()

func _open_test():
    _save_build()
    get_tree().change_scene("res://scenes/TestRoom.tscn")
