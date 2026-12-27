// Loads the WebAssembly build of src/nursery.c and mirrors its state for drawing.
const wasm=new WebAssembly.Instance(new WebAssembly.Module(Uint8Array.from(atob('@WASM@'),c=>c.charCodeAt(0)))).exports;
if(wasm._initialize)wasm._initialize();
const N=1500;let G=[],S=[];
function read(ptr,count,keys,into){
  const a=new Float64Array(wasm.memory.buffer,ptr,count*keys.length);
  into.length=count;
  for(let i=0;i<count;i++){const o=into[i]||(into[i]={});keys.forEach((k,j)=>o[k]=a[i*keys.length+j])}
  return into;
}
const BODY=['x','y','z','u','v','w','m','r','age'],ROCK=['x','y','u','v','m'];
// Stars are never removed, so each keeps its JavaScript object (selection, texture).
const sync=()=>{read(wasm.gas(),wasm.gas_count(),BODY,G);read(wasm.stars(),wasm.star_count(),BODY,S)};
function reset(){S=[];G=[];wasm.reset(1+Math.random()*4294967294>>>0);sync()}
function step(){wasm.step();sync()}
const syncRocks=()=>P=read(wasm.rocks(),wasm.rock_count(),ROCK,[]);
function makeDisk(){wasm.disk();syncRocks()}
function pstep(){wasm.disk_step();syncRocks()}
