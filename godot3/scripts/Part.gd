extends Node2D
export(String) var part_kind = "frame"
export(String) var part_label = "Frame"
var sockets = []
var hit_radius = 58.0
var shape_points = PoolVector2Array()

func configure(kind, label):
    part_kind = kind
    part_label = label
    _rebuild()

func _ready():
    _rebuild()

func _rebuild():
    for child in get_children():
        child.queue_free()
    sockets.clear()
    var fill = Color("#238bc9")
    shape_points = PoolVector2Array()
    match part_kind:
        "frame":
            shape_points = PoolVector2Array([Vector2(-60,-22),Vector2(-48,-34),Vector2(46,-34),Vector2(60,-20),Vector2(60,20),Vector2(46,34),Vector2(-48,34),Vector2(-60,22)])
            sockets = [Vector2(-60,0),Vector2(60,0),Vector2(0,-34),Vector2(0,34)]
        "white_armour":
            fill = Color("#e8f1f4")
            shape_points = PoolVector2Array([Vector2(-55,-28),Vector2(38,-28),Vector2(57,-12),Vector2(57,26),Vector2(-42,26),Vector2(-57,10)])
            sockets = [Vector2(-55,0),Vector2(57,0),Vector2(0,26)]
        "yellow_armour":
            fill = Color("#f4c52e")
            shape_points = PoolVector2Array([Vector2(-56,-25),Vector2(42,-25),Vector2(58,-8),Vector2(48,28),Vector2(-45,28),Vector2(-58,8)])
            sockets = [Vector2(-56,0),Vector2(58,0),Vector2(0,28)]
        "engine":
            fill = Color("#bd6541")
            shape_points = PoolVector2Array([Vector2(-45,-28),Vector2(34,-28),Vector2(49,-14),Vector2(49,14),Vector2(34,28),Vector2(-45,28)])
            sockets = [Vector2(-45,0),Vector2(49,0)]
        "wheel":
            fill = Color("#333b45")
            shape_points = _circle_points(30,32)
            sockets = [Vector2.ZERO]
            hit_radius = 38
        "spring":
            fill = Color("#36b9a4")
            shape_points = PoolVector2Array([Vector2(-42,-7),Vector2(-30,-23),Vector2(-18,23),Vector2(-6,-23),Vector2(6,23),Vector2(18,-23),Vector2(30,23),Vector2(42,7),Vector2(42,17),Vector2(30,33),Vector2(18,-13),Vector2(6,33),Vector2(-6,-13),Vector2(-18,33),Vector2(-30,-13),Vector2(-42,3)])
            sockets = [Vector2(-42,0),Vector2(42,10)]
        "track":
            fill = Color("#586b78")
            shape_points = PoolVector2Array([Vector2(-64,-20),Vector2(-48,-33),Vector2(48,-33),Vector2(64,-20),Vector2(64,20),Vector2(48,33),Vector2(-48,33),Vector2(-64,20)])
            sockets = [Vector2(-48,0),Vector2(48,0)]
        "battery":
            fill = Color("#4caf68")
            shape_points = PoolVector2Array([Vector2(-42,-25),Vector2(30,-25),Vector2(42,-13),Vector2(42,25),Vector2(-42,25)])
            sockets = [Vector2(-42,0),Vector2(42,0)]
        "light":
            fill = Color("#f7dc52")
            shape_points = PoolVector2Array([Vector2(-32,-19),Vector2(20,-19),Vector2(32,0),Vector2(20,19),Vector2(-32,19)])
            sockets = [Vector2(-32,0),Vector2(32,0)]
        "connector":
            fill = Color("#d75c9b")
            shape_points = PoolVector2Array([Vector2(-28,-17),Vector2(28,-17),Vector2(35,0),Vector2(28,17),Vector2(-28,17),Vector2(-35,0)])
            sockets = [Vector2(-35,0),Vector2(35,0)]
        _:
            shape_points = PoolVector2Array([Vector2(-40,-25),Vector2(40,-25),Vector2(40,25),Vector2(-40,25)])
            sockets = [Vector2(-40,0),Vector2(40,0)]
    hit_radius = 72
    if part_kind == "wheel":
        hit_radius = 38
    var shadow = Polygon2D.new()
    var shadow_points = PoolVector2Array()
    for point in shape_points:
        shadow_points.append(point + Vector2(5,7))
    shadow.polygon = shadow_points
    shadow.color = Color(0.02,0.08,0.13,0.42)
    add_child(shadow)
    var body = Polygon2D.new()
    body.polygon = shape_points
    body.color = fill
    add_child(body)
    var facet = Polygon2D.new()
    facet.polygon = PoolVector2Array([shape_points[0],shape_points[1],shape_points[2],Vector2(12,-5)])
    facet.color = Color(1,1,1,0.24)
    add_child(facet)
    var rim = Line2D.new()
    rim.points = shape_points
    rim.closed = true
    rim.width = 4
    rim.default_color = Color("#e9f8ff")
    add_child(rim)
    if part_kind == "wheel":
        _circle(Vector2.ZERO,25,Color("#151e27"),32)
        _circle(Vector2.ZERO,21,Color("#465866"),32)
        _circle(Vector2.ZERO,16,Color("#9eafbb"),32)
        _circle(Vector2.ZERO,12,Color("#526674"),24)
        _circle(Vector2.ZERO,6,Color("#17232d"),20)
        for i in range(16):
            var a = PI*2.0*float(i)/16.0
            _line(Vector2(cos(a)*23,sin(a)*23),Vector2(cos(a)*29,sin(a)*29),Color("#aab9c3"),3)
            _circle(Vector2(cos(a)*12,sin(a)*12),1.8,Color("#e4edf2"),8)
        _circle(Vector2(-6,-7),4,Color(1,1,1,0.20),16)
    elif part_kind == "spring":
        for i in range(7):
            var x = -30+i*9
            _line(Vector2(x,-12 if i%2==0 else 12),Vector2(x+7,12 if i%2==0 else -12),Color("#e4fff8"),3)
    else:
        _line(Vector2(-25,-9),Vector2(24,-9),Color(1,1,1,0.55),3)
        _line(Vector2(-25,14),Vector2(24,14),Color(0,0,0,0.18),2)
        for bx in [-34, 34]:
            _circle(Vector2(bx,-16),3.2,Color("#263b4b"),12)
            _circle(Vector2(bx,-16),1.2,Color("#e5f4fa"),8)
            _circle(Vector2(bx,16),3.2,Color("#263b4b"),12)
            _circle(Vector2(bx,16),1.2,Color("#e5f4fa"),8)
        _line(Vector2(-34,0),Vector2(34,0),Color(0.04,0.12,0.19,0.18),2)
    for socket in sockets:
        _circle(socket,6,Color("#142b3b"),16)
        _circle(socket,2.5,Color("#f4fbff"),12)

func _circle_points(radius,count):
    var arr = PoolVector2Array()
    for i in range(count):
        var a = PI*2.0*float(i)/float(count)
        arr.append(Vector2(cos(a),sin(a))*radius)
    return arr

func _circle(pos,radius,color,count):
    var poly = Polygon2D.new()
    var points = PoolVector2Array()
    for i in range(count):
        var a = PI*2.0*float(i)/float(count)
        points.append(pos+Vector2(cos(a),sin(a))*radius)
    poly.polygon = points
    poly.color = color
    add_child(poly)

func _line(a,b,color,width):
    var line = Line2D.new()
    line.points = PoolVector2Array([a,b])
    line.width = width
    line.default_color = color
    add_child(line)

func get_world_sockets():
    var out = []
    for point in sockets:
        out.append(to_global(point))
    return out
