from pathlib import Path as P
import subprocess as s, numpy as np
x=np.linspace(-1,1,640,dtype='float32')[None,:];y=np.linspace(0,1,360,dtype='float32')[:,None]
for name,w,h,r in [('Laptop',1280,720,15),('ECO',1920,1080,20),('HQ',3840,2160,30)]:
 for layout in ['Single','Dual']:
  W,H=(w,h) if layout=='Single' else ((1920,540) if name=='Laptop' else (w*4//3,h*2//3));n=name+'_'+layout
  a=x*(1.55 if layout=='Dual' else 1)
  proc=s.Popen(['ffmpeg','-v','error','-y','-filter_complex_threads','1','-f','rawvideo','-pix_fmt','rgb24','-s','640x360','-framerate',str(r),'-i','-','-filter_complex',f'[0:v]scale={W}:{H}:flags=bicubic,format=yuv420p,split[v][w]','-map','[v]','-an','-c:v','libvpx-vp9','-threads','2','-row-mt','1','-tile-columns','2','-deadline','realtime','-cpu-used','7','-b:v','1900k','-crf','30','fixes/Aurora/'+n+'.webm','-map','[w]','-c:v','libx264','-preset','veryfast','-threads','2','-crf','24','-movflags','+faststart','fixes/Demo/'+n+'.mp4'],stdin=s.PIPE)
  for j in range(10*r):
   t=2*np.pi*j/(10*r)
   u=y-.53-.12*np.sin(3*a+t)-.045*np.sin(6*a-2*t)
   v=y-.37+.115*np.sin(4*a-t+.7)
   l=(np.exp(-abs(u)*6)+.18*np.exp(-abs(u)*46))*(.63+.29*np.cos(3*a-t)+.06*np.sin(35*a+2*t))
   b=np.exp(-abs(v)*5)*(.57+.3*np.cos(a*3+2*t))
   img=np.stack([6+l*7+b*77,13+l*138+b*34,33+l*119+b*115],axis=2).clip(0,255).astype('uint8')
   proc.stdin.write(img.tobytes())
  proc.stdin.close();assert proc.wait()==0;print(n,flush=True)
for path,src in [('Demo','mp4'),('Aurora','webm')]:s.check_call(['ffmpeg','-v','error','-y','-threads','1','-i','fixes/'+path+'/ECO_Single.'+src,'-frames:v','1','-vf','scale=640:360','-q:v','2','fixes/'+path+'/Cover.jpg'])
