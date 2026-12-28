# Fluxfall â€¢ temporal courier

The cover follows Echo through the waterworks at sunset. The courier carries a Bobbin marksman rifle and balances a time dial over the open hand. The banner leaves room on the left for the offline start page. The portrait retains the running silhouette.

## Files

- Banner.png and BannerClean.png are 2560 by 1080. Cover.png and CoverClean.png are 1600 by 2200. Clean versions omit the title.
- Pennant.png is the 1024-pixel launcher mark. Pennant.ico contains seven square sizes from 16 to 256 pixels. Brand.png is a transparent vector-derived wordmark. All logo contours are drawn in code using the game's split pennant. No external font required.
- Splash600.png and Splash1200.png are 3-to-1 RGB crops for layout tests. Convert to the target splash format if needed.
- Showcase.blend contains the static promotional pose and a separate environment scene with editable cameras, lights and materials. Courier.png and Canal.png are the original transparent Cycles plates. ReleaseSheet.png compares the final layouts.

## Reproduce

Keep the scripts in a subfolder of the extracted source tree such as Art/Showcase. The scene generator locates Art/Afterimage.blend and Content/Models by walking up from its own directory. It imports Echo from the pursuit animation, poses the head and arms for this shot and seats the actual Bobbin, Argent and Cistern meshes. The weapon scale, posture, illumination and layout are specific to the illustration. The game animation and maps are unchanged.

Use Blender 5.3.1, Python 3.10 or later with NumPy and Pillow. From this folder run the following commands in order. Copy aside any hand-edited scene first. The first command regenerates the master and plates. If you edit and render the two plates manually, use only the last two commands to retain those edits.

~~~powershell
blender -b --factory-startup -t 2 --python-exit-code 1 -P Showcase.py
python -B Prints.py
python -B ReleaseCheck.py
~~~

For an initial review, append -- --draft to the Blender command and --draft to Prints.py. This renders lower-resolution passes. ReleaseCheck.py expects the full-size artwork. Prints.py uses the two passes, custom gradient and line artwork, a stepped afterimage, lamp accents and a fixed random seed for the airborne sparks. No imported references, stock models or generated image-service assets are used.
