import React,{useEffect,useState} from 'react';
import {createRoot} from 'react-dom/client';
import './probe.css';
function App(){
 const [value,setValue]=useState(0);
 const send=(data)=>window.chrome?.webview?.postMessage(data);
 useEffect(()=>{
  const listener=(event)=>{if(event.data?.kind==='probe.request'&&event.data.value===73)setValue(73);};
  window.chrome?.webview?.addEventListener('message',listener);
  send({kind:'ready',react:React.version,jsReadyMs:performance.now(),origin:location.origin,css:{grid:CSS.supports('display','grid'),variables:CSS.supports('--probe','1'),backdropFilter:CSS.supports('backdrop-filter','blur(12px)'),oklch:CSS.supports('color','oklch(50% 0.1 200)')}});
  return()=>window.chrome?.webview?.removeEventListener('message',listener);
 },[]);
 useEffect(()=>{if(value===73)send({kind:'ack',value,domValue:document.querySelector('[data-value]')?.textContent,resources:performance.getEntriesByType('resource').map(e=>({url:e.name,bytes:e.transferSize}))});},[value]);
 return <main><p>Isolated compatibility fixture — no emulator controls</p><output data-value>{value}</output></main>;
}
createRoot(document.getElementById('root')).render(<App/>);
