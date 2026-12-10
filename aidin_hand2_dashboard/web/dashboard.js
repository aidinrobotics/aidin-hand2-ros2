/* Copyright (c) AIDIN ROBOTICS Inc. SPDX-License-Identifier: Apache-2.0 */
'use strict';
const $ = id => document.getElementById(id);
const titles = {joint_position_controller:'Joint position controller', joint_impedance_controller:'Joint impedance controller', actuator_position_controller:'Actuator position controller', actuator_effort_controller:'Actuator effort controller'};
const groups = {common:['max_effort','workspace_clamp'], joint_position:['joint_position.filter_enabled','joint_position.cutoff_freq','joint_position.deadband'], joint_impedance:['joint_impedance.stiffness','joint_impedance.filter_enabled','joint_impedance.cutoff_freq']};
const labels = {'max_effort':'Max effort','workspace_clamp':'Workspace clamp','filter_enabled':'Filter','cutoff_freq':'Cutoff frequency','deadband':'Deadband','stiffness':'Stiffness'};
const hands = {left:{},right:{}};
const local = Object.fromEntries(['left','right'].map(side => [side,{group:null,drafts:{},cleared:0,unlock:0,lastActive:null,selection:null}]));
let side = 'left', socket, connected = false, requestId = 0, fieldKey = '', logKey = '', tableKeys = {}, toastTimer;
const pending = new Map();
const merge = (target, patch) => {
  for (const [key,value] of Object.entries(patch)) {
    if (value === null) {delete target[key];}
    else if (key === 'logs') {
      const bySeq = new Map((target.logs || []).map(row => [row.seq,row]));
      for (const row of value) bySeq.set(row.seq,row);
      target.logs = [...bySeq.values()].sort((a,b) => a.seq-b.seq).slice(-500);
    } else if (value && typeof value === 'object' && !Array.isArray(value)) {
      if (!target[key] || typeof target[key] !== 'object') target[key] = {};
      merge(target[key],value);
    } else target[key] = value;
  }
};
function notify(text) {
  $('request-result').textContent = text;
  $('request-result').hidden = !text;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => {$('request-result').hidden = true;},7000);
}
function send(op, extra = {}, targetSide = side) {
  if (!connected) return Promise.reject(new Error('Dashboard is disconnected'));
  const id = ++requestId;
  return new Promise((resolve,reject) => {
    const timer = setTimeout(() => {pending.delete(id); reject(new Error('Request timed out; check the hand state before retrying'));},op === 'home' ? 180000 : 12000);
    pending.set(id,{resolve,reject,timer,side:targetSide,op});
    socket.send(JSON.stringify({id,op,side:targetSide,...extra}));
  });
}
function connect() {
  socket = new WebSocket(`${location.protocol === 'https:' ? 'wss' : 'ws'}://${location.host}/ws`);
  socket.onopen = () => {connected = true; $('connection').hidden = true; render();};
  socket.onmessage = event => {
    const msg = JSON.parse(event.data);
    if (msg.type === 'result') {
      const request = pending.get(msg.id);
      if (request) {clearTimeout(request.timer); pending.delete(msg.id); request.resolve(msg); render();}
      return;
    }
    if (msg.type === 'state' || msg.type === 'patch') {
      for (const [name,value] of Object.entries(msg.hands || {})) {
        if (!(name in hands)) continue;
        if (msg.type === 'state') hands[name] = value;
        else merge(hands[name],value);
      }
      render();
    }
  };
  socket.onclose = () => {
    connected = false;
    $('connection').hidden = false;
    $('connection').textContent = 'Lost connection to the dashboard node, retrying';
    for (const value of Object.values(local)) value.unlock = 0;
    for (const request of pending.values()) {clearTimeout(request.timer); request.reject(new Error('Connection lost; check the hand state before retrying'));}
    pending.clear(); render(); setTimeout(connect,1000);
  };
  socket.onerror = () => socket.close();
}
const active = h => h.controllers?.active || '';
const usable = h => connected && h.present;
function poseReason(h) {
  if (!usable(h)) return 'Waiting for hand diagnostics';
  if (!h.model_ready) return 'Waiting for the hand model';
  if (!h.controllers?.fresh) return 'Waiting for controller status';
  if (h.controllers.chained_by) return `Commanded by ${h.controllers.chained_by}`;
  if (!['joint_position_controller','joint_impedance_controller'].includes(active(h))) return 'Select a joint position or impedance controller';
  if (h.lifecycle !== 2) return 'Run the hand to check a pose';
  if (h.homing_state !== 1) return 'Home the hand to check a pose';
  return '';
}
const busy = op => [...pending.values()].some(p => p.side === side && p.op === op);
function setText(id,text) {if ($(id).textContent !== String(text)) $(id).textContent = text;}
function cell(row,text,cls='') {const td = document.createElement('td');td.textContent = text;td.className = cls;row.append(td);return td;}
function statusCell(row,text,status) {
  const td = cell(row,'',status > 1 ? 'bad' : '');
  const dot = document.createElement('span');dot.className = `status-dot ${status > 1 ? 'bad' : status === 0 ? 'inactive' : ''}`;dot.textContent = '●';
  td.append(dot,document.createTextNode(text));
}
function renderTables(h) {
  const akey = JSON.stringify([side,h.actuators,h.lifecycle]);
  if (tableKeys.actuators !== akey) {
    tableKeys.actuators = akey; const rows = document.createDocumentFragment();
    for (const [index,a] of Object.entries(h.actuators || {}).sort((a,b) => +a[0]-b[0])) {
      const row = document.createElement('tr');cell(row,index,'index');cell(row,a.name,'name');
      statusCell(row,a.enabled ? 'on':'off',a.enabled ? 1 : h.lifecycle === 2 ? 2 : 0);
      cell(row,a.issue || '—',a.issue ? 'issue bad' : 'issue');cell(row,a.error || '—',a.error ? 'warn' : ''); rows.append(row);
    }
    $('actuators').replaceChildren(rows);
  }
  const ckey = JSON.stringify([side,h.comms]);
  if (tableKeys.comms !== ckey) {
    tableKeys.comms = ckey;const rows = document.createDocumentFragment();let previous = '';
    const entries = Object.entries(h.comms || {}).sort((a,b) => a[0].slice(0,2).localeCompare(b[0].slice(0,2)) || +a[0].slice(2)-+b[0].slice(2));
    for (const [,c] of entries) {
      let name = c.name, type = c.transmit ? 'Transmit' : /palm/.test(name) ? 'Palm tactile' : /thumb|index|middle|ring|baby/.test(name) ? 'Finger tactile' : 'Actuator';
      name = name.replace(/^(actuator_|finger_tactile_|tactile_|palm_tactile_|transmit_)/,'');
      const row = document.createElement('tr');cell(row,type === previous ? '' : type,'type'); previous = type;
      cell(row,name,'name');statusCell(row,['inactive','ok','lost','failed'][c.status] || 'unknown',c.status);
      cell(row,Number.isFinite(c.ms) ? c.ms.toFixed(1) : '—','number');rows.append(row);
    }
    $('comms').replaceChildren(rows);
  }
}
function renderController(h) {
  const l = local[side], current = active(h);
  if (l.lastActive !== current) {l.selection = current;l.group = current === 'joint_position_controller' ? 'joint_position' : current === 'joint_impedance_controller' ? 'joint_impedance' : 'common';l.lastActive = current;fieldKey = '';}
  const available = h.controllers?.available || [];
  const key = JSON.stringify([current,available]);
  if ($('controller').dataset.key !== key) {
    $('controller').dataset.key = key;
    $('controller').replaceChildren(...Object.entries(titles).map(([name,title]) => {
      const option = new Option(title + (name === current ? ' — active':''),name);
      option.disabled = !available.includes(name); return option;
    }));
  }
  $('controller').value = l.selection || current || 'joint_position_controller';
  $('controller').disabled = !usable(h) || !h.controllers?.fresh || !!h.controllers?.chained_by || busy('switch_controller');
  $('switch').disabled = $('controller').disabled || !$('controller').value || $('controller').value === current;
  setText('chain',h.controllers?.chained_by ? `Commanded by ${h.controllers.chained_by}` : '');
}
function draft() {
  const l = local[side],group = l.group || 'common';
  return l.drafts[group] || null;
}
function valuesForGroup(h,group) {return Object.fromEntries(groups[group].map(key => [key,structuredClone(h.config?.[key] ?? null)]));}
function renderFields(h) {
  const l = local[side], group = l.group || 'common';
  $('group').value = group;
  $('group').disabled = !connected;
  const values = draft() || valuesForGroup(h,group);
  const key = JSON.stringify([side,group,values,h.metadata]);
  if (fieldKey !== key) {
    fieldKey = key;const fragment = document.createDocumentFragment();
    const inputRow = (name,value,index,label) => {
      const row = document.createElement('div');row.className = 'field';
      const text = document.createElement('label'), id = `field-${name}-${index ?? 'single'}`;text.htmlFor = id;text.textContent = label;row.append(text);
      let input;
      if (name === 'workspace_clamp') {input = document.createElement('select');input.append(new Option('Nearest','nearest'),new Option('Preserve flexion','preserve_flexion'));input.value = value || 'nearest';}
      else {input = document.createElement('input');input.type = typeof value === 'boolean' ? 'checkbox' : 'number';
        if (input.type === 'checkbox') input.checked = value;
        else {input.value = value ?? '';input.step = 'any';input.min = 0;if (index !== undefined) input.max = name === 'max_effort' ? 2000 : 1;}
      }
      input.id = id;input.dataset.parameter = name;if(index !== undefined) input.dataset.index = index;
      input.addEventListener('input',() => editField(input));row.append(input);
      const unit = document.createElement('span');unit.className='unit';unit.textContent = name.endsWith('cutoff_freq') ? 'Hz' : name.endsWith('deadband') ? 'rad' : '';if(index === undefined && unit.textContent) row.append(unit);
      return row;
    };
    for (const name of groups[group]) {
      const label = labels[name] || labels[name.split('.').at(-1)];
      if (Array.isArray(values[name])) {
        const heading = document.createElement('div');heading.className = 'array-heading';
        const title = document.createElement('strong');title.textContent = label;
        const allLabel = document.createElement('label');allLabel.textContent = 'All';allLabel.htmlFor = `all-${name}`;
        const all = document.createElement('input');all.type='number';all.id=`all-${name}`;all.min=0;all.max=name==='max_effort' ? 2000 : 1;all.step='any';all.value=name==='max_effort' ? 1000 : .8;
        const setAll=document.createElement('button');setAll.type='button';setAll.textContent='Set all';
        setAll.onclick=()=>{
          if(all.value==='' || !all.checkValidity()) {all.reportValidity();return;}
          if(!l.drafts[group]) l.drafts[group]=valuesForGroup(h,group);
          l.drafts[group][name]=values[name].map(()=>Number(all.value));fieldKey='';renderFields(hands[side]);
        };
        heading.append(title,allLabel,all,setAll);fragment.append(heading);
        const table=document.createElement('table');table.className='parameter-matrix';
        const head=document.createElement('thead'),tr=document.createElement('tr');
        for(const text of ['',0,1,2,3]) {const th=document.createElement('th');th.textContent=text;tr.append(th);}head.append(tr);table.append(head);
        const body=document.createElement('tbody'),names=(name==='max_effort' ? h.metadata?.actuator_names : h.metadata?.joint_names) || [];
        const fingers=[...new Set(names.map(n=>n.split('_')[0]))];
        for(const finger of fingers) {
          const row=document.createElement('tr');cell(row,finger,'finger');
          for(let column=0;column<4;column++) {
            const index=names.findIndex(n=>n===`${finger}_${name==='max_effort' ? 'actuator' : 'joint'}${column}`);
            const td=cell(row,index<0 ? '—' : '');
            if(index>=0) {
              const field=inputRow(name,values[name][index],index,names[index]);
              const input=field.querySelector('input');input.setAttribute('aria-label',`${label}: ${names[index]}`);td.append(input);
            }
          }
          body.append(row);
        }
        table.append(body);fragment.append(table);
      } else fragment.append(inputRow(name,values[name],undefined,label));
    }
    $('fields').replaceChildren(fragment);
  }
  let count = 0;
  for (const input of $('fields').querySelectorAll('[data-parameter]')) {
    const name=input.dataset.parameter,index=input.dataset.index;
    const a=index === undefined ? values[name] : values[name]?.[index];
    const b=index === undefined ? h.config?.[name] : h.config?.[name]?.[index];
    const changed = JSON.stringify(a) !== JSON.stringify(b);input.classList.toggle('changed',changed);if(changed) count++;
    input.disabled = !usable(h) || !h.config || busy('set_parameters');
  }
  for(const input of $('fields').querySelectorAll('.array-heading input,.array-heading button')) input.disabled=!usable(h) || !h.config || busy('set_parameters');
  $('apply').disabled = !usable(h) || !h.config || !count || busy('set_parameters');
  $('revert').disabled = !count || busy('set_parameters');
  setText('apply-label',`Apply to ${side}`);setText('changes',count ? `${count} change${count === 1 ? '' : 's'}` : '');
  $('launch').disabled = !connected || !h.launch;
  $('launch').title = h.launch ? 'Read-only values from robot_description' : 'robot_description or this hand’s hardware block is unavailable';
  if (h.launch) {
    const dl=document.createElement('dl');for(const [name,value] of Object.entries(h.launch)) {const dt=document.createElement('dt'),dd=document.createElement('dd');dt.textContent=name;dd.textContent=value;dl.append(dt,dd);} $('launch-values').replaceChildren(dl);
  }
}
function editField(input) {
  const l = local[side], group = l.group || 'common';
  if (!l.drafts[group]) l.drafts[group] = valuesForGroup(hands[side],group);
  const value = input.type === 'checkbox' ? input.checked : input.type === 'number' ? (input.value === '' ? null : Number(input.value)) : input.value;
  if (input.dataset.index !== undefined) l.drafts[group][input.dataset.parameter][+input.dataset.index] = value;
  else l.drafts[group][input.dataset.parameter] = value;
  fieldKey = JSON.stringify([side,group,l.drafts[group],hands[side].metadata]);
  setText('parameter-result','');renderFields(hands[side]);
}
const levelName = level => ({10:'DEBUG',20:'INFO',30:'WARN',40:'ERROR',50:'FATAL'}[level] || String(level));
const timeText = row => new Date(row.sec*1000 + row.nanosec/1e6).toLocaleTimeString('en-GB',{hour12:false}) + '.' + String(Math.floor(row.nanosec/1e6)).padStart(3,'0');
const logText = row => `${timeText(row)} [${levelName(row.level)}] [${row.name}] ${row.message}`;
function renderLogs(h) {
  const rows=(h.logs || []).filter(row => row.seq > local[side].cleared && row.level >= +$('level').value);
  const key=JSON.stringify([side,$('level').value,rows]);if (key === logKey) return;logKey=key;
  const box=$('log-lines'),atBottom=box.scrollHeight-box.scrollTop-box.clientHeight < 35;
  const fragment=document.createDocumentFragment();
  for (const row of rows) {
    const line=document.createElement('div');line.className=`log-line ${row.level >= 40 ? 'error' : row.level >= 30 ? 'warn' : ''}`;
    const time=document.createElement('time'),level=document.createElement('b'),message=document.createElement('span');time.textContent=timeText(row);level.textContent=`[${levelName(row.level)}]`;message.textContent=`[${row.name}] ${row.message}`;line.append(time,level,message);fragment.append(line);
  }
  box.replaceChildren(fragment);if(atBottom) box.scrollTop=box.scrollHeight;
}
function render() {
  const h=hands[side],l=local[side],enabled=usable(h);
  document.body.classList.toggle('stale',!enabled);
  for (const name of ['left','right']) {
    const tab=$(`${name}-tab`);tab.classList.toggle('selected',name===side);tab.setAttribute('aria-pressed',String(name===side));
    tab.disabled=!hands[name].present && name!==side;
    tab.querySelector('i').className=connected && hands[name].present ? ['','connected','running','faulted'][hands[name].lifecycle] || '' : '';
  }
  const permissions={run:h.lifecycle===1,stop:h.lifecycle===2,clear_fault:[1,3].includes(h.lifecycle),home:[1,2].includes(h.lifecycle) && h.homing_state!==2};
  for (const [op,ok] of Object.entries(permissions)) $(op).disabled=!enabled || !ok || busy(op);
  const homeLabels=['Home','Homed',`Homing ${h.home_seconds || 0} s`,h.home_timeout ? 'Home timed out' : 'Home failed'];
  $('home').querySelector('span').textContent=homeLabels[h.homing_state] || 'Home';$('home').className=['','homed','homing','failed'][h.homing_state] || '';
  const reason=poseReason(h);setText('pose-reason',reason);
  if(reason) l.unlock=0;
  const seconds=Math.max(0,Math.ceil((l.unlock-Date.now())/1000));
  $('unlock').disabled=!!reason || busy('unlock');$('unlock').classList.toggle('open',seconds>0);setText('unlock-label',seconds ? `${seconds} s` : 'Unlock');
  $('zero').disabled=$('v').disabled=!!reason || !seconds || busy('pose');
  setText('alert',!h.present ? 'No diagnostics' : h.alert ? h.alert_message || 'Error' : 'No alert');$('alert').className=h.alert===2 ? 'error' : h.alert===1 ? 'warn' : '';$('alert').title=$('alert').textContent;
  setText('broadcasters',`${h.controllers?.fresh ? h.controllers.broadcasters ?? '—' : '—'} / 3`);
  for(const [id,value] of [['rejected',h.rejected],['misses',h.loop?.misses],['cycles',h.loop?.cycles]]) setText(id,value===undefined ? '—' : value.toLocaleString('en-US'));
  for(const [id,value] of [['period',h.loop?.period],['compute',h.loop?.compute]]) setText(id,Number.isFinite(value) ? `${value.toFixed(3)} ms` : '—');
  document.querySelectorAll('.lifecycle li').forEach((item,i)=>item.classList.toggle('current',!!h.present && h.lifecycle===i));
  renderTables(h);renderController(h);renderFields(h);renderLogs(h);
  $('save').disabled=!connected;
}
for(const name of ['left','right']) $(`${name}-tab`).onclick=()=>{side=name;fieldKey='';logKey='';$('launch-values').hidden=true;$('launch').setAttribute('aria-expanded','false');setText('controller-result','');setText('parameter-result','');render();};
for(const op of ['run','stop','clear_fault','home']) $(op).onclick=async()=>{
  try {const result=await send(op);if(!result.ok && !result.data?.logged) notify(result.message);}catch(error){notify(error.message);}render();
};
$('unlock').onclick=async()=>{const target=side;try{const result=await send('unlock');if(result.ok)local[target].unlock=Date.now()+10000;else notify(result.message);}catch(error){notify(error.message);}render();};
for(const pose of ['zero','v']) $(pose).onclick=async()=>{try{const result=await send('pose',{pose});if(!result.ok)notify(result.message);}catch(error){notify(error.message);}render();};
$('controller').onchange=()=>{local[side].selection=$('controller').value;renderController(hands[side]);};
$('switch').onclick=async()=>{const target=side;setText('controller-result','');try{const result=await send('switch_controller',{controller:$('controller').value});if(target===side && !result.ok)setText('controller-result',result.message);}catch(error){if(target===side)setText('controller-result',error.message);}render();};
$('group').onchange=()=>{local[side].group=$('group').value;fieldKey='';setText('parameter-result','');renderFields(hands[side]);};
$('revert').onclick=()=>{delete local[side].drafts[local[side].group || 'common'];fieldKey='';setText('parameter-result','');renderFields(hands[side]);};
$('parameter-form').onsubmit=async event=>{
  event.preventDefault();const target=side,group=local[side].group || 'common',values=structuredClone(draft());
  if(!values)return;setText('parameter-result','');
  try{const result=await send('set_parameters',{group,values});
    if(result.ok){delete local[target].drafts[group];fieldKey='';}
    else if(target===side)setText('parameter-result',result.message);
  }catch(error){if(target===side)setText('parameter-result',error.message);}render();
};
$('launch').onclick=()=>{$('launch-values').hidden=!$('launch-values').hidden;$('launch').setAttribute('aria-expanded',String(!$('launch-values').hidden));};
document.addEventListener('click',event=>{if(!event.target.closest('.parameters .card-heading')){$('launch-values').hidden=true;$('launch').setAttribute('aria-expanded','false');}});
$('level').onchange=()=>renderLogs(hands[side]);
$('clear-log').onclick=()=>{local[side].cleared=Math.max(0,...(hands[side].logs || []).map(row=>row.seq));renderLogs(hands[side]);};
$('collapse').onclick=()=>{const collapsed=document.querySelector('.log').classList.toggle('collapsed');$('log-lines').hidden=collapsed;$('collapse').setAttribute('aria-expanded',String(!collapsed));};
$('save').onclick=async()=>{const target=side;try{const result=await send('get_log');if(!result.ok){notify(result.message);return;}
  const url=URL.createObjectURL(new Blob([result.data.map(logText).join('\n')+'\n'],{type:'text/plain;charset=utf-8'}));
  const date=new Date(),pad=n=>String(n).padStart(2,'0'),stamp=`${date.getFullYear()}${pad(date.getMonth()+1)}${pad(date.getDate())}_${pad(date.getHours())}${pad(date.getMinutes())}${pad(date.getSeconds())}`;
  const link=document.createElement('a');link.href=url;link.download=`aidin_hand2_${target}_${stamp}.log`;link.click();setTimeout(()=>URL.revokeObjectURL(url),1000);
}catch(error){notify(error.message);}};
setInterval(()=>{if(local[side].unlock)render();},200);
render();connect();
