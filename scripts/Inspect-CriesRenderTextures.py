"""Render a PRIVATE diagnostic material board; never creates a draw allowlist."""
import argparse,json,math
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('audit_directory',type=Path)
    parser.add_argument('output_directory',type=Path)
    args=parser.parse_args()
    audit=args.audit_directory.resolve();out=args.output_directory.resolve()
    rows=[];seen=set()
    for line in (audit/'program-events.jsonl').read_text(encoding='utf-8-sig').splitlines():
        item=json.loads(line);texture=item.get('texture')
        if item.get('kind')!=8 or not isinstance(texture,dict):continue
        name=texture['preview'];width=texture['previewWidth'];height=texture['previewHeight']
        if Path(name).name!=name or not name.endswith('.rgba') or not(0<width<=120 and 0<height<=120):raise ValueError('Invalid private preview')
        key=(item['vertex'],item['fragment'],name)
        if key in seen:continue
        seen.add(key);pixels=(audit/name).read_bytes()
        if len(pixels)!=width*height*4:raise ValueError('Preview byte count differs')
        rows.append({'index':len(rows)+1,'vertex':item['vertex'],'fragment':item['fragment'],'texture':texture,'image':Image.frombytes('RGBA',(width,height),pixels).transpose(Image.Transpose.FLIP_TOP_BOTTOM)})
    if not rows:raise SystemExit('No texture previews recorded; no filtering candidate was created.')
    out.mkdir(parents=True,exist_ok=True)
    font=ImageFont.load_default();cols=5;cell_w=240;cell_h=200
    for page in range(math.ceil(len(rows)/20)):
        group=rows[page*20:(page+1)*20];board=Image.new('RGB',(cols*cell_w,math.ceil(len(group)/cols)*cell_h),(23,25,28));draw=ImageDraw.Draw(board)
        for index,row in enumerate(group):
            x=index%cols*cell_w;y=index//cols*cell_h
            for cy in range(0,144,12):
                for cx in range(0,216,12):draw.rectangle((x+12+cx,y+10+cy,x+23+cx,y+21+cy),fill=(65,68,73) if (cx//12+cy//12)%2 else (36,39,44))
            image=row['image'].copy();image.thumbnail((208,136),Image.Resampling.NEAREST)
            board.paste(image,(x+12+(216-image.width)//2,y+10+(144-image.height)//2),image)
            t=row['texture'];label=f"{row['index']:02d}  P{t['program']} T{t['texture']}  {t['baseWidth']}x{t['baseHeight']}\n{row['fragment'][:20]}\nUNREVIEWED / NO DRAWS SKIPPED"
            draw.multiline_text((x+12,y+158),label,font=font,fill=(222,227,235),spacing=3)
        board.save(out/f'materials-{page+1:02d}.png')
    report={'schema':1,'purpose':'Private material review only; sampled mip hash/object IDs are not a stable resource generation or filtering permission','count':len(rows),'entries':[{k:v for k,v in row.items() if k!='image'} for row in rows]}
    (out/'materials.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(json.dumps({'count':len(rows),'pages':math.ceil(len(rows)/20),'gameDrawsSkipped':0}))

if __name__=='__main__':main()
