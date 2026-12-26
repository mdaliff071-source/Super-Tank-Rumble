extends Control

var status_label = null

func _ready():
    var bg = ColorRect.new()
    bg.color = Color(0.025, 0.04, 0.065)
    bg.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    bg.mouse_filter = Control.MOUSE_FILTER_IGNORE
    add_child(bg)

    var title = Label.new()
    title.text = "POLYGON VEHICLE WORKSHOP"
    title.align = Label.ALIGN_CENTER
    title.valign = Label.VALIGN_CENTER
    title.mouse_filter = Control.MOUSE_FILTER_IGNORE
    title.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    title.margin_bottom = -110
    title.add_color_override("font_color", Color(0.88, 0.95, 1))
    add_child(title)

    var subtitle = Label.new()
    subtitle.text = "BUILD  •  CONNECT  •  TEST"
    subtitle.mouse_filter = Control.MOUSE_FILTER_IGNORE
    subtitle.align = Label.ALIGN_CENTER
    subtitle.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    subtitle.margin_top = 285
    subtitle.margin_bottom = -180
    subtitle.add_color_override("font_color", Color(0.45, 0.78, 0.92))
    add_child(subtitle)

    status_label = Label.new()
    status_label.text = "Ready"
    status_label.align = Label.ALIGN_CENTER
    status_label.anchor_left = 0.0
    status_label.anchor_right = 1.0
    status_label.anchor_top = 1.0
    status_label.anchor_bottom = 1.0
    status_label.margin_left = 12
    status_label.margin_right = -12
    status_label.margin_top = -58
    status_label.margin_bottom = -8
    status_label.mouse_filter = Control.MOUSE_FILTER_IGNORE
    status_label.add_color_override("font_color", Color(1, 0.85, 0.35))
    add_child(status_label)

    var play = Button.new()
    play.text = "PLAY"
    play.rect_min_size = Vector2(260, 72)
    play.anchor_left = 0.5
    play.anchor_right = 0.5
    play.anchor_top = 0.5
    play.anchor_bottom = 0.5
    play.margin_left = -130
    play.margin_right = 130
    play.margin_top = -20
    play.margin_bottom = 52
    play.focus_mode = Control.FOCUS_NONE
    play.mouse_filter = Control.MOUSE_FILTER_STOP
    play.connect("pressed", self, "_play")
    add_child(play)
    play.raise()

func _play():
    status_label.text = "CHECK 1/4: Part.gd..."
    var part_script = ResourceLoader.load("res://scripts/Part.gd")
    if part_script == null:
        status_label.text = "LOAD FAIL: scripts/Part.gd"
        return

    status_label.text = "CHECK 2/4: Part.tscn..."
    var part_scene = ResourceLoader.load("res://scenes/Part.tscn")
    if part_scene == null:
        status_label.text = "LOAD FAIL: scenes/Part.tscn"
        return

    status_label.text = "CHECK 3/4: BuildRoom.gd..."
    var build_script = ResourceLoader.load("res://scripts/BuildRoom.gd")
    if build_script == null:
        status_label.text = "LOAD FAIL: scripts/BuildRoom.gd"
        return

    status_label.text = "CHECK 4/4: BuildRoom.tscn..."
    var target = ResourceLoader.load("res://scenes/BuildRoom.tscn")
    if target == null:
        status_label.text = "LOAD FAIL: scenes/BuildRoom.tscn"
        return

    status_label.text = "All files loaded. Opening Build Room..."
    var err = get_tree().change_scene_to(target)
    if err != OK:
        status_label.text = "SCENE SWITCH ERROR: " + str(err)
