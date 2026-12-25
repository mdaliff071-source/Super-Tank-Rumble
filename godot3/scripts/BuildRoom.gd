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
var canvas_rect = Rect2(16, 70, 928, 344)

func _ready():
    _make_ui()
    update()

func _draw():
    draw_rect(Rect2(Vector2.ZERO, Vector2(960, 540)), Color(0.025, 0.04, 0.065), true)
    draw_rect(Rect2(0, 0, 960, 62), Color(0.06, 0.10, 0.15), true)
    draw_rect(canvas_rect, Color(0.055, 0.085, 0.12), true)
    for x in range(24, 945, 24):
        draw_line(Vector2(x, 72), Vector2(x, 412), Color(0.14, 0.20, 0.25, 0.48), 1)
    for y in range(80, 414, 24):
        draw_line(Vector2(18, y), Vector2(942, y), Color(0.14, 0.20, 0.25, 0.48), 1)
    draw_rect(canvas_rect, Color(0.32, 0.48, 0.60, 0.7), false, 2)
    for j in joints:
        draw_circle(j.point, 8, Color(0.30, 0.95, 0.77))
        draw_circle(j.point, 3, Color(0.90, 1.0, 0.96))
    if selected != null and is_instance_valid(selected):
        draw_arc(selected.position, selected.hit_radius + 8, 0, PI * 2, 48, Color(0.35, 0.92, 1.0), 2, true)

func _make_ui():
    var root = Control.new()
    root.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    $HUDLayer.add_child(root)

    var title = Label.new()
    title.text = "VEHICLE WORKSHOP  /  BUILD"
    title.rect_position = Vector2(18, 17)
    title.add_color_override("font_color", Color(0.88, 0.95, 1))
    root.add_child(title)

    _button(root, "TEST ROOM", Rect2(818, 10, 124, 40), "_open_test")
    _button(root, "ROTATE", Rect2(710, 10, 98, 40), "_rotate_selected")
    _button(root, "REMOVE", Rect2(606, 10, 96, 40), "_remove_selected")

    var tray_bg = ColorRect.new()
    tray_bg.rect_position = Vector2(0, 422)
    tray_bg.rect_size = Vector2(960, 118)
    tray_bg.color = Color(0.045, 0.075, 0.11, 1)
    tray_bg.mouse_filter = Control.MOUSE_FILTER_IGNORE
    root.add_child(tray_bg)

    var tray_title = Label.new()
    tray_title.text = "PARTS  •  TAP TO ADD, THEN DRAG ON THE BUILD AREA"
    tray_title.rect_position = Vector2(18, 423)
    tray_title.add_color_override("font_color", Color(0.58, 0.82, 0.96))
    root.add_child(tray_title)

    var scroll = ScrollContainer.new()
    scroll.rect_position = Vector2(12, 450)
    scroll.rect_size = Vector2(936, 80)
    scroll.scroll_horizontal = 0
    scroll.scroll_vertical = 0
    root.add_child(scroll)

    var row = HBoxContainer.new()
    row.rect_min_size = Vector2(0, 68)
    row.add_constant_override("separation", 10)
    scroll.add_child(row)

    var entries = [
        ["FRAME", "frame"], ["ARMOUR", "armour"], ["ENGINE", "engine"],
        ["WHEEL", "wheel"], ["SPRING", "spring"], ["TRACK", "track"],
        ["BATTERY", "battery"], ["LIGHT", "light"]
    ]
    for entry in entries:
        var button = Button.new()
        button.text = "+  " + entry[0]
        button.rect_min_size = Vector2(142, 60)
        button.focus_mode = Control.FOCUS_NONE
        button.connect("pressed", self, "_add_part", [entry[1], entry[0]])
        row.add_child(button)

    status_label = Label.new()
    status_label.text = "Build area: tap a part below to add it. Drag parts to position; use two fingers to rotate."
    status_label.rect_position = Vector2(20, 390)
    status_label.rect_size = Vector2(900, 24)
    status_label.add_color_override("font_color", Color(0.75, 0.86, 0.93))
    root.add_child(status_label)

func _button(parent, text_value, rect, method):
    var b = Button.new()
    b.text = text_value
    b.rect_position = rect.position
    b.rect_size = rect.size
    b.focus_mode = Control.FOCUS_NONE
    b.connect("pressed", self, method)
    parent.add_child(b)

func _add_part(kind, label = "Part"):
    var p = PART_SCENE.instance()
    p.configure(kind.to_lower(), label)
    p.position = Vector2(460 + rand_range(-35, 35), 235 + rand_range(-25, 25))
    add_child(p)
    parts.append(p)
    _select(p)

func _select(p):
    selected = p
    status_label.text = "Selected: %s  •  Drag to move  •  Two fingers or ROTATE to turn" % p.part_label
    update()

func _pick_part(pos):
    for i in range(parts.size() - 1, -1, -1):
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
                last_angle = (vals[1] - vals[0]).angle()
                dragging = false
        else:
            touch_points.erase(event.index)
            if touch_points.size() == 0:
                if dragging:
                    _try_attach(selected)
                dragging = false
    elif event is InputEventScreenDrag:
        touch_points[event.index] = event.position
        if touch_points.size() >= 2 and selected != null:
            var vals = touch_points.values()
            var angle = (vals[1] - vals[0]).angle()
            selected.rotation += wrapf(angle - last_angle, -PI, PI)
            last_angle = angle
            update()
        elif dragging and selected != null:
            selected.position = event.position + drag_offset
            update()
    elif event is InputEventMouseButton and event.button_index == BUTTON_LEFT:
        if event.pressed and canvas_rect.has_point(event.position):
            _begin_drag(event.position)
        elif not event.pressed:
            if dragging:
                _try_attach(selected)
            dragging = false
    elif event is InputEventMouseMotion and dragging and selected != null and Input.is_mouse_button_pressed(BUTTON_LEFT):
        selected.position = event.position + drag_offset
        update()

func _begin_drag(pos):
    var p = _pick_part(pos)
    if p != null:
        _select(p)
        dragging = true
        drag_offset = p.position - pos
    else:
        selected = null
        dragging = false
        update()

func _rotate_selected():
    if selected != null:
        selected.rotation += deg2rad(15)
        update()

func _remove_selected():
    if selected == null:
        return
    parts.erase(selected)
    selected.queue_free()
    selected = null
    joints.clear()
    update()

func _try_attach(p):
    if p == null:
        return
    var best = null
    var best_dist = 22.0
    var best_a = Vector2.ZERO
    var best_b = Vector2.ZERO
    for other in parts:
        if other == p:
            continue
        for a in p.get_world_sockets():
            for b in other.get_world_sockets():
                var d = a.distance_to(b)
                if d < best_dist:
                    best_dist = d
                    best = other
                    best_a = a
                    best_b = b
    if best != null:
        p.position += best_b - best_a
        var duplicate = false
        for joint in joints:
            if (joint.p1 == p and joint.p2 == best) or (joint.p1 == best and joint.p2 == p):
                duplicate = true
        if not duplicate:
            joints.append({"p1": p, "p2": best, "point": best_b})
        status_label.text = "Parts aligned at socket  •  %d visible joint(s)" % joints.size()
    update()

func _open_test():
    get_tree().change_scene("res://scenes/TestRoom.tscn")
