from MaelPose import *
sys.path.insert(0,str(root/'Art'))
import HighlineReview as hr
hr.HERE=HERE
def previews():
    page=hr.Sheet(4,2,357,330)
    for i in (0,1):
        for j,(f,a) in enumerate([(0,.03),(1,.05),(82,.16),(86,-.75)]):
            page.view(4*i+j,project(i,f),look=(-1,a,.13),origin=(0,0,118),scale=1.19)
    page.save('MaelRead')
if __name__=='__main__':previews()

if __name__=='__main__':
    import math
    page=hr.Sheet(3,2,390,422)
    for i in (0,1):
        for j,d in enumerate((1300,2100,3750)):
            eye=(d/scales[i],0,166/scales[i])
            look=(-eye[0],0,120-eye[2])
            fov=math.degrees(2*math.atan(390/1920*math.tan(math.radians(47))))
            page.view(i*3+j,project(i,79),look=look,origin=eye,fov=fov)
    page.save('MaelDistance')
