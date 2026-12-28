"""Review proofs for artists. Requires Pillow. No changes to game assets."""
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
names=['Loom17','Kiln17','Haven17','Zenith17','Vesper17','Piledriver17','Harrier17','Loom163']
sheet=Image.new('RGB',(1600,800),'#121d2e')
for j,k in enumerate(names):
    with Image.open(here/('Witness'+k+'.png'))as src:
        pic=src.resize((400,400),Image.Resampling.LANCZOS)
        sheet.paste(pic,(400*(j%4),400*(j//4)),pic)
sheet.save(here/'WitnessGallery.jpg',quality=95,subsampling=0)
