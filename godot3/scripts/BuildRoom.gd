extends Node2D
const PART_SCENE = preload("res://scenes/Part.tscn")
var parts = []
var connections = []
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
    for link in BuildData.connections:
        var ai = int(link.get("a", -1))
        var bi = int(link.get("b", -1))
        if ai >= 0 and bi >= 0 and ai < parts.size() and bi < parts.size():
            var ap = parts[ai]
            var bp = parts[bi]
            if is_instance_valid(ap) and is_instance_valid(bp):
                var asockets = ap.get_world_sockets()
                var bsockets = bp.get_world_sockets()
                var ax = int(link.get("as", 0))
                var bx = int(link.get("bs", 0))
                if ax < asockets.size() and bx < bsockets.size():
                    var joint_mid = (asockets[ax] + bsockets[bx]) * 0.5
                    draw_circle(joint_mid, 8.0, Color("#263d49"))
                    draw_circle(joint_mid, 5.5, Color("#d8e8ee"))
                    draw_circle(joint_mid, 2.5, Color("#526b78"))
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
    var entries = [["FRAME HULL","frame_hull"],["GREEN ARMOR","armor_green"],["BLUE ARMOR","armor_blue"],["YELLOW ARMOR","armor_yellow"],["RED ARMOR","armor_red"],["ENGINE","engine"],["LARGE WHEEL","wheel_large"],["SMALL WHEEL","wheel_small"],["TRACK","track_unit"],["SUSPENSION","suspension_spring"],["JOINT HUB","joint_hub"],["HINGE ARM","hinge_arm"],["BATTERY MODULE","power_module"],["ENERGY CELL","energy_cell"],["SENSOR DOME","radar_dome"],["EXHAUST","exhaust_module"]]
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
    p.visible_socket_indices = [0, 1, 2, 3]
    p.position = Vector2(460 + rand_range(-35,35), 230 + rand_range(-25,25))
    add_child(p)
    parts.append(p)
    _select(p)
    _save_build()

func _restore_build():
    for data in BuildData.parts:
        var p = PART_SCENE.instance()
        p.configure(data.kind, data.label)
        p.visible_socket_indices = [0, 1, 2, 3]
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
    update()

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
                _try_snap_part(selected)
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
            _try_snap_part(selected)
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
    var removed_index = parts.find(selected)
    var kept_links = []
    for link in BuildData.connections:
        var ai = int(link.get("a", -1))
        var bi = int(link.get("b", -1))
        if ai == removed_index or bi == removed_index:
            continue
        if ai > removed_index: link["a"] = ai - 1
        if bi > removed_index: link["b"] = bi - 1
        kept_links.append(link)
    BuildData.connections = kept_links
    parts.erase(selected)
    selected.queue_free()
    selected = null
    _save_build()
    update()

func _open_test():
    _save_build()
    get_tree().change_scene("res://scenes/TestRoom.tscn")

# Snap the selected part to the nearest one of the four mechanical locks.
# A successful snap stores a persistent connection between the two socket indices.
func _try_snap_part(part):
    if part == null or not is_instance_valid(part):
        return
    var part_index = parts.find(part)
    if part_index < 0:
        return
    var own_sockets = part.get_world_sockets()
    var best_distance = 34.0
    var best_target = Vector2.ZERO
    var best_own_index = -1
    var best_other_index = -1
    var best_other_socket = -1
    for other_index in range(parts.size()):
        if other_index == part_index:
            continue
        var other = parts[other_index]
        if not is_instance_valid(other):
            continue
        var other_sockets = other.get_world_sockets()
        for own_index in range(own_sockets.size()):
            for other_socket in range(other_sockets.size()):
                var distance = own_sockets[own_index].distance_to(other_sockets[other_socket])
                if distance < best_distance:
                    best_distance = distance
                    best_target = other_sockets[other_socket]
                    best_own_index = own_index
                    best_other_index = other_index
                    best_other_socket = other_socket
    if best_own_index >= 0:
        part.position += best_target - own_sockets[best_own_index]
        var duplicate = false
        for link in BuildData.connections:
            if int(link.get("a",-1)) == part_index and int(link.get("b",-1)) == best_other_index:
                if int(link.get("as",-1)) == best_own_index and int(link.get("bs",-1)) == best_other_socket:
                    duplicate = true
        if not duplicate:
            BuildData.connections.append({"a":part_index,"as":best_own_index,"b":best_other_index,"bs":best_other_socket})
        status_label.text = "Attached: %s" % part.part_label
        update()
