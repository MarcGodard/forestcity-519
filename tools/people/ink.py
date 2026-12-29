# Four black ink drawings share a map, wrist at the bottom.
def tattoos():
    from PIL import ImageDraw, ImageFilter
    from math import sin, cos, pi
    rng=np.random.default_rng(42)
    sheets=[]
    def paper():
        im=Image.new('L',(1024,1024))
        sheets.append(im)
        return ImageDraw.Draw(im)
    def line(p,w=3,c=228):
        d.line([(512+2*x,1024-2*y) for x,y in p],c,round(2*w),joint='curve')
    def patch(p,c=215):
        d.polygon([(512+2*x,1024-2*y) for x,y in p],c)
    def arc(x,y,r,w=3,c=230):
        line([(x+r*cos(a),y+r*sin(a)) for a in np.linspace(0,2*pi,160)],w,c)
    def turn(x,y,a,u,v):
        return x+cos(a)*u-sin(a)*v,y+sin(a)*u+cos(a)*v

    # Wild roses and serrated leaves.
    d=paper()
    line([(5,428),(-70,291),(1,133),(72,292),(5,428)],2.4,171)
    line([(8+30*sin(7*t+.1),114+308*t) for t in np.linspace(0,1,90)],5)
    line([(28,213),(-18,260),(-63,270)],3)
    def leaf(x,y,a,n):
        def at(t,b):
            return turn(x,y,a,t*n,(.26+.029*sin(t*37))*n*sin(pi*t)**.84*b)
        p=[at(t,b) for b in (1,-1) for t in np.linspace(0,1,38)[::b]]
        patch(p,117)
        line(p,2.6)
        line([(x,y),at(1,0)],2,246)
        for b in (-1,1):
            for i in range(6):
                line([at(.12*i,0),at(.12*i+.25,b)],1.4,191)
    for q in [(24,199,-1.81,57),(25,186,-.55,50),(25,208,1.,56),(-22,259,2.94,54),
              (-16,317,2.48,62),(-13,325,1.8,65),(1,373,1.48,73),(20,365,.68,63),
              (-43,266,2.13,46),(-41,265,-2.64,44),(32,260,.26,52)]:
        leaf(*q)
    def rose(x,y,r):
        for layer in (1,.65,.36):
            for i in range(5):
                j=i*2*pi/5+layer*4.2
                p=[]
                for a in np.linspace(-pi,pi,55):
                    b=layer*r*(.56+.41*cos(a)-.063*cos(5*a))
                    p.append(turn(x,y,j,b,layer*r*.49*sin(a)))
                patch(p,13)
                line(p,3.5)
                for v in np.linspace(-1,1,15):
                    line([turn(x,y,j,r*layer*.23,0),turn(x,y,j,r*layer*rng.uniform(.43,.74),r*layer*.39*v)],1.4,125)
        arc(x,y,r*.09,6)
    rose(-6,337,58)
    rose(26,260,37)
    rose(-17,216,28)

    # Distant shore with spruce silhouettes and broken reflections.
    d=paper()
    arc(4,318,69,2,182)
    arc(31,344,17,5)
    for back in (True,False):
        for x in range(-122,120,4):
            top=int((87 if back else 55)+19*sin(x*.05+back)+rng.uniform(-6,5))
            line([(x,243),(x,243+top)],3.7,50 if back else 93)
    def spruce(x,n,c):
        line([(x,237),(x+.7,242+n)],2.5,c)
        for t in np.linspace(.01,.95,int(.24*n)):
            y=242+n*(1-t)
            for b in (-1,1):
                w=b*n*(.024+.146*t)*rng.uniform(.56,1.08)
                patch([(x,y),(x+w*.67,y-6),(x+w,y-rng.uniform(8,19)),(x,y-8)],c)
    for x in range(-122,129,9):spruce(x,rng.uniform(32,83),133)
    for x,n in [(-94,93),(-65,84),(-47,139),(-19,185),(7,91),(27,67),(55,111),(83,70),(99,95)]:spruce(x,n,236)
    for i in range(132):
        t=rng.random()
        x=rng.uniform(-106,106)*(1-t)-21*t
        y=238-t*117
        line([(x-15,y),(x+rng.uniform(1,31),y)],rng.uniform(1,4),int(229-135*t))
    line([(-129,239),(128,239)],6)

    # Compass rose with alternating light and dark points.
    d=paper()
    arc(0,288,79,2.3)
    arc(0,288,65,4)
    for i in range(64):
        a=i*pi/32
        line([turn(0,288,a,67,0),turn(0,288,a,76 if i%2 else 82,0)],2 if i%2 else 3)
    for i in (1,3,5,7,0,2,4,6):
        a=i*pi/4
        n=65 if i%2 else 155 if i%4 else 103
        tip=turn(0,288,a,n,0)
        patch([tip,turn(0,288,a,18,-15),turn(0,288,a,18,15)],242)
        patch([turn(0,288,a,n-14,2),turn(0,288,a,20,2),turn(0,288,a,21,12)],0)
    arc(0,288,16,8)
    arc(0,288,7,8)
    for b in (-1,1):
        for y,w in [(133,6),(147,3),(160,2)]:arc(0,288+b*y,w,3)

    d=paper()
    for y,w in [(312,5),(336,27),(361,7),(374,3)]:
        line([(-257,y),(257,y)],w,245)
    return np.stack([np.asarray(im.filter(ImageFilter.GaussianBlur(1.55)).resize((512,512),Image.Resampling.LANCZOS),float)[::-1]/255 for im in sheets],-1)

tex('ink',tattoos(),.59)
