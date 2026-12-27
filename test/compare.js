// Runs the C build and the original JavaScript physics from the same start state.
const fs=require('fs'),path=require('path');
const page=fs.readFileSync(path.join(__dirname,'../index.html'),'utf8');
const code=page.match(/<script id="sim">([\s\S]*?)<\/script>/)[1];
const c=new Function(code+';return {reset,step,state:()=>({G,S})}')();
const orig=fs.readFileSync(path.join(__dirname,'original_sim.js'),'utf8');
const j=new Function(orig+';return {reset,step,load:(g)=>{G=g;S=[]},state:()=>({G,S})}')();
c.reset();j.reset();j.load(c.state().G.map(o=>({...o})));
for(let i=1;i<=200;i++){c.step();j.step();
  if(i%50===0){const a=c.state(),b=j.state();
    const d=a.S.length===b.S.length?Math.max(0,...a.S.map((s,k)=>Math.abs(s.x-b.S[k].x))):NaN;
    console.log(`step ${i}: gas ${a.G.length}/${b.G.length}, stars ${a.S.length}/${b.S.length}, max star x diff ${d}`)}}
