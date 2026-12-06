const pending=new Map();let sequence=0;
export const native=Boolean(window.chrome?.webview);
if(native)window.chrome.webview.addEventListener('message',({data})=>{
 if(data?.kind==='visibility'){document.documentElement.dataset.active=String(data.active);return;}
 const call=pending.get(data?.id);if(!call)return;pending.delete(data.id);clearTimeout(call.timer);
 if(data.ok)call.resolve(data.value);else call.reject(new Error(data.error||'操作未完成，请重试。'));
});
export function request(action,payload={}){
 if(!native)return Promise.reject(new Error('开发预览没有连接模拟器，未执行此操作。'));
 const id=String(++sequence);
 return new Promise((resolve,reject)=>{
  const timer=setTimeout(()=>{pending.delete(id);reject(new Error('等待模拟器响应超时。请刷新列表确认结果后再试。'));},action==='instances.create'?250000:35000);
  pending.set(id,{resolve,reject,timer});window.chrome.webview.postMessage({id,action,payload});
 });
}
export function caption(action){if(native)request('window.'+action).catch(()=>{});}
