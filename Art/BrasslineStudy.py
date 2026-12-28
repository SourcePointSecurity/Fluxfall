
"""Active moving details and attachment crop checks at UI presentation scales."""
from BrasslineFit import *
def studies():
    board=Sheet(3,4,520,280)
    for i,(x,y,z) in enumerate(((48,0,2.5),(49,0,2.5),(13,-5,2),(23,0,3.6))):
        view=unit((.49,-1,-.36))
        board.view(i*3,assembled(i,.97,turn=.29,pump=1),view,origin=(x,y,z),scale=[13,9.8,8.5,9.7][i])
        board.view(i*3+1,pose(i,ads=1,modules=i+1),X,49)
        board.view(i*3+2,pose(i,pump=1,turn=.39,kick=.2,modules=i+1),X,79)
    write_png(HERE/'BrasslineCrops.png',board.width,board.height,board.pixels)
def roster():
    from PIL import Image
    canvas=Image.new('RGB',(1110,4*315),(27,33,46))
    for i,g in enumerate(RIGS):
        for kind in ['Bench','Aim']:
            im=Image.open(HERE/('Brassline'+g.title()+kind+'.png')).convert('RGBA')
            if kind=='Bench':
                x,y,X,Y=im.getbbox();assert min(x,y,im.width-X,im.height-Y)>5
                part=im.crop((x,y,X,Y))
                part.thumbnail((677,299))
                canvas.paste(part,((690-part.width)//2,315*i+(315-part.height)//2),part)
            else:
                x=im.width//2
                part=im.crop((x-209,im.height-315,x+209,im.height))
                canvas.paste(part,(692,315*i),part)
    canvas.save(HERE/'BrasslineBoard.png')
def closeups():
    from PIL import Image
    plate=Image.new('RGB',(1200,676),(21,32,48))
    for i,k in enumerate(RIGS):
        d=Image.open(HERE/('Brassline'+k.title()+'Detail.png')).convert('RGBA').resize((600,338),Image.Resampling.LANCZOS)
        plate.paste(d,(600*(i%2),338*(i//2)),d)
    plate.save(HERE/'BrasslineDetails.png')
if __name__=='__main__':
    if '--proof' in sys.argv:roster()
    elif '--detail' in sys.argv:closeups()
    else:draw();studies()
