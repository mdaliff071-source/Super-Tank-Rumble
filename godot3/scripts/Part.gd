extends Node2D
export(String) var part_kind = "frame"
export(String) var part_label = "Frame"
var sockets = []
var hit_radius = 58.0

func configure(kind, label):
    part_kind = kind
    part_label = label
    _rebuild()

func _ready():
    if get_child_count() == 0:
        _rebuild()

func _rebuild():
    for child in get_children():
        child.queue_free()
    sockets.clear()
    var fill = Color(0.18,0.55,0.82)
    var pts = PoolVector2Array()
    match part_kind:
        "frame":
            pts = PoolVector2Array([Vector2(-58,-20),Vector2(-42,-31),Vector2(42,-31),Vector2(58,-20),Vector2(58,20),Vector2(42,31),Vector2(-42,31),Vector2(-58,20)])
            sockets = [Vector2(-58,0),Vector2(58,0),Vector2(0,-31),Vector2(0,31)]
        "armour":
            fill = Color(0.92,0.63,0.18)
            pts = PoolVector2Array([Vector2(-52,-25),Vector2(38,-25),Vector2(55,-10),Vector2(55,25),Vector2(-42,25),Vector2(-55,10)])
            sockets = [Vector2(-52,0),Vector2(55,0),Vector2(0,-25),Vector2(0,25)]
        "engine":
            fill = Color(0.66,0.42,0.78)
            pts = PoolVector2Array([Vector2(-43,-26),Vector2(33,-26),Vector2(47,-12),Vector2(47,12),Vector2(33,26),Vector2(-43,26)])
            sockets = [Vector2(-43,0),Vector2(47,0),Vector2(0,-26),Vector2(0,26)]
        "wheel":
            fill = Color(0.22,0.25,0.30)
            pts = _circle_points(27,20)
            sockets = [Vector2.ZERO]
            hit_radius = 35
        "spring":
            fill = Color(0.20,0.75,0.66)
            pts = PoolVector2Array([Vector2(-42,-8),Vector2(-30,-20),Vector2(-18,20),Vector2(-6,-20),Vector2(6,20),Vector2(18,-20),Vector2(30,20),Vector2(42,8),Vector2(42,16),Vector2(30,28),Vector2(18,-12),Vector2(6,28),Vector2(-6,-12),Vector2(-18,28),Vector2(-30,-12),Vector2(-42,0)])
            sockets = [Vector2(-42,0),Vector2(42,8)]
        "track":
            fill = Color(0.40,0.46,0.50)
            pts = PoolVector2Array([Vector2(-62,-19),Vector2(-44,-31),Vector2(44,-31),Vector2(62,-19),Vector2(62,19),Vector2(44,31),Vector2(-44,31),Vector2(-62,19)])
            sockets = [Vector2(-44,0),Vector2(44,0)]
        "battery":
            fill = Color(0.27,0.70,0.42)
            pts = PoolVector2Array([Vector2(-39,-24),Vector2(28,-24),Vector2(39,-13),Vector2(39,24),Vector2(-39,24)])
            sockets = [Vector2(-39,0),Vector2(39,0),Vector2(0,-24),Vector2(0,24)]
        "light":
            fill = Color(0.93,0.83,0.32)
            pts = PoolVector2Array([Vector2(-30,-17),Vector2(20,-17),Vector2(30,0),Vector2(20,17),Vector2(-30,17)])
            sockets = [Vector2(-30,0),Vector2(30,0)]
        _:
            pts = PoolVector2Array([Vector2(-40,-25),Vector2(40,-25),Vector2(40,25),Vector2(-40,25)])
            sockets = [Vector2(-40,0),Vector2(40,0)]
    var shadow = Polygon2D.new()
    var shadow_pts = PoolVector2Array()
    for p in pts:
        shadow_pts.append(p+Vector2(4,6))
    shadow.polygon = shadow_pts
    shadow.color = Color(0.01,0.02,0.03,0.38)
    add_child(shadow)
    var body = Polygon2D.new()
    body.polygon = pts
    body.color = fill
    add_child(body)
    var rim = Line2D.new()
    rim.points = pts
    rim.closed = true
    rim.width = 4
    rim.default_color = Color(0.82,0.91,0.98)
    add_child(rim)
    if part_kind == "wheel":
        _circle(Vector2.ZERO,14,Color(0.56,0.63,0.68),16)
        _circle(Vector2.ZERO,5,Color(0.12,0.16,0.20),12)
        for i in range(8):
            var a = PI*2.0*float(i)/8.0
            _line(Vector2(cos(a)*16,sin(a)*16),Vector2(cos(a)*24,sin(a)*24),Color(0.75,0.80,0.83),3)
    elif part_kind == "spring":
        for i in range(6):
            var x = -27+i*10
            _line(Vector2(x,-12 if i%2==0 else 12),Vector2(x+7,12 if i%2==0 else -12),Color(0.82,0.96,0.94),3)
    else:
        _line(Vector2(-25,-8),Vector2(24,-8),Color(1,1,1,0.42),3)
        _line(Vector2(-25,12),Vector2(24,12),Color(0.03,0.10,0.17,0.25),2)
    for socket in sockets:
        _circle(socket,5,Color(0.08,0.13,0.18),12)
        _circle(socket,2,Color(0.92,0.96,1),10)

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
    for p in sockets:
        out.append(to_global(p))
    return out
