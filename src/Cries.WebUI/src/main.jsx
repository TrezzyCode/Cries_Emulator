import React,{Suspense,lazy,useCallback,useEffect,useRef,useState} from 'react';
import {createRoot} from 'react-dom/client';
import {GlassButton as Button} from './GlassButton';
import {Icon} from './icons';
import {Modal} from './Modal';
import {caption,native,request} from './bridge';
import './tokens.css';
import './style.css';

const demo={preview:true,cpuMax:8,memoryMax:16384,defaults:{cpu:4,memory:4096},instances:[
 {id:'Android_1',name:'Cries 主实例',mode:'N-64 (32 bit apps)',compatible:true,running:true,isDefault:true,protected:true},
 {id:'Android_2',name:'Cries 02',mode:'N-64 (32 bit apps)',compatible:true,running:false,isDefault:false,protected:false}]};
const Logo=()=> <span className="wordmark" role="img" aria-label="Cries"><span className="wordmark-fill"/><span className="wordmark-sheen"/></span>;
function Caption({title='实例管理'}){return <header className="caption" onPointerDown={e=>{if(e.button===0&&!e.target.closest('button'))caption('drag');}} onDoubleClick={e=>{if(!e.target.closest('button'))caption('maximize');}}>
 <div className="traffic"><button aria-label="关闭" className="red" onClick={()=>caption('close')}><Icon name="close" size={10}/></button><button aria-label="最小化" className="yellow" onClick={()=>caption('minimize')}><Icon name="minus" size={10}/></button><button aria-label="最大化或还原" className="green" onClick={()=>caption('maximize')}><Icon name="expand" size={10}/></button></div><span className="caption-divider"/><strong>{title==='Cries'?<Logo/>:title}</strong>
 </header>;}
