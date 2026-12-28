import sys,struct,numpy as np
from PIL import Image
from scipy import ndimage as nd
def load(p):
    b=open(p,'rb').read(); W,H=struct.unpack('ii',b[:8]); n=W*H*10; a=np.frombuffer(b,np.float32,n,8).reshape(H,W,10).copy(); k=struct.unpack('i',b[8+4*n:12+4*n])[0]; return a,np.frombuffer(b,np.float32,k*5,12+4*n).reshape(k,5)
def denoise(a,it=4,s=1.0):
    alb=np.maximum(a[...,3:6],.012); I=a[...,:3]/alb; N=a[...,6:9]; Z=a[...,9]
    K=[1/16,1/4,3/8,1/4,1/16]
    for i in range(it):
        st=1<<i; lum=I@np.array([.3,.6,.1],np.float32); sig=np.sqrt(np.maximum(nd.gaussian_filter(lum*lum,1.2)-nd.gaussian_filter(lum,1.2)**2,0))+1e-3
        out=np.zeros_like(I); w0=np.zeros(lum.shape,np.float32)
        for dy in range(-2,3):
            for dx in range(-2,3):
                q=lambda x:np.roll(x,(dy*st,dx*st),(0,1))
                w=K[dy+2]*K[dx+2]*np.exp(-np.abs(q(lum)-lum)/(s*2.2*sig+.02*lum+1e-4))*np.maximum((q(N)*N).sum(-1),0)**24*np.exp(-np.abs(q(Z)-Z)/(.03*st+.02))
                w*=np.exp(-np.abs(q(alb)-alb).sum(-1)/.10); w=w+(1e-4 if dx==0 and dy==0 else 0); out+=w[...,None]*q(I); w0+=w
        I=out/w0[...,None]
    return I*alb
def flame(img,Z,f,sc):
    H,W=Z.shape; x,y,s,z,seed=f; yy,xx=np.mgrid[0:H,0:W]; u=(xx-x)/s; w=(y-yy)/s   # w up
    t=np.clip(w/2.3,0,1); bend=.16*np.sin(w*1.7+seed)*t+.05*np.sin(w*4+seed*2)*t; r=.46*np.sin(np.pi*np.clip(t,0,1)**.62)**.9*(1-t*.55)+1e-3
    d=np.abs(u-bend)/r; body=np.clip(1-d,0,1)**.75*(w>0)*(w<2.3); core=np.clip(1-d*1.7,0,1)*np.clip(1-t*1.5,0,1)
    vis=(Z>z-.5).astype(float); vis=nd.gaussian_filter(vis,.7)
    c=np.stack([body**.9*3.0+core*2.2,body**1.7*1.75+core*1.5,body**3.2*.55+core*.55],-1)*vis[...,None]
    blue=np.exp(-((u)**2*18+(w-.12)**2*40))*vis; c+=blue[...,None]*np.array([.1,.2,.6]); return img*(1-np.clip(body,0,1)[...,None]*vis[...,None]*.85)+c*sc
def finish(p,out,exposure=1.0,it=4,bloom=.14,vig=.42):
    a,fl=load(p); img=denoise(a,it) if it else a[...,:3]; H,W=img.shape[:2]
    for f in fl: img=flame(img,a[...,9],f,1.0)
    b=sum(nd.gaussian_filter(np.maximum(img-.55,0),(k*W/960,k*W/960,0))*w for k,w in((4,.5),(14,.32),(46,.30)))
    img=img+b*bloom*5; yy,xx=np.mgrid[0:H,0:W]; rr=np.hypot((xx/W-.5)*1.05,(yy/H-.5)*1.0); img*=(1-vig*np.clip(rr*1.45-.28,0,1)**1.4)[...,None]
    x=img*exposure; x=(x*(2.51*x+.03))/(x*(2.43*x+.59)+.14); x=np.clip(x,0,1)**(1/2.2)
    x=np.clip(x+(np.random.default_rng(1).normal(0,.006,(H,W,1))),0,1); Image.fromarray((x*255+.5).astype(np.uint8)).save(out)
if __name__=='__main__': finish(sys.argv[1],sys.argv[2],float(sys.argv[3]) if len(sys.argv)>3 else 1.0)
