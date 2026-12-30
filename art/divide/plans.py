"""Station sections in metres. West, east, soffit, start, end."""
sections=[
 [(-10,10,19,-20,-12),(-8,11,21,-12,-4),(-11,9,24,-4,6),(-7,9,18,6,11),(-8,7,17,11,20)],
 [(-8,9,21,-20,-10),(-11,11,25,-10,3),(-9,7,20,3,8),(-8,6,19,8,16),(-7,4,18,16,20)],
 [(-9,5,19,-20,-9),(-11,8,18,-9,-3),(-7,10,20,-3,7),(-8,11,23,7,20)]]
def write_plan(out,source):
    with (out/'hulls.txt').open('w') as f:
        for i,bays in enumerate(sections):
            def part(x,y,z,X,Y,Z,t=4,latch=0):
                print(i,x,y,z,X,Y,Z,t,2 if t==63 else 1.2,latch,file=f)
            m=[120,131,122][i]
            for west,east,h,z,Z in bays:
                part(-12,-2,z,west,h,Z,m)
                part(east,-2,z,12,h,Z,m)
                part(west,h-.48,z,east,h,Z,4)
            for z,y,h in [(-20,0,bays[0][2]),(19.35,12,bays[-1][2])]:
                part(-12,y,z,-2.1,h,z+.65,m)
                part(2.1,y,z,12,h,z+.65,m)
                part(-2.1,y+3.8,z,2.1,h,z+.65,4)
                part(-2.1,y+3.6,z-.12,2.1,y+3.77,z+.75,63)
            part(-2.1,12,19.45,2.1,15.6,19.82,4,1<<i)
            part(-1.9,0,-11.2,1.9,5,-10.4,110,8<<i)
            part(-5.9,12,14,-3.1,13,15.4)
            part(-5.6,13,14.35,-3.4,14.65,15.3)
            part(-5.5,13.1,14.28,-3.5,14.55,14.35,16+i)
            if i==0:
                for x in [4.8,6.8,8.8]:part(x-.87,0,-17,x+.87,3,-13)
                part(1.9,0,-11.2,10,7,-10.4,m)
                part(-7,0,7,-1,15,8,m)
                part(-1,8,7,1,15,8,4)
                for x in (-9,8):
                    for z in (-1,2):part(x-.98,-1,z-.98,x+.98,6,z+.98)
            elif i==1:
                part(6.55,0,-9,10.6,4,-1)
                part(-8,0,-11.2,-1.9,6,-10.4,4)
                for j in range(3):
                    part(-7+j*1.53,0,-19,-5.6+j*1.53,1.5+j*.4,-16,24)
                part(1,0,6.8,7,16,8,4)
                part(-9,0,8,-7,17,12,m)
            else:
                part(7.5,0,-2,9.5,7,6)
                part(1.9,0,-11.2,5,8,-10.4,m)
                for x in [4.9,6.9,8.9]:
                    part(x-.86,12,14,x+.86,16,18)
                    for j in range(4):part(x-.73,12.2+j*.9,13.9,x+.73,12.95+j*.9,14,17+j%2)
                part(-8,0,8,2,16,8.75,4)
                part(-9,0,-4,-7,7,0,m)
        f.write((source/'landings.txt').read_text())
