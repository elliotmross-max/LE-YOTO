import sys,numpy as np
from pedalboard.io import AudioFile
def db(x):return 20*np.log10(np.maximum(x,1e-12))
def measure(path):
    with AudioFile(path) as f:
        sr=int(f.samplerate)
        x=f.read(f.frames).astype(float)
    y=x[np.argmax(np.mean(x*x,axis=1))]
    z=y[int(.25*sr):int(1.25*sr)] if len(y)>=1.25*sr else y
    if len(z)<8: raise ValueError('WAV too short')
    t=2*np.pi*np.arange(len(z))/(len(z)-1)
    w=.35875-.48829*np.cos(t)+.14128*np.cos(2*t)-.01168*np.cos(3*t)
    size=1<<(len(z)*8-1).bit_length()
    a=abs(np.fft.rfft((z-z.mean())*w,size))*2/w.sum()
    i=np.where((a[1:-1]>a[:-2])&(a[1:-1]>=a[2:])&(a[1:-1]>1e-7))[0]+1
    print(path,sr,'Hz',x.shape[0],'ch',len(y)/sr,'s peak %.2f RMS %.2f dBFS'%(db(abs(x).max()),db(np.sqrt(np.mean(x*x)))))
    for k in sorted(i,key=lambda k:-a[k])[:5]:
        l,m,r=db(a[k-1:k+2])
        print('  %.3f Hz  %.2f dBFS'%((k+.5*(l-r)/(l-2*m+r))*sr/size,m))
    np.savetxt(path+'.csv',np.c_[np.fft.rfftfreq(size,1/sr)[::8],db(a[::8])],fmt='%.5f',delimiter=',',header='Hz,dBFS')
for path in sys.argv[1:]:measure(path)
