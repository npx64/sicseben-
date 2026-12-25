# Draws the four app icons.
from PIL import Image, ImageDraw, ImageFont
F='digits67.ttf'
def base(c,r=52):
    im=Image.new('RGBA',(1024,1024));d=ImageDraw.Draw(im);d.rounded_rectangle((64,64,960,960),r*4,fill=c);return im,d
def save(im,n): im.resize((256,256),Image.LANCZOS).save(n,sizes=[(s,s) for s in(16,24,32,48,64,128,256)])
im,d=base('#39424E',36); d.rounded_rectangle((180,170,844,370),40,fill='#BFE6D8')
for r in range(3):
    for c in range(3): d.rounded_rectangle((180+c*232,440+r*150,380+c*232,560+r*150),30,fill='#F2A65A' if c==2 else '#E8ECF1')
save(im,'calc.ico')
f=ImageFont.truetype(F,560)
im,d=base('#5B4BD6'); d.rounded_rectangle((190,190,834,834),90,fill='#F7F5FF'); d.text((512,500),'67',font=ImageFont.truetype(F,480),anchor='mm',fill='#2A2060'); save(im,'keys.ico')
im,d=base('#FFD23F'); d.text((512,500),'67',font=f,anchor='mm',fill='black',stroke_width=46,stroke_fill='white'); d.text((512,500),'67',font=f,anchor='mm',fill='black'); save(im,'clicks.ico')
im,d=base('#111418'); d.text((330,540),'6',font=f,anchor='mm',fill='#FF5D8F'); d.text((700,460),'7',font=f,anchor='mm',fill='#4DE1C1'); save(im,'term.ico')
