import React,{useEffect,useId,useRef,useState} from 'react';
import {makeLens,LensFilter} from './glass/LensFilter';
// Adapted from the user's cries-liquid-glass GlassLink. The native button,
// label and hit region remain stable. Only this small decorative layer moves.
export function GlassButton({children,className='',primary=false,disabled=false,...props}){
 const surface=useRef(null),press=useRef(null),timer=useRef(0);const [phase,setPhase]=useState('');const [lens,setLens]=useState(null);
 const id='lens-'+useId().replace(/[^a-z0-9]/gi,'');
 const solid=()=>matchMedia('(prefers-reduced-transparency: reduce), (prefers-contrast: more), (forced-colors: active)').matches;
 const reduced=()=>document.documentElement.dataset.motion==='reduce'||matchMedia('(prefers-reduced-motion: reduce)').matches;
 function reset(){clearTimeout(timer.current);press.current=null;setPhase('');}
 useEffect(()=>{
  function release(e){if(press.current?.id!==e.pointerId)return;const delay=Math.max(0,110-(performance.now()-press.current.time));press.current=null;timer.current=setTimeout(()=>setPhase(''),delay);}
  const visibility=()=>{if(document.hidden)reset();};
  window.addEventListener('pointerup',release);window.addEventListener('pointercancel',reset);window.addEventListener('blur',reset);document.addEventListener('visibilitychange',visibility);
  return()=>{clearTimeout(timer.current);window.removeEventListener('pointerup',release);window.removeEventListener('pointercancel',reset);window.removeEventListener('blur',reset);document.removeEventListener('visibilitychange',visibility);};
 },[]);
 function locate(e){if(reduced()||disabled)return;const b=e.currentTarget.getBoundingClientRect();surface.current.style.setProperty('--light-x',100*(e.clientX-b.left)/b.width+'%');}
 function engage(e){if(disabled)return;locate(e);setPhase('hover');if(!lens&&!solid()&&!primary){const el=surface.current;setLens(makeLens(Math.ceil(el.clientWidth),Math.ceil(el.clientHeight),Math.min(18,el.clientHeight/2)));}}
 const canDisplace=phase&&lens&&!solid()&&CSS.supports('backdrop-filter','url(#'+id+')');
 return <button type="button" {...props} disabled={disabled} className={'glass-button '+(primary?'primary ':'')+className} data-phase={phase}
  onPointerEnter={engage} onPointerMove={locate} onPointerLeave={reset} onBlur={reset}
  onPointerDown={e=>{if(disabled||e.button!==0||!e.isPrimary)return;clearTimeout(timer.current);press.current={id:e.pointerId,time:performance.now()};locate(e);setPhase('press');}}>
  <span ref={surface} className="button-lens" aria-hidden="true" style={canDisplace?{backdropFilter:'url(#'+id+')',backgroundImage:'url('+lens.light+')'}:undefined}>{canDisplace&&<LensFilter id={id} lens={lens} scales={[5,4,3]}/>}</span>
  <span className="button-label">{children}</span>
 </button>;
}
