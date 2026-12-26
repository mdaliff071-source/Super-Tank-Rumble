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
            shape_points = PoolVector2Array([Vector2(-58,-17),Vector2(-42,-31),Vector2(28,-31),Vector2(55,-19),Vector2(61,8),Vector2(48,29),Vector2(-43,29),Vector2(-61,12)])
            sockets = [Vector2(-55,0),Vector2(57,0),Vector2(0,26)]
        "yellow_armour":
            fill = Color("#f4c52e")
            shape_points = PoolVector2Array([Vector2(-60,-15),Vector2(-44,-29),Vector2(30,-29),Vector2(59,-14),Vector2(55,17),Vector2(43,30),Vector2(-45,30),Vector2(-62,11)])
            sockets = [Vector2(-56,0),Vector2(58,0),Vector2(0,28)]
        "engine":
            fill = Color("#bd6541")
            shape_points = PoolVector2Array([Vector2(-51,-21),Vector2(-39,-31),Vector2(24,-31),Vector2(36,-23),Vector2(51,-10),Vector2(51,18),Vector2(38,29),Vector2(-39,29),Vector2(-51,17)])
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
    # Layered polygon rendering: shadow, bevel, inset panels, seams and fasteners.
    var shadow = Polygon2D.new()
    var shadow_points = PoolVector2Array()
    for point in shape_points:
        shadow_points.append(point + Vector2(6,9))
    shadow.polygon = shadow_points
    shadow.color = Color(0.015,0.045,0.075,0.58)
    add_child(shadow)

    var bevel = Polygon2D.new()
    bevel.polygon = _inset_points(shape_points, 5.0)
    bevel.color = fill.darkened(0.30)
    add_child(bevel)

    var body = Polygon2D.new()
    body.polygon = _inset_points(shape_points, 8.0)
    body.color = fill
    add_child(body)

    var top_facet = Polygon2D.new()
    top_facet.polygon = PoolVector2Array([shape_points[0],shape_points[1],shape_points[2],shape_points[3],Vector2(22,-5),Vector2(-28,2)])
    top_facet.color = fill.lightened(0.30)
    add_child(top_facet)

    var lower_facet = Polygon2D.new()
    lower_facet.polygon = PoolVector2Array([Vector2(-42,12),Vector2(43,12),shape_points[5],shape_points[6],shape_points[7]])
    lower_facet.color = fill.darkened(0.24)
    add_child(lower_facet)

    var rim = Line2D.new()
    rim.points = shape_points
    rim.closed = true
    rim.width = 3.0
    rim.default_color = Color("#d9e9f0")
    add_child(rim)

    if part_kind == "wheel":
        _circle(Vector2.ZERO,29,Color("#101820"),48)
        _circle(Vector2.ZERO,25,Color("#344653"),48)
        _circle(Vector2.ZERO,20,Color("#8d9eaa"),40)
        _circle(Vector2.ZERO,16,Color("#425665"),40)
        _circle(Vector2.ZERO,11,Color("#aebdc6"),32)
        _circle(Vector2.ZERO,6,Color("#17232c"),24)
        for i in range(20):
            var a = PI*2.0*float(i)/20.0
            var p1 = Vector2(cos(a),sin(a))*22
            var p2 = Vector2(cos(a),sin(a))*28
            _line(p1,p2,Color("#c3d0d7"),2.5)
        for i in range(8):
            var a2 = PI*2.0*float(i)/8.0
            var bolt_pos = Vector2(cos(a2),sin(a2))*14
            _circle(bolt_pos,2.5,Color("#253540"),12)
            _circle(bolt_pos+Vector2(-0.6,-0.6),1.0,Color("#f0f5f7"),8)
        _circle(Vector2(-7,-8),5,Color(1,1,1,0.16),20)
    elif part_kind == "spring":
        _line(Vector2(-43,0),Vector2(43,0),Color("#263c49"),5)
        for i in range(9):
            var sx = -35.0 + i*8.7
            var sy = -13.0 if i%2==0 else 13.0
            _line(Vector2(sx,sy),Vector2(sx+8.7,-sy),Color("#d7e2e8"),5)
            _line(Vector2(sx+1,sy-1),Vector2(sx+8,-sy-1),Color("#ffffff"),1.4)
        _circle(Vector2(-42,0),7,Color("#536b79"),20)
        _circle(Vector2(42,0),7,Color("#536b79"),20)
    elif part_kind == "white_armour" or part_kind == "yellow_armour":
        var panel = Color("#b9cbd4") if part_kind == "white_armour" else Color("#d39b16")
        _poly(PoolVector2Array([Vector2(-42,-17),Vector2(-30,-25),Vector2(22,-25),Vector2(43,-13),Vector2(37,1),Vector2(-36,1)]),fill.lightened(0.22))
        _poly(PoolVector2Array([Vector2(-36,5),Vector2(39,5),Vector2(43,17),Vector2(30,24),Vector2(-32,22)]),fill.darkened(0.17))
        _line(Vector2(-37,-5),Vector2(36,-5),Color("#f4fbff",0.72),2)
        _line(Vector2(-30,10),Vector2(31,10),panel,3)
        _line(Vector2(-18,-20),Vector2(-8,-7),Color("#ffffff",0.45),2)
        for bolt in [Vector2(-46,-10),Vector2(45,-7),Vector2(-40,20),Vector2(39,20),Vector2(0,-26)]:
            _circle(bolt,4,Color("#344653"),16)
            _circle(bolt,2.2,Color("#aebdc6"),12)
            _line(bolt+Vector2(-1.1,0),bolt+Vector2(1.1,0),Color("#253540"),1)
    elif part_kind == "engine":
        _poly(PoolVector2Array([Vector2(-34,-19),Vector2(25,-19),Vector2(42,-8),Vector2(42,15),Vector2(-34,15)]),Color("#263d4b"))
        _poly(PoolVector2Array([Vector2(-30,-16),Vector2(22,-16),Vector2(35,-7),Vector2(35,1),Vector2(-30,1)]),Color("#718b99"))
        for fin in range(6):
            var fx = -24 + fin*10
            _poly(PoolVector2Array([Vector2(fx,-14),Vector2(fx+4,-14),Vector2(fx+4,13),Vector2(fx,13)]),Color("#d2e0e6"))
            _line(Vector2(fx+4,-12),Vector2(fx+4,12),Color("#344b59"),1.5)
        _circle(Vector2(-39,0),10,Color("#1c2b35"),28)
        _circle(Vector2(-39,0),5,Color("#91a7b3"),20)
        _circle(Vector2(-39,0),2,Color("#263c49"),12)
        _line(Vector2(36,-9),Vector2(50,-9),Color("#d7e2e8"),6)
        _line(Vector2(36,8),Vector2(50,8),Color("#435b69"),6)
        _poly(PoolVector2Array([Vector2(-12,18),Vector2(15,18),Vector2(19,26),Vector2(-16,26)]),Color("#536b78"))
        for bolt in [Vector2(-42,-23),Vector2(39,-20),Vector2(-40,21),Vector2(39,21)]:
            _circle(bolt,3.5,Color("#253844"),14)
            _circle(bolt,1.5,Color("#dce8ed"),10)
    elif part_kind == "frame":
        _poly(PoolVector2Array([Vector2(-49,-20),Vector2(47,-20),Vector2(47,-11),Vector2(-49,-11)]),Color("#9bdcff"))
        _poly(PoolVector2Array([Vector2(-49,11),Vector2(47,11),Vector2(47,20),Vector2(-49,20)]),Color("#123d59"))
        for hole_x in [-36,-18,0,18,36]:
            _circle(Vector2(hole_x,0),8,Color("#123b57"),20)
            _circle(Vector2(hole_x,0),4,Color("#69b7df"),16)
            _circle(Vector2(hole_x,0),1.8,Color("#e7f8ff"),12)
        _line(Vector2(-48,-27),Vector2(48,-27),Color("#d6f1ff"),2)
    elif part_kind == "track":
        _poly(PoolVector2Array([Vector2(-49,-20),Vector2(49,-20),Vector2(49,20),Vector2(-49,20)]),Color("#202e38"))
        for tread in range(9):
            var tx = -45 + tread*11
            _poly(PoolVector2Array([Vector2(tx,-27),Vector2(tx+7,-27),Vector2(tx+10,-19),Vector2(tx+2,-17)]),Color("#a9b8c0"))
            _poly(PoolVector2Array([Vector2(tx,27),Vector2(tx+7,27),Vector2(tx+10,19),Vector2(tx+2,17)]),Color("#a9b8c0"))
        _line(Vector2(-48,-20),Vector2(48,-20),Color("#e1e9ed"),2)
        _line(Vector2(-48,20),Vector2(48,20),Color("#53636e"),2)
    else:
        _line(Vector2(-34,-10),Vector2(34,-10),Color("#ffffff",0.55),3)
        _line(Vector2(-34,13),Vector2(34,13),Color("#152b38",0.38),2)
        for bx in [-34,34]:
            _circle(Vector2(bx,-16),3.5,Color("#263b4b"),14)
            _circle(Vector2(bx,-16),1.4,Color("#e5f4fa"),10)
            _circle(Vector2(bx,16),3.5,Color("#263b4b"),14)
            _circle(Vector2(bx,16),1.4,Color("#e5f4fa"),10)

    for socket in sockets:
        _circle(socket,7,Color("#142b3b"),20)
        _circle(socket,4,Color("#6c8998"),16)
        _circle(socket,2,Color("#f4fbff"),12)

func _inset_points(points, amount):
    var center = Vector2.ZERO
    for p in points:
        center += p
    center /= max(1,points.size())
    var result = PoolVector2Array()
    for p in points:
        var direction = center - p
        if direction.length() > 0.001:
            result.append(p + direction.normalized()*amount)
        else:
            result.append(p)
    return result

func _poly(points, color):
    var poly = Polygon2D.new()
    poly.polygon = points
    poly.color = color
    add_child(poly)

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
