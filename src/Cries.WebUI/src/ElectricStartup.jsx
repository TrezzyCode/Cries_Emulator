import React,{useCallback,useEffect,useRef,useState} from 'react';
import ElectricLogo from './electric/ElectricLogo';
import {GlassButton} from './GlassButton';
import {request} from './bridge';
import './electric/startup.css';

export default function ElectricStartup(){
 const query=new URLSearchParams(location.search),diagnostics=query.get('diagnostics')==='1';
 const prefersReduced=()=>document.documentElement.dataset.motion==='reduce'||(document.documentElement.dataset.motion!=='full'&&matchMedia('(prefers-reduced-motion: reduce)').matches);
 const [reduced,setReduced]=useState(prefersReduced),[failed,setFailed]=useState(false);
 const frames=useRef(0),ready=useRef(false),canvasRef=useRef(null),transparency=useRef(null);
 useEffect(()=>{window.chrome?.webview?.postMessage({kind:'boot.domready'});},[]);
 useEffect(()=>{const m=matchMedia('(prefers-reduced-motion: reduce)');const update=()=>setReduced(prefersReduced());m.addEventListener('change',update);const observer=new MutationObserver(update);observer.observe(document.documentElement,{attributes:true,attributeFilter:['data-motion']});return()=>{m.removeEventListener('change',update);observer.disconnect();};},[]);
 const announce=useCallback(mode=>{if(ready.current)return;ready.current=true;window.chrome?.webview?.postMessage({kind:'boot.ready',electric:mode==='electric',mode});},[]);
 const rendered=useCallback(canvas=>{canvasRef.current=canvas;frames.current++;if(diagnostics&&frames.current%15===0){const gl=canvas.getContext('webgl2'),pixels=new Uint8Array(canvas.width*canvas.height*4);gl.readPixels(0,0,canvas.width,canvas.height,gl.RGBA,gl.UNSIGNED_BYTE,pixels);let borderMaxAlpha=0,transparentPixels=0,foregroundPixels=0,premultiplied=true;for(let y=0;y<canvas.height;y++)for(let x=0;x<canvas.width;x++){const i=(y*canvas.width+x)*4,a=pixels[i+3];if(x<4||y<4||x>=canvas.width-4||y>=canvas.height-4)borderMaxAlpha=Math.max(borderMaxAlpha,a);if(a===0)transparentPixels++;if(a>128)foregroundPixels++;if(pixels[i]>a||pixels[i+1]>a||pixels[i+2]>a)premultiplied=false;}const previous=transparency.current;transparency.current={samples:(previous?.samples||0)+1,borderMaxAlpha:Math.max(previous?.borderMaxAlpha||0,borderMaxAlpha),transparentPixels,foregroundPixels,premultiplied:premultiplied&&(previous?.premultiplied??true),totalPixels:canvas.width*canvas.height};}if(frames.current===2)announce('electric');},[announce,diagnostics]);
 const fallback=useCallback(()=>{setFailed(true);announce('fallback');},[announce]);
 useEffect(()=>{if(reduced)announce('reduced');},[reduced,announce]);
 useEffect(()=>{if(!diagnostics)return;const probe={frames:()=>frames.current,canvas:()=>canvasRef.current,reduced:()=>reduced,failed:()=>failed,transparency:()=>transparency.current};window.__criesBootProbe=probe;return()=>{delete window.__criesBootProbe;};},[diagnostics,reduced,failed]);
 return <main className="startup electric-startup">
  <div className={'electric-mark-stage '+(failed||reduced?'static':'')} role="img" aria-label="Cries">
   {(failed||reduced)&&<span className="electric-underlay"/>}
   {!failed&&!reduced&&<ElectricLogo src="./wordmark.svg" color="#e0f7ff" glowColor="#168fee" scale={.76} intensity={.8} glow={.32} thickness={1.15} strands={4} bend={.22} crackle={.8} arcs={.9} flicker={.25} fill={.045} speed={1.05} interactive={false} maxFps={30} dprCap={1.5} onRender={rendered} onError={fallback}/>}
  </div>
  <h1>正在启动 Android…</h1><p>首次启动可能需要片刻</p>
  <div className="progress" role="progressbar" aria-label="正在启动 Android"><span/></div>
  <GlassButton className="link-button" onClick={()=>request('logs.open').catch(()=>{})}>查看日志 ›</GlassButton>
 </main>;
}
