
const N=1500,H=.09,CS2=.04,DT=.006,SOFT=.035,ACC=.06,RHOS=5;
let G,S,time;
function reset(){
  time=0;S=[];G=[];
  // random large-scale swirls; no star positions are chosen
  const modes=[...Array(14)].map(()=>{const k=[0,1,2].map(()=>(Math.random()-.5)*7),a=[0,1,2].map(()=>Math.random()-.5);
    const d=(a[0]*k[0]+a[1]*k[1]+a[2]*k[2])/(k[0]**2+k[1]**2+k[2]**2+1e-9);return{k,a:a.map((v,i)=>v-d*k[i]),p:Math.random()*7}});
  while(G.length<N){const x=Math.random()*2-1,y=Math.random()*2-1,z=Math.random()*2-1;if(x*x+y*y+z*z>1)continue;
    const g={x,y,z,u:0,v:0,w:0,m:1/N,r:.25};
    for(const o of modes){const s=Math.sin(o.k[0]*x+o.k[1]*y+o.k[2]*z+o.p)*.45;g.u+=o.a[0]*s;g.v+=o.a[1]*s;g.w+=o.a[2]*s}
    G.push(g)}
}
function step(){
  const all=G.concat(S),n=all.length,ng=G.length,h2=H*H,norm=315/(64*Math.PI*H**9);
  for(const p of all){p.ax=p.ay=p.az=0;p.nr=p.m*norm*h2**3}
  for(let i=0;i<n;i++){const p=all[i];for(let j=i+1;j<n;j++){const q=all[j],dx=q.x-p.x,dy=q.y-p.y,dz=q.z-p.z,r2=dx*dx+dy*dy+dz*dz;
    const s=r2+SOFT*SOFT;let f=1/(s*Math.sqrt(s)),fp=f*q.m,fq=f*p.m;
    if(r2<h2&&j<ng){const w=norm*(h2-r2)**3;p.nr+=q.m*w;q.nr+=p.m*w;
      const r=Math.sqrt(r2)+1e-6,appr=((q.u-p.u)*dx+(q.v-p.v)*dy+(q.w-p.w)*dz)/r;
      const P=CS2*(1/Math.max(p.r,.2)+1/Math.max(q.r,.2))+(appr<0?-appr*.5/Math.max(p.r+q.r,.4):0);
      const k=P*45/(Math.PI*H**6)*(H-r)**2/r;fp-=k*q.m;fq-=k*p.m}
    p.ax+=dx*fp;p.ay+=dy*fp;p.az+=dz*fp;q.ax-=dx*fq;q.ay-=dy*fq;q.az-=dz*fq}}
  for(const p of all){p.u+=p.ax*DT;p.v+=p.ay*DT;p.w+=p.az*DT;p.x+=p.u*DT;p.y+=p.v*DT;p.z+=p.w*DT;p.r=p.nr}
  for(const s of S)s.age+=DT;
  const eat=(s,g)=>{const M=s.m+g.m;for(const k of['x','y','z','u','v','w'])s[k]=(s[k]*s.m+g[k]*g.m)/M;s.m=M};
  G=G.filter(g=>{for(const s of S){const d=(g.x-s.x)**2+(g.y-s.y)**2+(g.z-s.z)**2;
      if(d<ACC*ACC&&(g.u-s.u)**2+(g.v-s.v)**2+(g.w-s.w)**2<2*(s.m+g.m)/Math.sqrt(d+SOFT*SOFT)){eat(s,g);return false}}
    if(g.r>RHOS&&S.every(s=>(g.x-s.x)**2+(g.y-s.y)**2+(g.z-s.z)**2>4*ACC*ACC)){S.push({...g,age:0});return false}
    return true});
  time+=DT;
}
