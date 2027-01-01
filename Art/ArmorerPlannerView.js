'use strict';
// The native fitting rig is sampled at 4 Hz. Quaternion interpolation keeps
// the hands and the two-stage finger hinges smooth during the idle cycle.
function ArmorStage(canvas,D){
 const PI=Math.PI,rad=PI/180,clamp=(n,a,b)=>Math.max(a,Math.min(b,n));
 const binary=t=>{
  const ascii=atob(t),bytes=new Uint8Array(ascii.length);
  for(let i=0;i<ascii.length;i++)bytes[i]=ascii.charCodeAt(i);
  return bytes.buffer;
 };
 const pose=new Int16Array(binary(D.rig)),reduced=matchMedia('(prefers-reduced-motion: reduce)');
 const cache=new Map();
 const rgb=n=>[(n>>16&255)/255,(n>>8&255)/255,(n&255)/255];
 const direct=n=>Math.min(1,Math.max(0,n));
 const unit=v=>{const f=1/(Math.hypot(...v)||1);return v.map(x=>x*f)};
 const mul=(a,k)=>a.map(t=>t*k),add=(a,b)=>a.map((t,i)=>t+b[i]);
 const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
 const level=(v,n)=>(v>>(n*2))&3;
 const ranked=[[.6,.99,.8],[.83,.65,1],[1,.73,.4]];
 const handParts=[3,6,7,9,10,11],left=[5,6,7,11,12,13];
 const base=[0,1,2,3,-1,4,5,6,4,5,6,7,8,9,7,8,9];
 const region=[8,4,5,2,0,3,6,7,3,6,7,9,10,11,9,10,11];
 const thumbAngle=54*rad;
 const blank=[[1,0,0],[0,1,0],[0,0,1],[0,0,0]];
 let gl=null,ctx=null,program,uniforms={},failed=false;
 let width=0,height=0,hero=0,kit=[],slot=0,mantle=0,close=false,showFace=false;
 let yaw=.28,pitch=.054,zoom=1,motion=!reduced.matches,clock=0,last=0,frameId=0,dirty=true;
 let drawList=[],orbit=null,hasScene=false,listener=()=>{};
 function readMesh(which){
  if(cache.has(which))return cache.get(which);
  const [count,colors,raw]=D.meshes[which],buffer=binary(raw);
  const pos=new Int16Array(buffer,0,count*3),tris=new Uint16Array(buffer,count*6);
  const points=new Float32Array(pos.length);
  for(let i=0;i<pos.length;i++)points[i]=pos[i]/256;
  const mesh={count,colors,pos,tris,points,vao:null};cache.set(which,mesh);return mesh;
 }
 function frame(j){
  const step=clock*4%32,f=Math.floor(step),w=step-f;
  let offset=hero*32*39*7+j*7;
  const a=offset+f*39*7,b=offset+((f+1)%32)*39*7;
  let sign=0;
  for(let i=3;i<7;i++)sign+=pose[a+i]*pose[b+i];
  const lerp=(i,k=1)=>(pose[a+i]*(1-w)+pose[b+i]*w*k);
  const shift=[lerp(0)/128,lerp(1)/128,lerp(2)/128];
  const [x,y,z,s]=unit([3,4,5,6].map(i=>lerp(i,sign<0?-1:1)));
  return [[1-2*(y*y+z*z),2*(x*y+z*s),2*(x*z-y*s)],
          [2*(x*y-z*s),1-2*(x*x+z*z),2*(y*z+x*s)],
          [2*(x*z+y*s),2*(y*z-x*s),1-2*(x*x+y*y)],shift];
 }
 function locate(matrix,point){
  return matrix[3].map((x,i)=>x+matrix[0][i]*point[0]+matrix[1][i]*point[1]+matrix[2][i]*point[2]);
 }
 function palette(mesh,piece,highlight,ornament){
  const house=mantle&&piece&&!D.list[14].includes(piece.id)&&D.list[12].indexOf(piece.id)<8?D.mantles[mantle].paint:piece?D.enamel[D.items[piece.id][0]]:0;
  const tint=piece?rgb(piece.paint?D.paint[piece.paint]:house):mul(rgb(D.colors[hero]),.81);
  const gem=rgb(ornament?D.mantles[mantle].light:piece?D.hue[piece.tier]:D.colors[hero]);
  const ink=new Float32Array(4*mesh.colors.length);
  mesh.colors.forEach((code,i)=>{
   let shade=rgb(code),emission=0;
   if(code===0x1655dd)shade=tint;
   else if(code===0xff355c){shade=gem;emission=.9}
   else{
    const track=[0xe61933,0x21ef4a,0xbd25eb].indexOf(code);
    if(track>=0){
     const rank=piece?level(piece.tree,track):0;
     shade=rank?mul(ranked[track],.48+.17*rank):[.13,.16,.21];
     emission=rank?.17*rank:0;
    }
   }
   if(highlight)shade=shade.map(c=>Math.min(1,c*1.075+.018));
   ink.set([...shade,emission],i*4);
  });
  return ink;
 }
 function gather(){
  const joints=Array.from({length:39},(_,n)=>frame(n));
  let aim=[0,0,mantle?98:91],span=mantle?222:201;
  if(close){
   if(slot>=14){
    const finger=slot-14,palm=joints[finger<5?7:10];
    const thumb=finger%5===0;
    aim=add(mul(locate(palm,[1,0,-8.1]),thumb?.38:.72),mul(locate(joints[19+finger*2],[0,0,-1.8]),thumb?.62:.28));
    span=thumb?24:26.5;
   }else{aim=locate(joints[D.mount[slot]],D.target[slot]);span=D.zoom[slot]}
   if(mantle&&slot===0){aim[2]+=6;span=63}
  }
  const sn=Math.sin(yaw),cs=Math.cos(yaw),up=Math.sin(pitch),flat=Math.cos(pitch);
  const basis=[[sn,-cs,0],[-cs*up,-sn*up,flat],[cs*flat,sn*flat,up]];
  const scale=2*zoom/span*Math.min(1,width/height*(close?1.03:1.79));
  const view=v=>basis.map(t=>dot(v,t)*scale);
  const armOnly=close&&slot>=14;
  const hand=slot>=19?1:0;
  const visible=j=>!armOnly||j===(hand?9:6)||j===(hand?10:7)||(j>=19&&Math.floor((j-19)/10)===hand);
  const out=[];
  function part(which,j,body=-1,flip=1,sz=[1,1,1],dx=0,angle=0,hinge=null){
   if(!visible(j))return;
   const M=j<0?blank:joints[j],p=body>=0?kit[body]:null;
   const source=readMesh(which),paint=palette(source,p,body===slot,!!hinge);
   const A=angle?add(mul(M[0],Math.cos(angle)),mul(M[1],Math.sin(angle))):M[0];
   const flatB=angle?add(mul(M[0],-Math.sin(angle)),mul(M[1],Math.cos(angle))):M[1];
   const a=hinge?.[3]||0;
   const B=a?add(mul(flatB,Math.cos(a)),mul(M[2],Math.sin(a))):flatB;
   const C=a?add(mul(M[2],Math.cos(a)),mul(flatB,-Math.sin(a))):M[2];
   const shift=add(locate(M,hinge||[dx,0,0]),mul(aim,-1));
   const axes=[...view(mul(A,sz[0])),...view(mul(B,sz[1]*flip)),...view(mul(C,sz[2]))];
   out.push({which,hinge:!!hinge,mesh:source,matrix:axes,shift:view(shift),paint,body,pick:body>=0?body:j>=19?14+Math.floor((j-19)/2):region[j]??-1});
  }
  part(12,-1);
  base.forEach((which,j)=>{
   if(j===4)part(13+D.heroes.length+hero,j,-1,1,D.heads[hero]);
   else part(which,j,-1,(j>=5&&j<=7)||(j>=11&&j<=13)?-1:1);
  });
  for(let d=0;d<10;d++){
   const width=D.joints[2*(d%5)],length=D.joints[2*(d%5)+1];
   for(let tip=0;tip<2;tip++)part(10+tip,19+2*d+tip,-1,d<5?-1:1,[width,width,length/8]);
  }
  part(13+hero,2,-1,1,[1,1,1],kit[5]?6.41:3.2);
  const k=mantle-1,first=13+2*D.heroes.length+D.items.length+k*17,phase=clock*PI/4;
  function trim(n){
   // Keep origins and phase offsets aligned with MantleTrim.cpp and MantleStudio.py.
   const j=D.mount[n],t=phase;
   if(n===0)part(first+14,j,n,1,[1,1,1],0,3.1*rad*Math.sin(t*2+.62*k),
     [-.7,0,26.7+.42*(1+Math.sin(t*2+.69*k)),0]);
   if(n===5)for(const sign of [-1,1]){
    const roll=(6+1.3*k)*Math.sin(t*3+.93*k)+1.95*Math.sin(t*6+.43*k);
    part(first+15,j,n,sign,[1,1,1],0,sign*3.2*rad*Math.cos(t*3+.84*k),[-18.7,sign*14,15,sign*rad*roll]);
   }
   if(n===8)part(first+16,j,n,1,[1,1,1],0,0,[19.94,0,1.69,t*(k%2?-1:1)+12*rad*Math.sin(t*5)]);
  }
  kit.forEach((v,n)=>{
   if(!v||showFace&&n<2)return;
   const key=mantle&&n<14&&!(n===12&&D.list[n].indexOf(v.id)>=8)?first+n:13+2*D.heroes.length+v.id;
   if(n>=14){
    const d=n-14,w=D.joints[2*(d%5)];
    part(key,19+2*d,n,d<5?-1:1,[w,w,w],0,d===0?thumbAngle:d===5?-thumbAngle:0);
   }else{
    part(key,D.mount[n],n,1,[1,1,1],n===13&&!kit[5]?-7:0);
    const i=handParts.indexOf(n);if(i>=0)part(key,left[i],n,-1);
    if(mantle)trim(n);
   }
  });
  return out;
 }
 function makeProgram(){
  const vertex=`#version 300 es
   layout(location=0) in vec3 point;
   layout(location=1) in float pigment;
   uniform mat3 basis;
   uniform vec3 origin;
   uniform float aspect;
   uniform vec4 palette[64];
   out vec3 view;
   flat out vec4 paint;
   void main(){
    view=basis*(point/256.)+origin;
    paint=palette[int(pigment)];
    gl_Position=vec4(view.x*aspect,view.y,-view.z*.23,1.-clamp(view.z*.12,-.23,.23));
   }`;
  const fragment=`#version 300 es
   precision highp float;
   in vec3 view;
   flat in vec4 paint;
   out vec4 frag;
   void main(){
    vec3 N=normalize(cross(dFdx(view),dFdy(view)));
    if(N.z<0.)N=-N;
    vec3 L=normalize(vec3(-.6,.95,.72));
    vec3 H=normalize(L+vec3(0.,0.,1.));
    float edge=pow(1.-clamp(N.z,0.,1.),3.);
    float key=max(dot(N,L),0.);
    float fill=max(dot(N,normalize(vec3(.8,.22,.33))),0.);
    float glint=pow(max(dot(N,H),0.),36.);
    vec3 base=paint.rgb;
    vec3 light=base*(vec3(.52,.56,.63)+key*vec3(.62,.59,.52)+fill*vec3(.04,.16,.19));
    vec3 rim=edge*(N.x>.0?vec3(.1,.53,.62):vec3(.74,.45,.19))*.66;
    vec3 color=light+rim+vec3(.30,.30,.28)*glint+base*paint.a*.74;
    frag=vec4(mix(color,base*(1.+.24*paint.a),.42*paint.a),1.);
   }`;
  function compile(kind,source){
   const shader=gl.createShader(kind);gl.shaderSource(shader,source);gl.compileShader(shader);
   if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(shader));
   return shader;
  }
  const v=compile(gl.VERTEX_SHADER,vertex),f=compile(gl.FRAGMENT_SHADER,fragment);
  program=gl.createProgram();gl.attachShader(program,v);gl.attachShader(program,f);gl.linkProgram(program);
  if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
  gl.deleteShader(v);gl.deleteShader(f);gl.useProgram(program);
  for(const key of ['origin','basis','aspect','palette[0]'])uniforms[key]=gl.getUniformLocation(program,key);
  gl.enable(gl.DEPTH_TEST);gl.disable(gl.CULL_FACE);gl.clearColor(0,0,0,0);
 }
 function upload(mesh){
  const verts=new Int16Array(mesh.tris.length*3);
  let at=0;
  for(let i=0;i<mesh.tris.length;i+=4)for(let j=0;j<3;j++){
   const t=mesh.tris[i+j]*3;
   verts[at++]=mesh.pos[t];verts[at++]=mesh.pos[t+1];verts[at++]=mesh.pos[t+2];verts[at++]=mesh.tris[i+3];
  }
  mesh.vao=gl.createVertexArray();
  gl.bindVertexArray(mesh.vao);
  const buffer=gl.createBuffer();
  gl.bindBuffer(gl.ARRAY_BUFFER,buffer);gl.bufferData(gl.ARRAY_BUFFER,verts,gl.STATIC_DRAW);
  gl.vertexAttribPointer(0,3,gl.SHORT,false,8,0);gl.enableVertexAttribArray(0);
  gl.vertexAttribPointer(1,1,gl.SHORT,false,8,6);gl.enableVertexAttribArray(1);
 }
 function hardware(){
  gl.viewport(0,0,width,height);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
  gl.uniform1f(uniforms.aspect,height/width);
  for(const item of drawList){
   const mesh=item.mesh;
   if(!mesh.vao)upload(mesh);else gl.bindVertexArray(mesh.vao);
   gl.uniformMatrix3fv(uniforms.basis,false,item.matrix);
   gl.uniform3fv(uniforms.origin,item.shift);
   gl.uniform4fv(uniforms['palette[0]'],item.paint);
   gl.drawArrays(gl.TRIANGLES,0,mesh.tris.length*3/4);
  }
  gl.bindVertexArray(null);
 }
 // The CPU path shares camera, rig, fitted silhouettes, pigments and depth
 // ordering with WebGL. The same triangle test also powers click-to-inspect.
 function project(item){
  const m=item.matrix,h=item.shift,p=item.mesh.points,q=new Float32Array(p.length);
  for(let i=0;i<p.length;i+=3){
   const x=p[i],y=p[i+1],z=p[i+2];
   const d=m[2]*x+m[5]*y+m[8]*z+h[2],k=1/(1-clamp(.12*d,-.23,.23));
   q[i]=width*.5+height*.5*(m[0]*x+m[3]*y+m[6]*z+h[0])*k;
   q[i+1]=height*.5-height*.5*(m[1]*x+m[4]*y+m[7]*z+h[1])*k;
   q[i+2]=height*.5*d*k;
  }
  return q;
 }
 function raster(hitX=-1,hitY=-1){
  const picking=hitX>=0,img=picking?null:ctx.createImageData(width,height);
  const rgba=img?.data,zMap=picking?null:new Float32Array(width*height).fill(-1e7);
  let best=-1e7,result=-1;
  const xMin=picking?hitX:0,xMax=picking?hitX:width-1,yMin=picking?hitY:0,yMax=picking?hitY:height-1;
  for(const item of drawList){
   const p=project(item),T=item.mesh.tris,palette=item.paint;
   for(let j=0;j<T.length;j+=4){
    const a=T[j]*3,b=T[j+1]*3,c=T[j+2]*3;
    const x=p[a],y=p[a+1],z=p[a+2],X=p[b],Y=p[b+1],Z=p[b+2],U=p[c],V=p[c+1],W=p[c+2];
    const low=Math.max(xMin,Math.ceil(Math.min(x,X,U))),high=Math.min(xMax,Math.floor(Math.max(x,X,U)));
    if(high<low)continue;
    const top=Math.max(yMin,Math.ceil(Math.min(y,Y,V))),bottom=Math.min(yMax,Math.floor(Math.max(y,Y,V)));
    if(bottom<top)continue;
    const dx=X-x,dy=Y-y,dz=Z-z,ex=U-x,ey=V-y,ez=W-z;
    const det=dx*ey-dy*ex;
    if(Math.abs(det)<.0001)continue;
    const inv=1/det;
    let red=0,green=0,blue=0;
    if(!picking){
     const nx=(dy*ez-dz*ey)*inv,ny=(dx*ez-dz*ex)*inv;
     const gain=1/Math.sqrt(nx*nx+ny*ny+1);
     const light=Math.max(0,(-.46*nx+.71*ny+.54)*gain);
     const rim=(1-gain)**3*.54;
     const spec=Math.max(0,-.30*nx*gain+.38*ny*gain+.86*gain)**32*.25;
     const h=T[j+3]*4,bounce=palette[h+3]*.6;
     red=255*(palette[h]*(.54+.62*light+bounce)+spec+rim*(nx>0?.12:.8));
     green=255*(palette[h+1]*(.61+.59*light+bounce)+spec+rim*.52);
     blue=255*(palette[h+2]*(.68+.53*light+bounce)+spec+rim*(nx>0?.9:.28));
    }
    for(let v=top;v<=bottom;v++){
     const row=v*width;
     for(let u=low;u<=high;u++){
      const f=((u-x)*ey-(v-y)*ex)*inv;
      if(f<-.0001||f>1.0001)continue;
      const s=((v-y)*dx-(u-x)*dy)*inv;
      if(s<-.0001||f+s>1.0001)continue;
      const d=z+dz*f+ez*s;
      if(picking){if(d>best){best=d;result=item.pick}continue}
      const k=row+u;if(d<=zMap[k])continue;
      zMap[k]=d;const l=k*4;
      rgba[l]=red;rgba[l+1]=green;rgba[l+2]=blue;rgba[l+3]=255;
     }
    }
   }
  }
  if(!picking)ctx.putImageData(img,0,0);
  return result;
 }
 function dimensions(){
  const r=canvas.getBoundingClientRect();
  const ratio=Math.min(window.devicePixelRatio||1,gl?2:1.35,(gl?1800:925)/Math.max(1,r.width,r.height));
  const w=Math.max(1,Math.round(r.width*ratio)),h=Math.max(1,Math.round(r.height*ratio));
  if(w!==width||h!==height){width=canvas.width=w;height=canvas.height=h;dirty=true}
 }
 function tick(t=0){
  frameId=0;
  if(failed||!hasScene||document.hidden)return;
  const active=motion&&!reduced.matches&&!document.querySelector('dialog[open]');
  if(!dirty&&active&&t-last<(gl?32:94)){frameId=requestAnimationFrame(tick);return}
  if(active&&last)clock=(clock+Math.min(.18,(t-last)/1000))%8;
  last=t;dimensions();drawList=gather();
  if(gl)hardware();else raster();
  dirty=false;canvas.dataset.state='ready';canvas.dataset.view=close?'detail':'outfit';
  if(active)frameId=requestAnimationFrame(tick);
 }
 function wake(){
  dirty=true;
  if(!frameId)frameId=requestAnimationFrame(tick);
 }
 function position(){
  yaw=close?(slot===12?180:slot>=14?(slot<19?-1:1)*((slot-14)%5===0?35:90):slot===6||slot===7?61:slot===3?21:0)*rad:.28;
  pitch=close?(slot===11?.29:.07):.054;zoom=1;
 }
 function turn(dx,dy=0){
  yaw+=dx;pitch=clamp(pitch+dy,-.89,.89);wake();
 }
 function focus(value=!close){
  close=value;position();wake();
 }
 function wheel(delta){
  zoom=clamp(zoom*Math.exp(delta),.62,2.9);wake();
 }
 function start(){
  gl=canvas.getContext('webgl2',{alpha:true,antialias:true,premultipliedAlpha:true,powerPreference:'low-power'});
  if(gl){
   try{makeProgram()}
   catch(error){
    const next=canvas.cloneNode(false);
    canvas.replaceWith(next);canvas=next;gl=null;
   }
  }
  if(!gl)ctx=canvas.getContext('2d',{alpha:true});
  canvas.dataset.renderer=gl?'webgl':'canvas';
  if(!gl)motion=false;
  canvas.addEventListener('webglcontextlost',event=>{event.preventDefault();failed=true;canvas.dataset.state='reloading'});
  canvas.addEventListener('webglcontextrestored',()=>{
   for(const mesh of cache.values())mesh.vao=null;
   makeProgram();failed=false;wake();
  });
  canvas.addEventListener('pointerdown',e=>{
   if(e.button!==0||orbit)return;
   orbit={x:e.clientX,y:e.clientY,id:e.pointerId,moved:0};
   canvas.setPointerCapture(e.pointerId);
  });
  canvas.addEventListener('pointermove',e=>{
   if(orbit?.id!==e.pointerId)return;
   const x=orbit.x-e.clientX,y=e.clientY-orbit.y;
   orbit.x=e.clientX;orbit.y=e.clientY;orbit.moved+=Math.abs(x)+Math.abs(y);
   if(orbit.moved>3)turn(x*.011,y*.008);
  });
  canvas.addEventListener('pointerup',e=>{
   if(orbit?.id!==e.pointerId)return;
   if(orbit.moved<=4){
    const r=canvas.getBoundingClientRect(),x=Math.round((e.clientX-r.x)*width/r.width),y=Math.round((e.clientY-r.y)*height/r.height);
    const index=raster(x,y);
    if(index>=0&&index<24)listener(index);
   }
   orbit=null;
  });
  canvas.addEventListener('pointercancel',()=>{orbit=null});
  canvas.addEventListener('lostpointercapture',()=>{orbit=null});
  canvas.addEventListener('wheel',e=>{e.preventDefault();wheel(-clamp(e.deltaY*.0016,-.2,.2))},{passive:false});
  canvas.addEventListener('keydown',e=>{
   if(e.key==='ArrowLeft'||e.key==='ArrowRight')turn(e.key==='ArrowRight'?.16:-.16);
   else if(e.key==='ArrowUp'||e.key==='ArrowDown')turn(0,e.key==='ArrowUp'?.08:-.08);
   else if(e.key==='+'||e.key==='-')wheel(e.key==='+'?.18:-.18);
   else return;
   e.preventDefault();
  });
  reduced.addEventListener('change',()=>{if(reduced.matches)motion=false;wake()});
  if(typeof ResizeObserver!=='undefined')new ResizeObserver(wake).observe(canvas);
  window.addEventListener('resize',wake);
  document.addEventListener('visibilitychange',()=>{last=0;wake()});
  document.addEventListener('close',wake,true);
 }
 start();
 return {
  fit(h,v,where,look=0){
   const changed=slot!==where;hero=h;kit=v;slot=where;mantle=look;hasScene=true;
   if(close&&changed)position();
   wake();
  },
  onPick(fn){listener=fn},focus,turn,wheel,wake,
  reset(){position();wake()},
  face(){showFace=!showFace;wake()},
  animate(){motion=!motion&&!reduced.matches;last=0;wake()},
  get moving(){return motion&&!reduced.matches},
  get detail(){return close},get open(){return showFace},
  get accelerated(){return !!gl},
  get visible(){return drawList.length},
  get triangles(){return drawList.reduce((sum,t)=>sum+t.mesh.tris.length/4,0)},
  get limbs(){return drawList.map(x=>x.body)},
  get shells(){return drawList.filter(x=>x.which>=13+2*D.heroes.length+D.items.length).map(x=>x.which)},
  get hinges(){return drawList.filter(x=>x.hinge).map(x=>[...x.matrix,...x.shift])},
  get clock(){return clock}
 };
}
