import React,{useEffect,useRef} from 'react';
export function Modal({title,onClose,children,className=''}){
 const ref=useRef(null);
 useEffect(()=>{
  const previous=document.activeElement,dialog=ref.current;
  const focus=()=>dialog.querySelector('[autofocus],input:not([disabled]),button:not([disabled]),select')?.focus();focus();
  function keys(e){if(e.key==='Escape'){e.preventDefault();onClose();}if(e.key==='Tab'){
   const items=[...dialog.querySelectorAll('button:not([disabled]),input:not([disabled]),select:not([disabled]),[tabindex="0"]')].filter(e=>e.offsetParent!==null);
   if(!items.length){e.preventDefault();dialog.focus();return;}const first=items[0],last=items.at(-1);
   if(e.shiftKey&&document.activeElement===first){e.preventDefault();last.focus();}else if(!e.shiftKey&&document.activeElement===last){e.preventDefault();first.focus();}
  }}
  dialog.addEventListener('keydown',keys);return()=>{dialog.removeEventListener('keydown',keys);previous?.focus();};
 },[onClose]);
 return <div className="modal-backdrop"><section ref={ref} tabIndex={-1} role="dialog" aria-modal="true" aria-label={title} className={'modal '+className}>{children}</section></div>;
}