function Field({label,children,helper}){return <label className="field"><span>{label}</span><div>{children}{helper&&<small>{helper}</small>}</div></label>;}
function ErrorView({title='未能启动实例',message,onRetry,onBack}){return <div className="error-view"><span className="warning"><Icon name="warning" size={30}/></span><h2>{title}</h2><p>{message}</p><footer>{onBack&&<Button onClick={onBack}>返回</Button>}<Button onClick={()=>request('logs.open').catch(()=>{})}>查看日志</Button><Button primary onClick={onRetry}>重试 <Icon name="chevron" size={15}/></Button></footer></div>;}
function Startup(){return <div className="startup"><Logo/><h1>正在启动 Android…</h1><p>首次启动可能需要片刻</p><div className="progress" role="progressbar" aria-label="正在启动 Android"><span/></div><Button className="link-button" onClick={()=>request('logs.open').catch(()=>{})}>查看日志 <Icon name="chevron" size={14}/></Button></div>;}
function InstanceForm({source,data,onClose,onSubmit,busy,error}){
 const [name,setName]=useState(source?source.name+' 副本':'Cries '+String(data.instances.length+1).padStart(2,'0'));
 const [cpu,setCpu]=useState(source?.cpu||data.defaults.cpu),[memory,setMemory]=useState(source?.memory||data.defaults.memory);
 const [touched,setTouched]=useState(false);const valid=name.trim().length>0&&name.trim().length<=48&&Number.isInteger(+memory)&&+memory>=512&&+memory<=data.memoryMax;
 return <Modal title={source?'复制实例':'新建实例'} onClose={onClose}><div className="modal-title"><h2>{source?'复制实例':'新建实例'}</h2><Button className="icon-only" aria-label="关闭对话框" disabled={busy} onClick={onClose}><Icon name="close"/></Button></div>
  <form onSubmit={e=>{e.preventDefault();setTouched(true);if(valid)onSubmit({name:name.trim(),cpu:+cpu,memory:+memory,source:source?.id||''});}}>
   <div className="form-body">{source&&<Field label="来源"><output>{source.name}</output></Field>}
    <Field label="实例名称"><input autoFocus required maxLength={48} value={name} disabled={busy} onChange={e=>setName(e.target.value)} aria-invalid={touched&&!name.trim()}/></Field>
    <Field label="Android 模式"><div className="readonly">N-64 (32 bit apps)<Icon name="lock" size={15}/></div></Field>
    <Field label="CPU"><select value={cpu} disabled={busy} onChange={e=>setCpu(+e.target.value)}>{Array.from({length:data.cpuMax},(_,i)=><option key={i+1} value={i+1}>{i+1} 核</option>)}</select></Field>
    <Field label="内存" helper={touched&&!valid?'请输入有效名称及 512–'+data.memoryMax+' MB 的整数内存。':null}><div className="number-field"><input type="number" min={512} max={data.memoryMax} step={1} required value={memory} disabled={busy} onChange={e=>setMemory(e.target.value)} aria-label="内存 MB"/><span>MB</span></div></Field>
    <Field label="显示"><div className="readonly">沿用当前显示设置</div></Field>
    {source&&<p className="helper">复制包含来源实例的本地数据。</p>}{error&&<p role="alert" className="inline-error">{error}</p>}
   </div><footer className="modal-footer"><Button disabled={busy} onClick={onClose}>取消</Button><Button type="submit" primary disabled={busy}>{busy?<><span className="spinner"/>正在{source?'复制':'创建'}…</>:<>{source?'复制':'创建'} <Icon name="chevron" size={15}/></>}</Button></footer>
  </form></Modal>;
}
function DeleteForm({row,onClose,onDelete,busy,error}){const [name,setName]=useState('');return <Modal title="删除这个实例？" onClose={onClose} className="delete-dialog"><div className="error-view compact"><span className="warning"><Icon name="warning" size={30}/></span><h2>删除这个实例？</h2><p>将删除 {row.name} 的本地数据，此操作无法撤回。</p></div><div className="form-body"><Field label="输入实例名称确认"><input autoFocus aria-label="输入实例名称确认" placeholder={row.name} value={name} disabled={busy} onChange={e=>setName(e.target.value)}/></Field>{error&&<p role="alert" className="inline-error">{error}</p>}</div><footer className="modal-footer"><Button disabled={busy} onClick={onClose}>取消</Button><Button disabled={busy||name!==row.name} className="danger" onClick={()=>onDelete(row,name)}>{busy?'正在删除…':'删除'}</Button></footer><p className="footer-help">默认实例及仍被引用的实例不可删除。</p></Modal>;}
function ContextMenu({row,anchor,onClose,onAction}){
 const ref=useRef(null);useEffect(()=>{const previous=document.activeElement;ref.current.querySelector('button:not(:disabled)')?.focus();const down=e=>{if(!ref.current?.contains(e.target)&&!anchor.contains(e.target))onClose();};window.addEventListener('pointerdown',down);return()=>{window.removeEventListener('pointerdown',down);previous?.focus();};},[anchor,onClose]);
 const rect=anchor.getBoundingClientRect(),left=Math.max(16,Math.min(innerWidth-236,rect.right-220)),top=Math.min(innerHeight-228,rect.bottom+8);
 return <div className="context-menu glass-surface" role="menu" ref={ref} style={{left,top}} onKeyDown={e=>{if(e.key==='Escape'){onClose();return;}if(['ArrowDown','ArrowUp','Home','End'].includes(e.key)){e.preventDefault();const buttons=[...ref.current.querySelectorAll('button:not(:disabled)')],at=buttons.indexOf(document.activeElement);buttons[e.key==='Home'?0:e.key==='End'?buttons.length-1:(at+(e.key==='ArrowDown'?1:-1)+buttons.length)%buttons.length]?.focus();}}}>
  {[['edit','重命名','rename',false],['copy','复制','clone',!row.compatible||row.running],['shortcut','创建快捷方式','shortcut',!row.compatible],['trash','删除','delete',row.protected||row.running]].map(([icon,label,action,disabled])=><React.Fragment key={action}>{action==='delete'&&<div className="menu-rule"/>}<Button role="menuitem" disabled={disabled} onClick={()=>{onClose();onAction(action,row);}}><Icon name={icon}/>{label}</Button></React.Fragment>)}{row.protected&&<small>现有或默认实例受保护</small>}
 </div>;
}
function Manager(){
 const [data,setData]=useState(null),[loading,setLoading]=useState(true),[loadError,setLoadError]=useState(''),[query,setQuery]=useState(''),[selected,setSelected]=useState([]),[menu,setMenu]=useState(null),[dialog,setDialog]=useState(null),[rename,setRename]=useState(null),[name,setName]=useState(''),[busy,setBusy]=useState(false),[error,setError]=useState(''),[notice,setNotice]=useState('');
 const closeMenu=useCallback(()=>setMenu(null),[]);const closeDialog=useCallback(()=>{if(!busy){setDialog(null);setError('');}},[busy]);
 const refresh=useCallback(async()=>{setLoading(true);setLoadError('');try{const v=native?await request('instances.list'):demo;setData(v);setSelected(old=>old.filter(id=>v.instances.some(x=>x.id===id)));document.documentElement.dataset.motion=v.reduceMotion?'reduce':'system';}catch(e){setLoadError(e.message);}finally{setLoading(false);}},[]);
 useEffect(()=>{refresh();},[refresh]);
 useEffect(()=>{const changed=()=>{if(!document.hidden)refresh();};window.addEventListener('focus',changed);return()=>window.removeEventListener('focus',changed);},[refresh]);
 async function operate(action,payload,done=true){if(busy)return;setBusy(true);setError('');setNotice('');try{await request('instances.'+action,payload);if(done)setDialog(null);await refresh();return true;}catch(e){setError(e.message);return false;}finally{setBusy(false);}}
 function action(type,row){setError('');if(type==='rename'){setRename(row.id);setName(row.name);}else if(type==='clone')setDialog({type:'create',source:row});else if(type==='delete')setDialog({type:'delete',row});else if(type==='shortcut'){operate(type,{id:row.id},false).then(ok=>{if(ok)setNotice('快捷方式已创建。');});}}
 async function saveName(row){if(!name.trim())return;const ok=await operate('rename',{id:row.id,name:name.trim()},false);if(ok)setRename(null);}
 async function run(row){const ok=await operate('start',{id:row.id},false);if(!ok)setDialog({type:'start-error',row});}
 const rows=data?.instances.filter(x=>(x.name+' '+x.id).toLowerCase().includes(query.toLowerCase()))||[],checked=rows.length>0&&rows.every(x=>selected.includes(x.id));
 const eligibleStart=data?.instances.filter(x=>selected.includes(x.id)&&!x.running&&x.compatible)||[],eligibleStop=data?.instances.filter(x=>selected.includes(x.id)&&x.running)||[];
 return <><Caption/>{!native&&<div className="preview-banner">开发预览 · 示例数据 · 未连接模拟器</div>}
 <main className="manager"><div className="toolbar"><label className="search"><Icon name="search"/><input aria-label="搜索实例" placeholder="搜索实例" value={query} onChange={e=>setQuery(e.target.value)}/>{query&&<button aria-label="清除搜索" onClick={()=>setQuery('')}><Icon name="close" size={14}/></button>}</label><div className="toolbar-actions"><Button className="icon-only" aria-label="刷新实例列表" disabled={busy||loading} onClick={refresh}><Icon name="refresh" className={loading?'spinning':''}/></Button><Button primary disabled={!data||busy||data.preview} onClick={()=>{setError('');setDialog({type:'create'});}}>新建实例 <Icon name="plus" size={16}/></Button></div></div>
  <section className="instance-list" aria-busy={loading} aria-label="Android 实例列表">
   <div className="table-header"><input type="checkbox" aria-label="选择当前列表的全部实例" checked={checked} disabled={busy||!rows.length} onChange={()=>setSelected(checked?selected.filter(id=>!rows.some(x=>x.id===id)):[...new Set([...selected,...rows.map(x=>x.id)])])}/><span>名称</span><span>Android 模式</span><span>状态</span><span>操作</span></div>
   {loadError?<ErrorView title="无法读取实例列表" message="请检查模拟器服务后重试。" onRetry={refresh}/>:!data?<div className="list-message"><span className="spinner"/>正在读取实例…</div>:rows.length===0?<div className="list-message"><Icon name="search" size={30}/><h2>{query?'没有匹配的实例':'尚无可用实例'}</h2>{query&&<Button className="link-button" onClick={()=>setQuery('')}>清除搜索</Button>}</div>:rows.map(row=><div key={row.id} data-instance={row.id} className={'instance-row '+(selected.includes(row.id)||rename===row.id?'selected':'')}>
    <input type="checkbox" checked={selected.includes(row.id)} disabled={busy} aria-label={'选择 '+row.name} onChange={()=>setSelected(selected.includes(row.id)?selected.filter(x=>x!==row.id):[...selected,row.id])}/>
    <div className="instance-name"><Icon name="monitor" size={22}/>{rename===row.id?<div className="rename"><input autoFocus value={name} maxLength={48} disabled={busy} aria-label="实例名称" onChange={e=>setName(e.target.value)} onKeyDown={e=>{if(e.key==='Enter'){e.preventDefault();saveName(row);}if(e.key==='Escape')setRename(null);}}/><Button className="icon-only" disabled={busy||!name.trim()} aria-label="保存实例名称" onClick={()=>saveName(row)}><Icon name="check" size={15}/></Button><Button className="icon-only" disabled={busy} aria-label="取消重命名" onClick={()=>setRename(null)}><Icon name="close" size={15}/></Button></div>:<><span title={row.name}>{row.name}</span>{row.isDefault&&<small className="default-badge">默认</small>}</>}</div>
    <span className="mode">{row.mode}</span><span className={'instance-status '+(row.running?'running':'')}><i/>{row.running?'运行中':'已停止'}</span>
    <div className="row-actions"><Button disabled={busy||(!row.running&&!row.compatible)||data.preview} onClick={()=>run(row)}>{row.running?'显示':'启动'}</Button><Button className="icon-only" disabled={busy} aria-label={row.name+' 更多操作'} aria-haspopup="menu" aria-expanded={menu?.row.id===row.id} onClick={e=>setMenu(menu?.row.id===row.id?null:{row,anchor:e.currentTarget})}><Icon name="dots"/></Button></div>
   </div>)}
  </section>
  <div className="list-feedback" role="status">{error&&!dialog?<span className="inline-error">{error}</span>:notice|| (rename?'Enter 保存 · Esc 取消':'')}</div>
 </main><footer className="manager-footer"><span>已选择 {selected.length} 个实例</span><div><Button disabled={busy||!eligibleStart.length||data?.preview} onClick={()=>operate('batch',{operation:'start',ids:eligibleStart.map(x=>x.id)},false)}><Icon name="play" size={14}/>批量启动</Button><Button disabled={busy||!eligibleStop.length||data?.preview} onClick={()=>operate('batch',{operation:'stop',ids:eligibleStop.map(x=>x.id)},false)}><Icon name="stop" size={14}/>批量停止</Button></div></footer>
 {menu&&<ContextMenu {...menu} onClose={closeMenu} onAction={action}/>}
 {dialog?.type==='create'&&<InstanceForm source={dialog.source} data={data} onClose={closeDialog} busy={busy} error={error} onSubmit={payload=>operate('create',payload)}/>}
 {dialog?.type==='delete'&&<DeleteForm row={dialog.row} onClose={closeDialog} busy={busy} error={error} onDelete={(row,confirmation)=>operate('delete',{id:row.id,confirmation})}/>}
 {dialog?.type==='start-error'&&<Modal title="未能启动实例" onClose={closeDialog}><ErrorView message={error||'实例未完成启动，请重试或查看日志。'} onBack={closeDialog} onRetry={()=>run(dialog.row)}/></Modal>}
 </>;
}
const route=new URLSearchParams(location.search).get('surface');
const pageQuery=new URLSearchParams(location.search);document.documentElement.dataset.motion=['reduce','full'].includes(pageQuery.get('motion'))?pageQuery.get('motion'):'system';
const ElectricStartup=lazy(()=>import('./ElectricStartup'));
createRoot(document.getElementById('root')).render(route==='startup'?<>{pageQuery.get('embedded')!=='1'&&<Caption title="Cries"/>}<Suspense fallback={<Startup/>}><ElectricStartup/></Suspense></>:<Manager/>);
document.addEventListener('visibilitychange',()=>{document.documentElement.dataset.active=String(!document.hidden);});
