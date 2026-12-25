extends Control

func _ready():
    var bg = ColorRect.new()
    bg.color = Color(0.025, 0.04, 0.065)
    bg.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    add_child(bg)

    var title = Label.new()
    title.text = "POLYGON VEHICLE WORKSHOP"
    title.align = Label.ALIGN_CENTER
    title.valign = Label.VALIGN_CENTER
    title.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    title.margin_bottom = -110
    title.add_color_override("font_color", Color(0.88, 0.95, 1))
    title.add_font_override("font", _make_font())
    add_child(title)

    var subtitle = Label.new()
    subtitle.text = "BUILD • CONNECT • TEST"
    subtitle.align = Label.ALIGN_CENTER
    subtitle.set_anchors_and_margins_preset(Control.PRESET_WIDE)
    subtitle.margin_top = 285
    subtitle.margin_bottom = -180
    subtitle.add_color_override("font_color", Color(0.45, 0.78, 0.92))
    add_child(subtitle)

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
    play.connect("pressed", self, "_play")
    add_child(play)

func _make_font():
    var font = DynamicFont.new()
    font.size = 30
    return font

func _play():
    get_tree().change_scene("res://scenes/BuildRoom.tscn")
