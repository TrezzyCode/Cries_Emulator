"""Assemble real offline replay screenshots for the four requested directions."""
from pathlib import Path
import json
from PIL import Image,ImageDraw,ImageFont

root=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-04\four-directions-v1')
state=json.loads((root/'state.json').read_text())
assert state['status']=='complete' and all(state['results'][k]['passed'] for k in ('up','down','left','right'))
fontpath=Path(r'C:\Windows\Fonts\msyh.ttc')
font=ImageFont.truetype(str(fontpath),24)
small=ImageFont.truetype(str(fontpath),17)
board=Image.new('RGB',(1280,1184),(17,18,20));draw=ImageDraw.Draw(board)
draw.text((18,10),'真实离线渲染对照 · 四向位置测试 · 枪械大小保持不变',font=font,fill=(236,238,241))
for i,(key,label) in enumerate((('up','向上'),('down','向下'),('left','向左'),('right','向右'))):
    im=Image.open(root/key/'image-0023834995.png').convert('RGB')
    im=im.crop((0,310,892,1024));im.thumbnail((640,512))
    x=(i%2)*640;y=50+(i//2)*550
    draw.text((x+16,y),label,font=font,fill=(236,238,241))
    board.paste(im,(x,y+28))
draw.text((18,1155),'仅单把步枪的冻结训练场样本；尚未接入实时模拟器。',font=small,fill=(181,185,192))
board.save(root/'four-directions-comparison.png')
print(root/'four-directions-comparison.png')
