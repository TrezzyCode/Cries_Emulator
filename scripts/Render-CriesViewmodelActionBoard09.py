"""Technical evidence board; identical viewport crop/scale, original PNGs retained."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont

r=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-09')
font=ImageFont.truetype(r'C:\Windows\Fonts\msyh.ttc',22)
small=ImageFont.truetype(r'C:\Windows\Fonts\msyh.ttc',17)
cases=[(11321340,'AWM 持枪'),(11502451,'开镜 · 全画面像素一致'),(12462279,'匕首动作 · 枪与手使用一致变换')]
b=Image.new('RGB',(920,1300),'#15171a');d=ImageDraw.Draw(b)
d.text((16,14),'枪械视角动作对照 · 离线记录副本',font=font,fill='#edf0f3')
d.text((16,53),'原始画面',font=small,fill='#adb3bb');d.text((478,53),'视角实验：比例 0.95 / 偏移 (+0.02, -0.10)',font=small,fill='#adb3bb')
for row,(call,label) in enumerate(cases):
    y=84+row*391
    d.text((16,y),label,font=small,fill='#edf0f3')
    for col,prefix in enumerate(['action-','comfort-action-']):
        with Image.open(r/f'{prefix}{call:010d}.png') as source:
            viewport=source.crop((0,310,892,1024)).resize((446,357),Image.Resampling.LANCZOS)
            b.paste(viewport,(12+col*460,y+27))
d.text((16,1260),'只裁去回放画布外黑边；两列使用相同比例。尚未接入实时模拟器。',font=small,fill='#adb3bb')
b.save(r/'viewmodel-action-comparison.png')
print(r/'viewmodel-action-comparison.png')
