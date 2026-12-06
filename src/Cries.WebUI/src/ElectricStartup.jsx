import React,{useCallback,useEffect,useRef,useState} from 'react';
import ElectricLogo from './electric/ElectricLogo';
import {GlassButton} from './GlassButton';
import {request} from './bridge';
import './electric/startup.css';

export default function ElectricStartup(){
 const query=new URLSearchParams(location.search),diagnostics=query.get('diagnostics')==='1';
 const prefersReduced=()=>document.documentElement.dataset.motion==='reduce'||(document.documentElement.dataset.motion!=='full'&&matchMedia('(prefers-reduced-motion: reduce)').matches);
 const [reduced,setReduced]=useState(prefersReduced),[failed,setFailed]=useState(false);
 const frames=useRef(0),ready=useRef(false),canvasRef=useRef(null);
 useEffect(()=>{window.chrome?.webview?.postMessage({kind:'boot.domready'});},[]);
 useEffect(()=>{const m=matchMedia('(prefers-reduced-motion: reduce)');const update=()=>setReduced(prefersReduced());m.addEventListener('change',update);const observer=new MutationObserver(update);observer.observe(document.documentElement,{attributes:true,attributeFilter:['data-motion']});return()=>{m.removeEventListener('change',update);observer.disconnect();};},[]);
 const announce=useCallback(mode=>{if(ready.current)return;ready.current=true;window.chrome?.webview?.postMessage({kind:'boot.ready',electric:mode==='electric',mode});},[]);
 const rendered=useCallback(canvas=>{canvasRef.current=canvas;frames.current++;if(frames.current===2)announce('electric');},[announce]);
 const fallback=useCallback(()=>{setFailed(true);announce('fallback');},[announce]);
 useEffect(()=>{if(reduced)announce('reduced');},[reduced,announce]);
 useEffect(()=>{if(!diagnostics)return;const probe={frames:()=>frames.current,canvas:()=>canvasRef.current,reduced:()=>reduced,failed:()=>failed};window.__criesBootProbe=probe;return()=>{delete window.__criesBootProbe;};},[diagnostics,reduced,failed]);
 return <main className="startup electric-startup">
  <div className={'electric-mark-stage '+(failed||reduced?'static':'')} role="img" aria-label="Cries">
   <span className="electric-underlay"/>
   {!failed&&!reduced&&<ElectricLogo src="./wordmark.svg" color="#e0f7ff" glowColor="#168fee" scale={.76} intensity={1.05} glow={.48} thickness={1.15} strands={5} bend={.75} crackle={1.8} arcs={1.6} flicker={.25} fill={.045} speed={1.8} interactive={false} maxFps={30} dprCap={1.5} onRender={rendered} onError={fallback}/>}
  </div>
  <h1>正在启动 Android…</h1><p>首次启动可能需要片刻</p>
  <div className="progress" role="progressbar" aria-label="正在启动 Android"><span/></div>
  <GlassButton className="link-button" onClick={()=>request('logs.open').catch(()=>{})}>查看日志 ›</GlassButton>
 </main>;
}
