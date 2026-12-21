/* DigiFrame — local web dashboard + captive portal pages */
#pragma once
#include <mbedtls/base64.h>

/**********************  12b. LOCAL WEB DASHBOARD  ********************/
/* Served by the ESP32 itself: http://digiframe.local on your home WiFi,
 * or http://192.168.4.1 in setup-hotspot mode (captive portal).
 * GIF upload, brightness, messages, character pack, WiFi
 * config, live logs. No cloud, no open ports. */
const char DASH_HTML[] PROGMEM = R"HTML(<!doctype html><html lang=en><head>
<meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>DigiFrame HA</title>
<style>
:root{--bg:#0b0f19;--card:#131a2a;--bd:#232d42;--in:#1a2234;--ac:#ff5078;--ac2:#38bdf8;--ok:#22c55e;--tx:#f1f5f9;--mu:#94a3b8}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--tx);font-family:system-ui,-apple-system,sans-serif;font-size:14px;line-height:1.4}
.top{position:sticky;top:0;z-index:20;background:rgba(11,15,25,.9);backdrop-filter:blur(10px);border-bottom:1px solid var(--bd);padding:10px 16px}
.top-in{max-width:940px;margin:auto;display:flex;flex-wrap:wrap;gap:10px;align-items:center;justify-content:space-between}
.brand{display:flex;align-items:center;gap:8px;font-weight:700;font-size:17px}
.pill{font-size:11px;padding:2px 8px;border-radius:999px;background:var(--in);border:1px solid var(--bd);color:var(--mu);font-weight:600}
.pill.live{color:var(--ok);border-color:rgba(34,197,94,.4);background:rgba(34,197,94,.12)}
.pill.off{color:#f87171;border-color:rgba(248,113,113,.4);background:rgba(248,113,113,.12)}
.wrap{max-width:940px;margin:0 auto;padding:14px 14px 40px}
.tabs{display:flex;gap:6px;background:var(--card);border:1px solid var(--bd);padding:5px;border-radius:12px;margin-bottom:14px}
.tab{flex:1;background:transparent;color:var(--mu);border:0;padding:8px 10px;border-radius:8px;font-weight:600;cursor:pointer;font-size:13px}
.tab.act{background:var(--ac);color:#fff}
.pane{display:none}.pane.act{display:block}
.grid{display:grid;grid-template-columns:1fr;gap:14px}
@media(min-width:740px){.grid{grid-template-columns:1fr 1fr}}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:14px}
.card h2{margin:0 0 10px;font-size:13px;text-transform:uppercase;letter-spacing:.06em;color:var(--mu);display:flex;justify-content:space-between;align-items:center}
.row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
input,select,textarea{background:var(--in);color:var(--tx);border:1px solid var(--bd);border-radius:8px;padding:7px 9px;font-size:13px;font-family:inherit}
input[type=range]{padding:0;accent-color:var(--ac)}
input[type=color]{padding:0;width:36px;height:30px;border:0;background:none;cursor:pointer}
button{background:var(--ac);color:#fff;border:0;border-radius:8px;padding:7px 12px;font-size:13px;font-weight:600;cursor:pointer}
button.sec{background:var(--in);color:var(--tx);border:1px solid var(--bd)}
button.ok{background:#16a34a}
button:active{transform:scale(.98)}
.seg{display:flex;gap:4px;background:var(--in);padding:3px;border-radius:9px;border:1px solid var(--bd)}
.seg button{flex:1;background:transparent;color:var(--mu);padding:5px 8px;font-size:12px}
.seg button.act{background:var(--ac2);color:#06121f}
.cv{width:272px;height:272px;max-width:100%;background:#070a12;border-radius:12px;border:2px solid #2a354d;display:block;margin:0 auto 10px;image-rendering:pixelated;box-shadow:0 8px 24px rgba(0,0,0,.45)}
.stats{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.stat{background:var(--in);border:1px solid var(--bd);border-radius:10px;padding:8px 10px}
.stat b{display:block;font-size:11px;color:var(--mu);font-weight:500}
.stat span{font-size:14px;font-weight:700}
.bar{height:6px;background:var(--in);border-radius:999px;overflow:hidden;margin:10px 0 4px;border:1px solid var(--bd)}
.bar>i{display:block;height:100%;background:linear-gradient(90deg,var(--ac2),var(--ac));width:0%}
.gifs{display:grid;grid-template-columns:repeat(auto-fill,minmax(122px,1fr));gap:8px;margin-bottom:12px}
.gcard{background:var(--in);border:1px solid var(--bd);border-radius:10px;padding:8px;display:flex;flex-direction:column;align-items:center;gap:6px;text-align:center}
.gcard.on{border-color:var(--ok);box-shadow:0 0 0 1px var(--ok)}
.gcard img{width:48px;height:48px;image-rendering:pixelated;border-radius:6px;background:#000;border:1px solid var(--bd)}
.gname{font-size:11px;word-break:break-all;color:var(--tx)}
.cgrid{display:grid;grid-template-columns:repeat(auto-fill,minmax(115px,1fr));gap:8px}
.citem{display:flex;align-items:center;justify-content:space-between;background:var(--in);border:1px solid var(--bd);border-radius:8px;padding:5px 8px;font-size:12px}
.days{display:flex;flex-wrap:wrap;gap:6px;margin-top:6px}
.days label{background:var(--in);border:1px solid var(--bd);padding:4px 7px;border-radius:6px;font-size:11px;cursor:pointer;display:flex;align-items:center;gap:4px}
.themes{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:10px}
.themes button{padding:5px 10px;font-size:12px}
.themes button.act{outline:2px solid #fff}
.st{font-size:12px;color:var(--mu);margin-top:6px}
.evli{display:flex;justify-content:space-between;align-items:center;gap:8px;background:var(--in);border:1px solid var(--bd);padding:6px 10px;border-radius:8px;margin-bottom:6px;font-size:12px}
pre{background:#070a12;border:1px solid var(--bd);padding:10px;border-radius:10px;max-height:260px;overflow:auto;font-size:11px;white-space:pre-wrap;margin:0;color:#cbd5e1}
</style></head><body>
<header class=top><div class=top-in>
  <div class=brand>&#9200; DigiFrame HA <span id=fwPill class=pill>v2.0</span> <span id=curr class="pill live">Clock</span></div>
  <div class=row>
    <button id=pwrBtn class=sec onclick="togglePower()">&#9211; ON</button>
    <button class=sec onclick="api('stop')">&#9209; Clock</button>
    <button onclick="api('celebrate')">&#127881; Celebrate</button>
  </div>
</div></header>

<main class=wrap>
  <nav class=tabs>
    <button class="tab act" onclick="showTab('live',this)">Live</button>
    <button class=tab onclick="showTab('media',this)">Media</button>
    <button class=tab onclick="showTab('disp',this)">Display</button>
    <button class=tab onclick="showTab('sys',this)">System</button>
  </nav>

  <section id=p_live class="pane act"><div class=grid>
    <div class=card>
      <h2>Live Matrix Preview <span id=capSt style="font-size:11px;text-transform:none;color:var(--ac2)">64&times;64 RGB565</span></h2>
      <canvas id=matCv class=cv width=512 height=512></canvas>
      <div class=row style="justify-content:center;margin-bottom:12px">
        <button id=liveBtn onclick="toggleLive()">&#9654; Live</button>
        <button class=sec onclick="grabFrame()">&#8635; Snap</button>
        <button class=sec onclick="savePng()">&#128248; PNG</button>
        <button id=recBtn class=sec onclick="toggleRec()">&#127916; Rec</button>
        <label style="font-size:12px;display:flex;align-items:center;gap:4px"><input type=checkbox id=ledStyle checked onchange="drawMatrix()"> LED</label>
      </div>
      <h2>Quick Controls <span id=bVal class=pill>100</span></h2>
      <input type=range min=1 max=255 value=100 id=b style="width:100%;margin-bottom:10px" oninput="bVal.textContent=this.value" onchange="api('brightness','v='+b.value)">
      <div class=row style="justify-content:space-between">
        <div class=seg style="flex:1;min-width:170px">
          <button id=nm0 onclick="setNm(0)">Night: Auto</button>
          <button id=nm1 onclick="setNm(1)">On</button>
          <button id=nm2 onclick="setNm(2)">Off</button>
        </div>
        <select id=scnSel onchange="if(this.value){api('scene','v='+this.value);this.value=''}" style="width:140px">
          <option value="">Scene Event...</option>
          <option value=Random>Random</option><option value=Fox>Fox</option><option value=Cat>Cat</option>
          <option value=Bunny>Bunny</option><option value=Penguin>Penguin</option><option value=Frog>Frog</option>
          <option value=Ghost>Ghost</option><option value=Duck>Duck</option><option value=Robot>Robot</option>
          <option value=Buddy>Buddy</option><option value=Chase>Chase</option><option value=Duo>Duo</option>
          <option value=Bike>Bike</option><option value=F1>F1</option><option value=Rocket>Rocket</option>
          <option value=Hero>Hero</option><option value=DragonBall>DragonBall</option>
          <option value=Shenlong>Shenlong</option><option value=Wizard>Wizard</option>
          <option value=Snitch>Snitch</option>
        </select>
      </div>
    </div>

    <div style="display:flex;flex-direction:column;gap:14px">
      <div class=card>
        <h2>Message &amp; Rich Alert</h2>
        <textarea id=m placeholder="Hello!\nUse \n for new lines" style="width:100%;height:72px;margin-bottom:8px"></textarea>
        <div class=row style="justify-content:space-between">
          <div class=row>
            <input type=color id=mCol value="#ffd296" title="Text color">
            <input id=mDur type=number min=0 value=60 style="width:66px" title="Duration (sec, 0=pin)">
            <span class=st style="margin:0">s</span>
            <label style="font-size:12px"><input type=checkbox id=mBlk> Blink</label>
            <label style="font-size:12px"><input type=checkbox id=mWak> Wake</label>
          </div>
          <button onclick="sendAlert()">Send</button>
        </div>
        <div class=st>Rich alerts support UTF-8 emojis, auto-expire, and return to the clock.</div>
      </div>

      <div class=card>
        <h2>Telemetry</h2>
        <div id=sysStats class=stats>
          <div class=stat><b>Heap</b><span>...</span></div>
          <div class=stat><b>PSRAM</b><span>...</span></div>
          <div class=stat><b>Temp</b><span>...</span></div>
          <div class=stat><b>WiFi / Up</b><span>...</span></div>
        </div>
        <div class=bar><i id=fsBar></i></div>
        <div id=fsTxt class=st>Storage: ...</div>
      </div>
    </div>
  </div></section>

  <section id=p_media class=pane><div style="display:flex;flex-direction:column;gap:14px">
    <div class=card>
      <h2>GIF Library <span id=gifCnt class=pill>0</span></h2>
      <div id=l class=gifs></div>
      <div class=row>
        <input type=file id=f accept=.gif style="flex:1;min-width:160px">
        <input id=n placeholder="custom name" style="width:120px">
        <label style="font-size:12px"><input type=checkbox id=p> character pack (c_)</label>
        <button onclick="up()">Upload GIF</button>
      </div>
      <div class=row style="margin-top:10px;padding-top:10px;border-top:1px solid var(--bd)">
        <span>Random cameo every</span>
        <input id=iv type=number min=0 value=10 style="width:64px">
        <span>min (0 = off)</span>
        <button class=sec onclick="api('interval','m='+iv.value)">Apply</button>
      </div>
    </div>

    <div class=card>
      <h2>Special Days</h2>
      <div id=ev></div>
      <div class=row style="margin-top:8px">
        <input id=ed placeholder="MM-DD" style="width:80px">
        <select id=et><option value=custom>custom (fireworks)</option><option value=birthday>birthday (cake)</option></select>
        <input id=em placeholder="Celebration message" style="flex:1;min-width:140px">
        <button onclick="addEv()">Add / Update</button>
      </div>
    </div>

    <div class=card>
      <h2>Countdown (Holidays &amp; Custom)</h2>
      <div class=row>
        <select id=cdMode onchange="updCdUi()">
          <option value=auto>Auto (Xmas / Neujahr / Custom)</option>
          <option value=xmas>Weihnachten (24.12.)</option>
          <option value=newyear>Silvester / Neujahr</option>
          <option value=custom>Custom Event</option>
          <option value=off>Aus</option>
        </select>
        <input id=cdLabel placeholder="Name (z.B. Urlaub)" maxlength=16 style="width:150px">
        <input id=cdDate type=date style="width:145px">
        <button onclick="saveCd()">Save</button>
      </div>
      <div id=cdInfo class=hint style="margin-top:6px"></div>
    </div>
  </div></section>

  <section id=p_disp class=pane><div style="display:flex;flex-direction:column;gap:14px">
    <div class=card>
      <h2>Theme Presets &amp; Colors</h2>
      <div id=themeBtns class=themes>
        <button class=sec onclick="pickTheme('Pastel')">Pastel</button>
        <button class=sec onclick="pickTheme('Cyberpunk')">Cyberpunk</button>
        <button class=sec onclick="pickTheme('Warm')">Warm</button>
        <button class=sec onclick="pickTheme('Ocean')">Ocean</button>
        <button class=sec onclick="pickTheme('Forest')">Forest</button>
        <button class=sec onclick="pickTheme('Alarm')">Alarm</button>
        <button class=sec onclick="pickTheme('Christmas')">Christmas</button>
        <button class=sec onclick="pickTheme('Custom')">Custom</button>
      </div>
      <div class=cgrid>
        <div class=citem><span>Hour</span><input type=color id=cH value="#ffb3de"></div>
        <div class=citem><span>Min</span><input type=color id=cM value="#ffb3de"></div>
        <div class=citem><span>Colon</span><input type=color id=cC value="#ffb3de"></div>
        <div class=citem><span>Secs</span><input type=color id=cS value="#ffb3de"></div>
        <div class=citem><span>Date</span><input type=color id=cD value="#c8beff"></div>
        <div class=citem><span>Temp</span><input type=color id=cT value="#add8ff"></div>
        <div class=citem><span>Calendar</span><input type=color id=cCtm value="#ffffff"></div>
      </div>
    </div>

    <div class=grid>
      <div class=card>
        <h2>Night Mode Schedules</h2>
        <select id=nmo style="width:100%;margin-bottom:10px"><option value=0>Auto (Schedule)</option><option value=1>Force ON</option><option value=2>Force OFF</option></select>
        <div><b>Schedule 1</b> &nbsp; <input id=ns type=number min=0 max=23 style="width:52px">h &ndash; <input id=ne type=number min=0 max=23 style="width:52px">h
          <div class=days><label><input type=checkbox id=nd0>Su</label><label><input type=checkbox id=nd1>Mo</label><label><input type=checkbox id=nd2>Tu</label><label><input type=checkbox id=nd3>We</label><label><input type=checkbox id=nd4>Th</label><label><input type=checkbox id=nd5>Fr</label><label><input type=checkbox id=nd6>Sa</label></div>
        </div>
        <div style="margin-top:10px;padding-top:10px;border-top:1px solid var(--bd)"><b>Schedule 2</b> &nbsp; <input id=ns2 type=number min=0 max=23 style="width:52px">h &ndash; <input id=ne2 type=number min=0 max=23 style="width:52px">h
          <div class=days><label><input type=checkbox id=nd2_0>Su</label><label><input type=checkbox id=nd2_1>Mo</label><label><input type=checkbox id=nd2_2>Tu</label><label><input type=checkbox id=nd2_3>We</label><label><input type=checkbox id=nd2_4>Th</label><label><input type=checkbox id=nd2_5>Fr</label><label><input type=checkbox id=nd2_6>Sa</label></div>
        </div>
      </div>

      <div class=card>
        <h2>Panel, Weather &amp; Timezone</h2>
        <div class=row style="margin-bottom:8px">
          <select id=lang><option value=0>English</option><option value=1>Deutsch</option></select>
          <select id=tfm><option value=0>12-hour</option><option value=1>24-hour</option></select>
          <select id=rot><option value=0>0&deg;</option><option value=90>90&deg;</option><option value=180>180&deg;</option><option value=270>270&deg;</option></select>
        </div>
        <div class=row style="margin-bottom:8px">
          <select id=cord style="flex:1"><option value=0>RGB</option><option value=1>RBG</option><option value=2>GRB</option><option value=3>GBR</option><option value=4>BRG</option><option value=5>BGR</option></select>
          <select id=cdepth style="flex:1"><option value=5>5-bit (Fast)</option><option value=6>6-bit (Balanced)</option><option value=8>8-bit (16M)</option><option value=4>4-bit (Min RAM)</option></select>
        </div>
        <div class=row style="margin-bottom:6px">
          <input id=cityQ placeholder="Search city (e.g. Vienna)..." style="flex:1" onkeydown="if(event.key==='Enter')findCity()">
          <button type=button class=sec onclick="findCity()">&#128269; Find</button>
        </div>
        <div id=cityRes class=st style="margin-bottom:6px"></div>
        <div class=row style="margin-bottom:8px">
          <input id=la placeholder="Lat" style="flex:1">
          <input id=lo placeholder="Lon" style="flex:1">
        </div>
        <select id=tzSel onchange="onTzChange()" style="width:100%;margin-bottom:6px">
          <option value="CET-1CEST,M3.5.0,M10.5.0/3">Europe: Vienna, Berlin, Paris, Rome</option>
          <option value="GMT0BST,M3.5.0/1,M10.5.0">Europe: London, Dublin, Lisbon</option>
          <option value="EET-2EEST,M3.5.0/3,M10.5.0/4">Europe: Athens, Helsinki, Kyiv</option>
          <option value="EST5EDT,M3.2.0,M11.1.0">US: Eastern</option>
          <option value="CST6CDT,M3.2.0,M11.1.0">US: Central</option>
          <option value="MST7MDT,M3.2.0,M11.1.0">US: Mountain</option>
          <option value="PST8PDT,M3.2.0,M11.1.0">US: Pacific</option>
          <option value="AEST-10AEDT,M10.1.0,M4.1.0/3">Australia: Sydney</option>
          <option value="JST-9">Asia: Tokyo, Seoul</option>
          <option value="UTC0">UTC</option>
          <option value="custom">Custom POSIX string...</option>
        </select>
        <div id=tzCustomDiv style="display:none"><input id=tzCustom placeholder="POSIX TZ string" style="width:100%"></div>
      </div>
    </div>
    <button class=ok onclick="saveAll()" style="width:100%;padding:11px;font-size:15px">&#128190; Save Display Settings</button>
    <div id=savSt class=st style="text-align:center;min-height:18px"></div>
  </div></section>

  <section id=p_sys class=pane><div style="display:flex;flex-direction:column;gap:14px">
    <div class=grid>
      <div class=card>
        <h2>WiFi &amp; Home Assistant (MQTT)</h2>
        <input id=ws placeholder="WiFi SSID" style="width:100%;margin-bottom:8px">
        <input id=wp type=password placeholder="WiFi Password (leave blank to keep)" style="width:100%;margin-bottom:10px">
        <label style="display:flex;align-items:center;gap:6px;margin-bottom:8px"><input type=checkbox id=mqe> Enable Home Assistant MQTT</label>
        <div class=row style="margin-bottom:8px">
          <input id=mqh placeholder="Broker IP / Host" style="flex:1">
          <input id=mqp type=number placeholder="1883" style="width:76px">
        </div>
        <div class=row style="margin-bottom:10px">
          <input id=mqu placeholder="MQTT User" style="flex:1">
          <input id=mqw type=password placeholder="MQTT Pass" style="flex:1">
        </div>
        <button class=ok onclick="saveAll()" style="width:100%">&#128190; Save Network &amp; MQTT</button>
      </div>

      <div class=card>
        <h2>Firmware (OTA) &amp; Device</h2>
        <input type=file id=fw accept=.bin style="width:100%;margin-bottom:8px">
        <div class=row style="margin-bottom:8px">
          <button onclick="ota()" style="flex:1">&#9889; Update Firmware</button>
          <button type=button class=sec onclick="checkUpd()">&#128269; Check Update</button>
          <button class=sec onclick="if(confirm('Reboot DigiFrame?'))api('reboot')">&#128260; Reboot</button>
        </div>
        <div id=ost class=st>Upload DigiFrame.ino.bin &mdash; reboots automatically.</div>
        <div id=updSt class=st style="margin-top:4px"></div>
        <div style="margin-top:10px;padding-top:10px;border-top:1px solid var(--bd)">
          <div class=row>
            <button type=button class=sec onclick="location.href='/api/config/backup'" style="flex:1">&#11015; Backup Config</button>
            <input type=file id=cfgUp accept=.json style="display:none" onchange="restoreCfg()">
            <button type=button class=sec onclick="$('cfgUp').click()" style="flex:1">&#11014; Restore Config</button>
          </div>
          <div id=cfgSt class=st style="margin-top:4px"></div>
        </div>
      </div>
    </div>

    <div class=card>
      <h2>Live Logs <button class=sec onclick="loadLogs()" style="padding:3px 9px;font-size:11px">&#8635; Refresh</button></h2>
      <pre id=log></pre>
    </div>
  </div></section>
</main>

<script>
const $=id=>document.getElementById(id);
function showTab(name,btn){
 document.querySelectorAll('.pane').forEach(p=>p.classList.remove('act'));
 document.querySelectorAll('.tab').forEach(b=>b.classList.remove('act'));
 $('p_'+name).classList.add('act');btn.classList.add('act');
}
async function api(ep,body){
 await fetch('/api/'+ep,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body||''});
 await Promise.all([load(),loadLogs(),loadCfg(),loadEv()]);
}
async function sendAlert(){
 let t=$('m').value.trim();if(!t)return;
 let col=$('mCol').value,dur=parseInt($('mDur').value||'60',10),blk=$('mBlk').checked,wak=$('mWak').checked;
 if(col==='#ffd296'&&dur===60&&!blk&&!wak){await api('msg','t='+encodeURIComponent(t));return;}
 await fetch('/api/notify',{method:'POST',headers:{'Content-Type':'application/json'},
  body:JSON.stringify({text:t,color:col,border:blk?col:'',blink:blk,duration:dur,wake:wak,priority:1})});
 load();
}
function setNm(v){$('nmo').value=v;api('saveall','no='+v);}
function pickTheme(t){api('theme','v='+encodeURIComponent(t));}
let curFw='';
async function load(){try{
 let [r,sr,r2]=await Promise.all([fetch('/api/list'),fetch('/api/state'),fetch('/api/sysinfo')]);
 let j=await r.json(),st=await sr.json();
 let md=['Clock','Message','GIF','Celebration','Test','Setup','Widget','Image'][st.mode]||'Unknown';
 let curtxt=md;
 if((st.mode==1||st.mode==3||st.mode==6||st.mode==7)&&st.msg)curtxt+=': '+st.msg;
 if((st.mode==2||st.mode==3)&&st.gif){let gn=st.gif.replace(/^\//,'');if(gn)curtxt+=' ('+gn+')';}
 let cp=$('curr');cp.textContent=st.power===false?'DISPLAY OFF':curtxt;
 cp.className='pill '+(st.power===false?'off':'live');
 let pb=$('pwrBtn');pb.dataset.on=st.power?'1':'0';pb.textContent=st.power?'\u23FB ON':'\u23FB OFF';
 document.querySelectorAll('#themeBtns button').forEach(b=>b.classList.toggle('act',b.textContent===st.theme));
 if(r2.ok){
  let s=await r2.json();
  if(s.fwVersion){curFw=s.fwVersion;$('fwPill').textContent='v'+s.fwVersion;}
  let uM=(s.fsUsed/1048576).toFixed(2),tM=(s.fsTotal/1048576).toFixed(2);
  let pct=s.fsTotal?Math.min(100,Math.round(s.fsUsed*100/s.fsTotal)):0;
  $('fsBar').style.width=pct+'%';$('fsTxt').textContent=`LittleFS: ${uM} MB / ${tM} MB (${pct}%)`;
  let tmp=s.temp!==undefined?s.temp.toFixed(1)+' \u00B0C':'N/A';
  if(s.indoorTemp!==undefined)tmp+=' / '+s.indoorTemp.toFixed(1)+'\u00B0 In';
  let up=s.uptime!==undefined?(Math.floor(s.uptime/3600)+'h '+Math.floor((s.uptime%3600)/60)+'m'):'-';
  $('sysStats').innerHTML=
   `<div class=stat><b>Heap</b><span>${(s.heapFree/1024).toFixed(1)} KB</span></div>`+
   `<div class=stat><b>PSRAM</b><span>${(s.psramFree/1048576).toFixed(2)} MB</span></div>`+
   `<div class=stat><b>Temp</b><span>${tmp}</span></div>`+
   `<div class=stat><b>WiFi / Up</b><span>${s.rssi||0} dBm &middot; ${up}</span></div>`;
 }
 $('gifCnt').textContent=j.length;
 $('l').innerHTML=j.map(g=>{
  let on=(st.mode==2&&st.gif===('/'+g))?' on':'';
  return `<div class="gcard${on}"><img src="/gifs/${encodeURIComponent(g)}"><div class=gname>${g}</div>`+
   `<div class=row><button onclick="api('play','g=${encodeURIComponent(g)}')">&#9654;</button>`+
   `<button class=sec onclick="api('del','g=${encodeURIComponent(g)}')">&#128465;</button></div></div>`;
 }).join('');
}catch(e){}}
async function up(){if(!$('f').files[0])return;let fd=new FormData();fd.append('file',$('f').files[0]);
 await fetch('/api/upload?name='+encodeURIComponent($('n').value)+'&pack='+($('p').checked?'1':'0'),{method:'POST',body:fd});load();}
async function loadLogs(){try{let r=await fetch('/api/logs');$('log').textContent=await r.text();$('log').scrollTop=$('log').scrollHeight;}catch(e){}}
function ota(){if(!$('fw').files[0]){$('ost').textContent='Pick a .bin first';return;}
 if(!confirm('Flash '+$('fw').files[0].name+' and reboot?'))return;
 let x=new XMLHttpRequest();x.open('POST','/api/ota');
 x.upload.onprogress=e=>{if(e.lengthComputable)$('ost').textContent='Uploading '+Math.round(100*e.loaded/e.total)+'%...';};
 x.onload=()=>{$('ost').textContent=x.responseText;};
 x.onerror=()=>{$('ost').textContent='Upload failed (connection lost)';};
 let fd=new FormData();fd.append('file',$('fw').files[0]);x.send(fd);$('ost').textContent='Uploading...';}
function onTzChange(){let s=$('tzSel'),d=$('tzCustomDiv');if(s.value==='custom'){d.style.display='block';}else{d.style.display='none';$('tzCustom').value=s.value;}}
function cmpVer(a,b){
 let pa=String(a||'0').replace(/^v/i,'').split('.').map(x=>parseInt(x,10)||0);
 let pb=String(b||'0').replace(/^v/i,'').split('.').map(x=>parseInt(x,10)||0);
 for(let i=0;i<3;i++){if((pa[i]||0)>(pb[i]||0))return 1;if((pa[i]||0)<(pb[i]||0))return -1;}
 return 0;
}
async function otaGh(url,tag){
 if(!confirm('Download and flash '+tag+' directly from GitHub and reboot?'))return;
 $('ost').style.color='#38bdf8';
 $('ost').textContent='Downloading & flashing '+tag+'... (takes ~30s, display shows OTA...)';
 try{
  let r=await fetch('/api/ota/github',{method:'POST',body:new URLSearchParams({url})});
  if(r.ok){
   $('ost').style.color='#34d399';
   $('ost').textContent='Update started — rebooting in ~30s...';
   setTimeout(()=>location.reload(),35000);
  }else{
   $('ost').style.color='#f87171';
   $('ost').textContent=await r.text();
  }
 }catch(e){$('ost').style.color='#f87171';$('ost').textContent='Request failed';}
}
async function checkUpd(){
 let el=$('updSt');el.textContent='Checking GitHub...';el.style.color='';
 try{
  let r=await fetch('https://api.github.com/repos/fscorrupt/DigiFrame-HA/releases/latest');
  if(r.status===404){el.textContent='No published release yet (running v'+(curFw||'?')+').';return;}
  if(!r.ok)throw new Error('HTTP '+r.status);
  let j=await r.json(),tag=j.tag_name||j.name||'';
  if(cmpVer(tag,curFw)>0){
   let as=j.assets||[],bin=as.find(a=>a.name&&/update.*\.bin$/i.test(a.name))||as.find(a=>a.name&&a.name.endsWith('.bin')&&!/fullflash/i.test(a.name));
   el.style.color='#facc15';
   el.innerHTML=`Update available: <b>${tag}</b> (current v${curFw}) &middot; <a href="${j.html_url}" target=_blank style="color:#60a5fa">Release</a>`+(bin?` &middot; <a href="${bin.browser_download_url}" target=_blank style="color:#94a3b8">Download</a> <button type=button style="padding:3px 9px;font-size:11px;margin-left:4px;background:#10b981;color:#052e16;font-weight:700" onclick="otaGh('${bin.browser_download_url}','${tag}')">&#9889; Install Now</button>`:'');
  }else{
   el.style.color='#34d399';
   el.textContent='Up to date (v'+(curFw||tag)+').';
  }
 }catch(e){el.style.color='#f87171';el.textContent='Update check failed (offline?)';}
}
async function findCity(){
 let q=$('cityQ').value.trim(),res=$('cityRes');if(!q)return;
 res.textContent='Searching...';
 try{
  let r=await fetch('https://geocoding-api.open-meteo.com/v1/search?name='+encodeURIComponent(q)+'&count=4&language=en&format=json');
  let j=await r.json();
  if(!j.results||!j.results.length){res.textContent='No city found.';return;}
  res.innerHTML=j.results.map((c,i)=>`<button type=button class=sec style="margin:2px 4px 2px 0;padding:3px 8px;font-size:11px" onclick="pickCity(${c.latitude},${c.longitude})">${c.name}${c.admin1?', '+c.admin1:''} (${c.country_code})</button>`).join('');
 }catch(e){res.textContent='City search failed.';}
}
function pickCity(la,lo){$('la').value=Number(la).toFixed(2);$('lo').value=Number(lo).toFixed(2);$('cityRes').textContent='Coordinates filled \u2014 click Save Display Settings below.';}
async function restoreCfg(){
 let f=$('cfgUp').files[0],st=$('cfgSt');if(!f)return;
 if(!confirm('Restore config from '+f.name+' and reboot?')){$('cfgUp').value='';return;}
 try{
  let txt=await f.text();JSON.parse(txt);
  let r=await fetch('/api/config/restore',{method:'POST',headers:{'Content-Type':'application/json'},body:txt});
  st.textContent=await r.text();st.style.color=r.ok?'#22c55e':'#f87171';
 }catch(e){st.textContent='Invalid JSON file';st.style.color='#f87171';}
 $('cfgUp').value='';
}
function togglePower(){let pb=$('pwrBtn');api('power','v='+(pb.dataset.on==='0'?'1':'0'));}
function updCdUi(){
 let m=$('cdMode').value,d=$('cdDate').value,l=$('cdLabel').value.trim(),info=$('cdInfo');
 let showC=(m==='custom'||m==='auto');
 $('cdLabel').style.display=showC?'':'none';
 $('cdDate').style.display=showC?'':'none';
 let txt='';
 if(m==='off')txt='Countdown deaktiviert.';
 else if(m==='xmas')txt='Zeigt Tage bis 24.12. (Heiligabend).';
 else if(m==='newyear')txt='Zeigt Tage bis 01.01. + 60-Sekunden-Finale an Silvester.';
 else if(m==='auto')txt='Dez 1–24: XMAS • Dez 25–31: Neujahr (+ 60s-Finale) • sonst: Custom Event.';
 else if(d){
  let t=new Date(d+'T12:00:00'),n=new Date();n.setHours(12,0,0,0);
  let diff=Math.round((t-n)/86400000);
  txt=(diff<0)?'Datum liegt in der Vergangenheit.':(diff===0?((l||'Event')+' ist heute!'):(diff+' Tage bis '+(l||'Event')+'.'));
 }else txt='Bitte Datum wählen und speichern.';
 info.textContent=txt;
}
async function saveCd(){
 let b=new URLSearchParams({mode:$('cdMode').value,date:$('cdDate').value,label:$('cdLabel').value.trim()});
 let r=await fetch('/api/countdown',{method:'POST',body:b});
 updCdUi();
 if(r.ok)$('cdInfo').textContent+=' (gespeichert)';
}
async function loadCfg(){try{let r=await fetch('/api/config'),j=await r.json();
 $('ws').placeholder=j.ssid?('SSID: '+j.ssid):'WiFi SSID';
 if(j.bright!==undefined){$('b').value=j.bright;$('bVal').textContent=j.bright;}
 if(j.interval!==undefined)$('iv').value=j.interval;
 if(j.lat)$('la').value=j.lat;if(j.lon)$('lo').value=j.lon;
 $('tfm').value=j['24h']?'1':'0';$('rot').value=j.rot;$('lang').value=j.lang;
 $('mqe').checked=!!j.mqttEn;if(j.mqttHost)$('mqh').value=j.mqttHost;if(j.mqttPort)$('mqp').value=j.mqttPort;if(j.mqttUser)$('mqu').value=j.mqttUser;
 $('cord').value=j.cord||0;if(j.cdepth)$('cdepth').value=j.cdepth;
 if(j.cdMode){$('cdMode').value=j.cdMode;}
 if(j.cdDate!==undefined)$('cdDate').value=j.cdDate;
 if(j.cdLabel!==undefined)$('cdLabel').value=j.cdLabel;
 updCdUi();
 if(j.timezone){
  let s=$('tzSel'),f=false;
  for(let i=0;i<s.options.length;i++){if(s.options[i].value===j.timezone){s.selectedIndex=i;f=true;break;}}
  if(!f){s.value='custom';$('tzCustom').value=j.timezone;$('tzCustomDiv').style.display='block';}
  else{$('tzCustom').value=j.timezone;$('tzCustomDiv').style.display='none';}
 }
 if(j.ns!==undefined)$('ns').value=j.ns;if(j.ne!==undefined)$('ne').value=j.ne;
 if(j.nd!==undefined)for(let i=0;i<7;i++)$('nd'+i).checked=(j.nd&(1<<i));
 if(j.ns2!==undefined)$('ns2').value=j.ns2;if(j.ne2!==undefined)$('ne2').value=j.ne2;
 if(j.nd2!==undefined)for(let i=0;i<7;i++)$('nd2_'+i).checked=(j.nd2&(1<<i));
 if(j.no!==undefined){$('nmo').value=j.no;for(let i=0;i<3;i++)$('nm'+i).classList.toggle('act',j.no==i);}
 if(j.cH)$('cH').value=j.cH;if(j.cM)$('cM').value=j.cM;if(j.cC)$('cC').value=j.cC;
 if(j.cS)$('cS').value=j.cS;if(j.cD)$('cD').value=j.cD;if(j.cT)$('cT').value=j.cT;if(j.cCtm)$('cCtm').value=j.cCtm;
}catch(e){}}
async function loadEv(){try{let r=await fetch('/api/events'),j=await r.json();
 $('ev').innerHTML=j.length?j.map(e=>`<div class=evli><span><b>${e.date}</b> [${e.type}] ${e.message}</span><button class=sec onclick="delEv('${e.date}')">&#128465;</button></div>`).join(''):'<div class=st>No special days yet</div>';
}catch(e){}}
async function addEv(){if(!$('ed').value)return;await fetch('/api/events',{method:'POST',
 headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'d='+encodeURIComponent($('ed').value)+'&t='+$('et').value+'&m='+encodeURIComponent($('em').value)});$('em').value='';loadEv();}
async function delEv(d){await fetch('/api/eventdel',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'d='+encodeURIComponent(d)});loadEv();}
async function saveAll(){
 let st=$('savSt');st.textContent='Saving...';st.style.color='#facc15';
 try{
  let p=new URLSearchParams();
  p.append('lang',$('lang').value);p.append('rot',$('rot').value);p.append('tfm',$('tfm').value);p.append('iv',$('iv').value);
  if($('ws').value){p.append('ws',$('ws').value);p.append('wp',$('wp').value);}
  if($('la').value&&$('lo').value){p.append('la',$('la').value);p.append('lo',$('lo').value);}
  let tv=($('tzSel').value==='custom')?$('tzCustom').value.trim():$('tzSel').value;
  if(tv)p.append('tz',tv);
  p.append('mqe',$('mqe').checked?'1':'0');p.append('mqh',$('mqh').value);
  p.append('mqp',$('mqp').value||1883);p.append('mqu',$('mqu').value);p.append('mqw',$('mqw').value);
  p.append('cord',$('cord').value);p.append('cdepth',$('cdepth').value);
  p.append('ns',$('ns').value||0);p.append('ne',$('ne').value||7);p.append('no',$('nmo').value||0);
  let m1=0;for(let i=0;i<7;i++)if($('nd'+i).checked)m1|=(1<<i);p.append('nd',m1);
  p.append('ns2',$('ns2').value||0);p.append('ne2',$('ne2').value||7);
  let m2=0;for(let i=0;i<7;i++)if($('nd2_'+i).checked)m2|=(1<<i);p.append('nd2',m2);
  ['cH','cM','cC','cS','cD','cT','cCtm'].forEach(k=>p.append(k,$(k).value));
  await fetch('/api/saveall',{method:'POST',body:p});
  st.textContent='Saved!';st.style.color='#22c55e';setTimeout(()=>st.textContent='',3000);loadCfg();
 }catch(e){st.textContent='Error saving!';st.style.color='#f87171';}
}
let lastBuf=null,liveTimer=null,frameBusy=false,recObj=null,recChunks=[];
async function grabFrame(){
 if(frameBusy)return;frameBusy=true;
 try{let r=await fetch('/api/frame',{cache:'no-store'});if(!r.ok)return;let ab=await r.arrayBuffer();
 if(ab.byteLength===8192){lastBuf=new Uint16Array(ab);drawMatrix();}}catch(e){}finally{frameBusy=false;}
}
function drawMatrix(){
 if(!lastBuf)return;let cv=$('matCv'),ctx=cv.getContext('2d'),led=$('ledStyle').checked;
 ctx.fillStyle='#070a12';ctx.fillRect(0,0,512,512);
 for(let y=0;y<64;y++){let row=y*64;for(let x=0;x<64;x++){
  let c=lastBuf[row+x],r=(((c>>11)&31)*255/31)|0,g=(((c>>5)&63)*255/63)|0,b=((c&31)*255/31)|0;
  if(led){if((r|g|b)===0){ctx.fillStyle='#131826';ctx.fillRect(x*8+3,y*8+3,2,2);}
  else{ctx.fillStyle=`rgb(${r},${g},${b})`;ctx.beginPath();ctx.arc(x*8+4,y*8+4,3.3,0,6.2832);ctx.fill();}}
  else if((r|g|b)!==0){ctx.fillStyle=`rgb(${r},${g},${b})`;ctx.fillRect(x*8,y*8,8,8);}
 }}
}
function toggleLive(){
 let b=$('liveBtn');
 if(liveTimer){clearInterval(liveTimer);liveTimer=null;b.textContent='\u25B6 Live';return;}
 grabFrame();liveTimer=setInterval(grabFrame,200);b.textContent='\u23F8 Pause';
}
async function savePng(){
 if(!lastBuf)await grabFrame();drawMatrix();
 let a=document.createElement('a');a.download='digiframe-'+Date.now()+'.png';
 a.href=$('matCv').toDataURL('image/png');a.click();$('capSt').textContent='PNG saved!';
}
function toggleRec(){
 let b=$('recBtn'),st=$('capSt');
 if(recObj&&recObj.state==='recording'){recObj.stop();return;}
 if(!window.MediaRecorder){st.textContent='Not supported';return;}
 if(!liveTimer)toggleLive();recChunks=[];
 let s=$('matCv').captureStream(10),m=MediaRecorder.isTypeSupported('video/webm;codecs=vp9')?'video/webm;codecs=vp9':'video/webm';
 recObj=new MediaRecorder(s,{mimeType:m});
 recObj.ondataavailable=e=>{if(e.data&&e.data.size>0)recChunks.push(e.data);};
 recObj.onstop=()=>{let a=document.createElement('a');a.href=URL.createObjectURL(new Blob(recChunks,{type:'video/webm'}));
  a.download='digiframe-clip-'+Date.now()+'.webm';a.click();b.textContent='\uD83C\uDFAC Rec';st.textContent='WebM saved!';};
 recObj.start();b.textContent='\u23F9 Stop';st.textContent='Recording...';
}
async function init(){await Promise.all([load(),loadLogs(),loadCfg(),loadEv(),grabFrame()]);setInterval(()=>{loadLogs();load();},10000);}
init();
</script></body></html>)HTML";

void handleUpload() {
  HTTPUpload &up = web.upload();
  if (up.status == UPLOAD_FILE_START) {
    String nm = web.arg("name");
    if (!nm.length()) nm = up.filename;
    nm.replace(" ", "_");
    if (!nm.endsWith(".gif")) nm += ".gif";
    if (web.arg("pack") == "1" && !nm.startsWith("c_")) nm = "c_" + nm;
    webUpload = LittleFS.open("/" + nm, "w");
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (webUpload) webUpload.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) {
    if (webUpload) webUpload.close();
    if (up.status == UPLOAD_FILE_END) mqttDiscoveryDirty = true;
  }
}

/* ---- OTA firmware update (dashboard "Firmware" section) ----
 * Streams an uploaded app image (DigiFrame.ino.bin) into the spare OTA
 * slot (the fatflash scheme has app0/app1) via Update, then reboots.
 * The first chunk must carry the esp_app_desc_t magic at offset 0x20 —
 * that's what distinguishes an app image from the bootloader/merged
 * images, so uploading the wrong .bin can't soft-brick the frame.
 * The whole upload is parsed inside one web.handleClient() call, so the
 * render loop never interleaves with flash writes. */
bool     otaBegun     = false;
String   otaError     = "";
uint32_t otaLastShown = 0;

void otaScreen(const String &line) {
  for (int b = 0; b < 2; b++) {          // paint both DMA buffers
    dma->fillScreen(0);
    dma->setTextSize(1);
    dma->setTextColor(C_MSG);
    dma->setCursor(2, 20);
    dma->print("UPDATING");
    dma->setTextColor(C_TEMP);
    dma->setCursor(2, 34);
    dma->print(line);
    dma->flipDMABuffer();
  }
}

void otaFail(const String &why) {
  otaError = why;
  Update.abort();
  otaBegun = false;
  if (weatherTaskHandle) vTaskResume(weatherTaskHandle);
  if (mqttTaskHandle)    vTaskResume(mqttTaskHandle);
  mode = MODE_CLOCK;
  logLine("OTA FAILED: " + why);
}

void handleOtaUpload() {
  HTTPUpload &up = web.upload();
  if (up.status == UPLOAD_FILE_START) {
    otaError     = "";
    otaLastShown = 0;
    logLine("OTA start: " + up.filename);
    if (weatherTaskHandle) vTaskSuspend(weatherTaskHandle); // touch heap/flash now
    if (mqttTaskHandle)    vTaskSuspend(mqttTaskHandle);
    closeGif();
    otaScreen("0 KB");
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { otaFail(Update.errorString()); return; }
    otaBegun = true;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!otaBegun) return;               // already failed — drain the rest silently
    if (up.totalSize == 0) {             // first chunk: verify app-image descriptor
      uint32_t magic = 0;
      if (up.currentSize >= 0x24) memcpy(&magic, up.buf + 0x20, 4);
      if (magic != 0xABCD5432UL) {
        otaFail("not an app image - upload DigiFrame.ino.bin");
        return;
      }
    }
    if (Update.write(up.buf, up.currentSize) != up.currentSize) {
      otaFail(Update.errorString());
      return;
    }
    uint32_t done = up.totalSize + up.currentSize;
    if (done - otaLastShown > 131072) {  // progress every ~128 KB
      otaLastShown = done;
      otaScreen(String(done / 1024) + " KB");
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (!otaBegun) return;
    otaBegun = false;
    if (Update.end(true)) {              // validates image + sets boot partition
      otaScreen("done!");
      logLine("OTA OK (" + String(up.totalSize / 1024) + " KB) - rebooting");
    } else otaFail(Update.errorString());
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (otaBegun) otaFail("upload aborted");
  }
}

size_t rawUploadOffset = 0;
void handleRawUpload() {
  HTTPUpload &up = web.upload();
  if (up.status == UPLOAD_FILE_START) {
    rawUploadOffset = 0;
    closeGif();
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!gifCanvas) return;
    size_t maxBytes = GIF_CANVAS_BYTES;
    if (rawUploadOffset < maxBytes) {
      size_t toCopy = min(up.currentSize, maxBytes - rawUploadOffset);
      memcpy(((uint8_t*)gifCanvas) + rawUploadOffset, up.buf, toCopy);
      rawUploadOffset += toCopy;
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (rawUploadOffset == GIF_CANVAS_BYTES) {
      uint32_t dur = web.hasArg("duration") ? (uint32_t)web.arg("duration").toInt() : 60;
      String cap   = web.arg("caption");
      bool wake    = (web.arg("wake") == "1" || web.arg("wake") == "true");
      imageCaption            = cap; imageCaption.trim();
      imageEndsAt             = dur ? (millis() + dur * 1000UL) : 0;
      imageWake               = wake;
      imageBrightnessOverride = 0;
      mode                    = MODE_IMAGE;
      mqttStateDirty          = true;
    }
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    rawUploadOffset = 0;
  }
}

static inline void frameDotColor(uint16_t c, bool led, int subX, int subY, uint8_t &r, uint8_t &g, uint8_t &b) {
  uint8_t cr = (uint8_t)(((c >> 11) & 31) * 255 / 31);
  uint8_t cg = (uint8_t)(((c >> 5) & 63) * 255 / 63);
  uint8_t cb = (uint8_t)((c & 31) * 255 / 31);
  if (!led) { r = cr; g = cg; b = cb; return; }
  r = 7; g = 10; b = 18;
  if (subX >= 3 || subY >= 3) return;
  if ((cr | cg | cb) == 0) {
    if ((subX == 1 || subX == 2) && (subY == 1 || subY == 2)) { r = 19; g = 24; b = 38; }
  } else if ((subX == 0 || subX == 2) && (subY == 0 || subY == 2)) {
    r = (uint8_t)((cr * 3) >> 2); g = (uint8_t)((cg * 3) >> 2); b = (uint8_t)((cb * 3) >> 2);
  } else {
    r = cr; g = cg; b = cb;
  }
}

static inline void putBE32(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
  p[2] = (uint8_t)(v >> 8);  p[3] = (uint8_t)v;
}

static uint32_t pngCrc32(const uint8_t *data, size_t len) {
  uint32_t crc = 0xFFFFFFFFUL;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int k = 0; k < 8; k++) crc = (crc & 1UL) ? ((crc >> 1) ^ 0xEDB88320UL) : (crc >> 1);
  }
  return crc ^ 0xFFFFFFFFUL;
}

void setupWeb() {
  web.on("/", HTTP_GET, []() {
    web.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    web.sendHeader("Pragma", "no-cache");
    web.sendHeader("Expires", "-1");
    web.send_P(200, "text/html", DASH_HTML);
  });
  web.on("/api/logs", HTTP_GET, []() {
    web.send(200, "text/plain", ctlLogsText());
  });
  web.on("/api/list", HTTP_GET, []() {
    web.send(200, "application/json", ctlListGifsJson());
  });
  web.on("/api/sysinfo", HTTP_GET, []() {
    JsonDocument doc;
    doc["fsTotal"] = LittleFS.totalBytes();
    doc["fsUsed"] = LittleFS.usedBytes();
    doc["heapFree"] = ESP.getFreeHeap();
    doc["heapSize"] = ESP.getHeapSize();
    doc["psramFree"] = ESP.getFreePsram();
    doc["psramSize"] = ESP.getFreePsram() ? ESP.getPsramSize() : 0;
    doc["rssi"] = WiFi.RSSI();
    doc["uptime"] = millis() / 1000UL;
    doc["resetReason"] = bootResetReason;
    doc["fwVersion"] = FW_VERSION;
    doc["power"] = displayPower;
    doc["nightActive"] = isNightMode;
    float outT = getDisplayOutdoorTemp();
    if (!isnan(outT)) doc["temp"] = outT;
    if (hasFreshIndoorTemp()) doc["indoorTemp"] = haIndoorTemp;
    String out; serializeJson(doc, out);
    web.send(200, "application/json", out);
  });
  web.on("/api/state", HTTP_GET, []() {
    JsonDocument doc;
    doc["mode"] = (int)mode;
    doc["power"] = displayPower;
    doc["nightActive"] = isNightMode;
    doc["theme"] = currentThemePreset;
    doc["notifs"] = countActiveNotifs();
    doc["pages"] = countActivePages();
    if (mode == MODE_MSG) doc["msg"] = scrollText;
    else if (mode == MODE_GIF) doc["gif"] = currentGifPath;
    else if (mode == MODE_CELEBRATE) {
      doc["msg"] = celebMsg;
      if (gifOpen) doc["gif"] = currentGifPath;
    }
    else if (mode == MODE_WIDGET) doc["msg"] = haWidget.title;
    else if (mode == MODE_IMAGE)  doc["msg"] = imageCaption;
    String out; serializeJson(doc, out);
    web.send(200, "application/json", out);
  });
  web.on("/api/frame", HTTP_GET, []() {
    if (!dma || !dma->getFrontShadow()) { web.send(503, "text/plain", "no framebuffer"); return; }
    size_t len = (size_t)PANEL_W * PANEL_H * 2;
    web.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    web.setContentLength(len);
    web.send(200, "application/octet-stream", "");
    web.sendContent((const char*)dma->getFrontShadow(), len);
  });
  web.on("/api/frame.bmp", HTTP_GET, []() {
    const uint16_t *fb = dma ? dma->getFrontShadow() : nullptr;
    if (!fb) { web.send(503, "text/plain", "no framebuffer"); return; }
    const bool led = (web.arg("led") != "0");
    const int scale = 4;
    const int w = PANEL_W * scale, h = PANEL_H * scale;
    const size_t imgBytes = (size_t)w * h * 3;
    const size_t totalBytes = 54 + imgBytes;
    uint8_t *bmp = (uint8_t*)ps_malloc(totalBytes);
    if (!bmp) { web.send(500, "text/plain", "oom"); return; }

    memset(bmp, 0, 54);
    bmp[0] = 'B'; bmp[1] = 'M';
    bmp[2] = totalBytes & 0xFF; bmp[3] = (totalBytes >> 8) & 0xFF;
    bmp[4] = (totalBytes >> 16) & 0xFF; bmp[5] = (totalBytes >> 24) & 0xFF;
    bmp[10] = 54; bmp[14] = 40;
    bmp[18] = w & 0xFF; bmp[19] = (w >> 8) & 0xFF;
    bmp[22] = h & 0xFF; bmp[23] = (h >> 8) & 0xFF;
    bmp[26] = 1; bmp[28] = 24;
    bmp[34] = imgBytes & 0xFF; bmp[35] = (imgBytes >> 8) & 0xFF;
    bmp[36] = (imgBytes >> 16) & 0xFF; bmp[37] = (imgBytes >> 24) & 0xFF;

    for (int outY = 0; outY < h; outY++) {
      int srcY = PANEL_H - 1 - (outY / scale);
      int subY = (scale - 1) - (outY % scale);
      const uint16_t *srcRow = fb + srcY * PANEL_W;
      uint8_t *dst = bmp + 54 + (size_t)outY * w * 3;
      for (int sx = 0; sx < PANEL_W; sx++) {
        uint16_t c = srcRow[sx];
        for (int subX = 0; subX < scale; subX++) {
          uint8_t pr, pg, pb;
          frameDotColor(c, led, subX, subY, pr, pg, pb);
          *dst++ = pb; *dst++ = pg; *dst++ = pr;
        }
      }
    }

    web.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    web.setContentLength(totalBytes);
    web.send(200, "image/bmp", "");
    WiFiClient cl = web.client();
    size_t sent = 0;
    while (sent < totalBytes && cl.connected()) {
      size_t n = min((size_t)4096, totalBytes - sent);
      size_t wlen = cl.write(bmp + sent, n);
      if (wlen == 0) break;
      sent += wlen;
    }
    free(bmp);
  });
  web.on("/api/frame.png", HTTP_GET, []() {
    const uint16_t *fb = dma ? dma->getFrontShadow() : nullptr;
    if (!fb) { web.send(503, "text/plain", "no framebuffer"); return; }
    const bool led = (web.arg("led") != "0");
    const int scale = 4;
    const int w = PANEL_W * scale, h = PANEL_H * scale;
    const size_t rowBytes = 1 + (size_t)w * 3;          // 769
    const size_t blkRows  = 64;
    const size_t blkLen   = blkRows * rowBytes;         // 49216
    const uint16_t nlen   = (uint16_t)(~blkLen);
    const size_t idatLen  = 2 + 4 * (5 + blkLen) + 4;   // 196890
    const size_t totalBytes = 8 + 25 + (12 + idatLen) + 12;
    uint8_t *png = (uint8_t*)ps_malloc(totalBytes);
    if (!png) { web.send(500, "text/plain", "oom"); return; }

    uint8_t *p = png;
    static const uint8_t sig[8] = { 0x89,'P','N','G',0x0D,0x0A,0x1A,0x0A };
    memcpy(p, sig, 8); p += 8;

    // IHDR chunk
    putBE32(p, 13); p += 4;
    uint8_t *ihdrType = p;
    memcpy(p, "IHDR", 4); p += 4;
    putBE32(p, (uint32_t)w); p += 4;
    putBE32(p, (uint32_t)h); p += 4;
    *p++ = 8; *p++ = 2; *p++ = 0; *p++ = 0; *p++ = 0;
    putBE32(p, pngCrc32(ihdrType, 17)); p += 4;

    // IDAT chunk (uncompressed DEFLATE stored blocks -> zero CPU/RAM overhead)
    putBE32(p, (uint32_t)idatLen); p += 4;
    uint8_t *idatType = p;
    memcpy(p, "IDAT", 4); p += 4;
    *p++ = 0x78; *p++ = 0x01;
    uint32_t s1 = 1, s2 = 0;
    for (int blk = 0; blk < 4; blk++) {
      *p++ = (blk == 3) ? 0x01 : 0x00;
      *p++ = (uint8_t)(blkLen & 0xFF);        *p++ = (uint8_t)((blkLen >> 8) & 0xFF);
      *p++ = (uint8_t)(nlen & 0xFF);          *p++ = (uint8_t)((nlen >> 8) & 0xFF);
      for (int r = 0; r < (int)blkRows; r++) {
        int outY = blk * (int)blkRows + r;
        int srcY = outY / scale;
        int subY = outY % scale;
        const uint16_t *srcRow = fb + srcY * PANEL_W;
        *p++ = 0x00;
        s2 += s1;
        for (int sx = 0; sx < PANEL_W; sx++) {
          uint16_t c = srcRow[sx];
          for (int subX = 0; subX < scale; subX++) {
            uint8_t pr, pg, pb;
            frameDotColor(c, led, subX, subY, pr, pg, pb);
            *p++ = pr; *p++ = pg; *p++ = pb;
            s1 += pr; s2 += s1;
            s1 += pg; s2 += s1;
            s1 += pb; s2 += s1;
          }
        }
        s1 %= 65521UL;
        s2 %= 65521UL;
      }
    }
    putBE32(p, (s2 << 16) | s1); p += 4;
    putBE32(p, pngCrc32(idatType, 4 + idatLen)); p += 4;

    static const uint8_t iend[12] = { 0,0,0,0,'I','E','N','D',0xAE,0x42,0x60,0x82 };
    memcpy(p, iend, 12);

    web.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    web.setContentLength(totalBytes);
    web.send(200, "image/png", "");
    WiFiClient cl = web.client();
    size_t sent = 0;
    while (sent < totalBytes && cl.connected()) {
      size_t n = min((size_t)4096, totalBytes - sent);
      size_t wlen = cl.write(png + sent, n);
      if (wlen == 0) break;
      sent += wlen;
    }
    free(png);
  });
  web.on("/api/msg", HTTP_POST, []() {
    ctlSendMsg(web.arg("t"), false);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/brightness", HTTP_POST, []() {
    ctlSetBrightness(web.arg("v").toInt());
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/play", HTTP_POST, []() {
    ctlPlayGif(web.arg("g"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/del", HTTP_POST, []() {
    ctlDelGif(web.arg("g"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/interval", HTTP_POST, []() {
    ctlSetInterval(web.arg("m").toInt());
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/celebrate", HTTP_POST, []() {
    ctlCelebrate();
    web.send(200, "text/plain", "ok");
  });
  /* ---- special days: list / add-update / delete ---- */
  web.on("/api/events", HTTP_GET, []() {
    web.send(200, "application/json", ctlListEventsJson());
  });
  web.on("/api/events", HTTP_POST, []() {
    bool ok = ctlAddEvent(web.arg("d"), web.arg("t"), web.arg("m"));
    web.send(ok ? 200 : 400, "text/plain", ok ? "ok" : "bad date or list full");
  });
  web.on("/api/eventdel", HTTP_POST, []() {
    ctlDelEvent(web.arg("d"));
    web.send(200, "text/plain", "ok");
  });
  /* ---- Home Assistant Calendar API ---- */
  web.on("/api/calendar", HTTP_POST, []() {
    String payload = web.arg("plain");
    if (!payload.length()) payload = web.arg("json"); // fallback
    if (payload.length()) {
       setCalendarFromJson(payload);
       web.send(200, "text/plain", "ok");
    } else {
       web.send(400, "text/plain", "no payload");
    }
  });
  /* ---- Home Assistant / MQTT config; mqttTask reconnects (core 0) ---- */
  web.on("/api/mqtt", HTTP_POST, []() {
    ctlSetMqtt(web.arg("en") == "1", web.arg("h"), web.arg("p").toInt(),
               web.arg("u"), web.arg("w"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/timefmt", HTTP_POST, []() {
    ctlSetTimeFmt(web.arg("v") == "1");
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/rotation", HTTP_POST, []() {
    ctlSetRotation(web.arg("v").toInt());
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/lang", HTTP_POST, []() {
    ctlSetLang(web.arg("v").toInt());
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/stop", HTTP_POST, []() {
    ctlStop();
    web.send(200, "text/plain", "ok");
  });
  /* ---- Home Assistant / extended control APIs ---- */
  web.on("/api/power", HTTP_POST, []() {
    String v = web.arg("v");
    bool on = (v == "1" || v.equalsIgnoreCase("ON") || v.equalsIgnoreCase("true"));
    ctlSetPower(on);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/brightness_temp", HTTP_POST, []() {
    ctlSetBrightness(web.arg("v").toInt(), false);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/notify", HTTP_POST, []() {
    String payload = web.arg("plain");
    if (!payload.length()) payload = web.arg("json");
    if (payload.length()) { haHandleNotifyJson(payload); web.send(200, "text/plain", "ok"); }
    else web.send(400, "text/plain", "no payload");
  });
  web.on("/api/widget", HTTP_POST, []() {
    String payload = web.arg("plain");
    if (!payload.length()) payload = web.arg("json");
    if (payload.length()) { haHandleWidgetJson(payload); web.send(200, "text/plain", "ok"); }
    else web.send(400, "text/plain", "no payload");
  });
  web.on("/api/indicator", HTTP_POST, []() {
    String payload = web.arg("plain");
    if (!payload.length()) payload = web.arg("json");
    if (payload.length()) { haSetIndicatorJson(payload, -1); web.send(200, "text/plain", "ok"); }
    else web.send(400, "text/plain", "no payload");
  });
  web.on("/api/sensors", HTTP_POST, []() {
    String payload = web.arg("plain");
    if (!payload.length()) payload = web.arg("json");
    if (payload.length()) { haSetSensorsJson(payload); web.send(200, "text/plain", "ok"); }
    else web.send(400, "text/plain", "no payload");
  });
  web.on("/api/page", HTTP_POST, []() {
    String payload = web.arg("plain");
    if (!payload.length()) payload = web.arg("json");
    if (payload.length()) { haHandlePageJson(payload); web.send(200, "text/plain", "ok"); }
    else web.send(400, "text/plain", "no payload");
  });
  web.on("/api/timer", HTTP_POST, []() {
    String payload = web.arg("plain");
    if (!payload.length()) payload = web.arg("json");
    if (payload.length()) { haHandleTimerJson(payload); web.send(200, "text/plain", "ok"); }
    else web.send(400, "text/plain", "no payload");
  });
  web.on("/api/theme", HTTP_POST, []() {
    ctlApplyThemePreset(web.arg("v"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/scene", HTTP_POST, []() {
    triggerSceneEventByName(web.arg("v"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/countdown", HTTP_POST, []() {
    if (web.hasArg("mode")) {
      String m = web.arg("mode"); m.trim(); m.toLowerCase();
      if (m == "off" || m == "xmas" || m == "newyear" || m == "custom" || m == "auto")
        cfgCdMode = m;
    }
    if (web.hasArg("date"))  cfgCdDate  = web.arg("date");
    if (web.hasArg("label")) {
      String lbl = web.arg("label"); lbl.trim();
      if (lbl.length() > 16) lbl = lbl.substring(0, 16);
      cfgCdLabel = lbl;
    }
    markConfigDirty();
    mqttStateDirty = true;
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/reboot", HTTP_POST, []() {
    web.send(200, "text/plain", "rebooting");
    delay(300);
    ESP.restart();
  });
  web.on("/api/ota/github", HTTP_POST, []() {
    String url = web.arg("url");
    if (!url.startsWith("https://github.com/fscorrupt/DigiFrame-HA/releases/download/") ||
        !url.endsWith(".bin") || url.indexOf("fullflash") >= 0) {
      web.send(400, "text/plain", "Invalid release asset URL");
      return;
    }
    postAction(CMD_OTA_URL, url);
    web.send(200, "text/plain", "OTA started");
  });
  web.on("/api/raw", HTTP_POST, []() {
    if (rawUploadOffset == GIF_CANVAS_BYTES) {
      rawUploadOffset = 0;
      web.send(200, "text/plain", "ok");
      return;
    }
    String raw = web.arg("plain");
    if (raw.length() == GIF_CANVAS_BYTES) {
      uint32_t dur = web.hasArg("duration") ? (uint32_t)web.arg("duration").toInt() : 60;
      String cap   = web.arg("caption");
      bool wake    = (web.arg("wake") == "1" || web.arg("wake") == "true");
      ctlSetRawImage((const uint8_t*)raw.c_str(), raw.length(), dur, cap, wake);
      web.send(200, "text/plain", "ok");
    } else {
      web.send(400, "text/plain", "expected 8192 bytes RGB565");
    }
  }, handleRawUpload);
  web.on("/api/image", HTTP_POST, []() {
    String payload = web.arg("plain");
    if (!payload.length()) { web.send(400, "text/plain", "no payload"); return; }
    JsonDocument doc;
    if (deserializeJson(doc, payload) != DeserializationError::Ok) {
      web.send(400, "text/plain", "bad json"); return;
    }
    String b64 = doc["rgb565_b64"].is<const char*>() ? doc["rgb565_b64"].as<String>() : String("");
    if (!b64.length()) { web.send(400, "text/plain", "missing rgb565_b64"); return; }
    size_t bufSize = GIF_CANVAS_BYTES + 64;
    uint8_t *tmp = (uint8_t*)ps_malloc(bufSize);
    if (!tmp) tmp = (uint8_t*)malloc(bufSize);
    if (!tmp) { web.send(500, "text/plain", "oom"); return; }
    size_t olen = 0;
    int rc = mbedtls_base64_decode(tmp, bufSize, &olen, (const unsigned char*)b64.c_str(), b64.length());
    if (rc != 0 || olen != GIF_CANVAS_BYTES) {
      free(tmp);
      web.send(400, "text/plain", "bad rgb565 base64 length");
      return;
    }
    uint32_t dur = doc["duration"].is<int>() ? (uint32_t)doc["duration"].as<int>() : 60;
    String cap   = doc["caption"].is<const char*>() ? doc["caption"].as<String>() : String("");
    bool wake    = doc["wake"] | false;
    ctlSetRawImage(tmp, olen, dur, cap, wake);
    free(tmp);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/upload", HTTP_POST,
         []() { web.send(200, "text/plain", "ok"); }, handleUpload);

  /* ---- OTA: upload DigiFrame.ino.bin, flash, reboot ---- */
  web.on("/api/ota", HTTP_POST, []() {
    bool ok = (otaError.length() == 0) && Update.isFinished();
    if (!ok && otaError.length() == 0) otaError = "no file received";
    web.sendHeader("Connection", "close");
    web.send(ok ? 200 : 500, "text/plain",
             ok ? "OK - flashed, rebooting..." : ("FAILED: " + otaError));
    if (ok) { delay(500); ESP.restart(); }
  }, handleOtaUpload);

  /* ---- config: current values (token masked) to prefill the form ---- */
  web.on("/api/config", HTTP_GET, []() {
    String cfg = ctlStatusJson();
    // Inject extra config into the JSON
    cfg.replace("}", ",\"cord\":" + String(colorOrder) + 
                     ",\"cdepth\":" + String(panelColorDepth) + 
                     ",\"ns\":" + String(cfgNightStart) + 
                     ",\"ne\":" + String(cfgNightEnd) + 
                     ",\"nd\":" + String(cfgNightDays) + 
                     ",\"ns2\":" + String(cfgNightStart2) + 
                     ",\"ne2\":" + String(cfgNightEnd2) + 
                     ",\"nd2\":" + String(cfgNightDays2) + 
                     ",\"no\":" + String(cfgNightOverride) + 
                     ",\"cH\":\"" + theme.hourHex + "\"" +
                     ",\"cM\":\"" + theme.minHex + "\"" +
                     ",\"cC\":\"" + theme.colonHex + "\"" +
                     ",\"cS\":\"" + theme.secHex + "\"" +
                     ",\"cD\":\"" + theme.dateHex + "\"" +
                     ",\"cT\":\"" + theme.tempHex + "\"" +
                     ",\"cCtm\":\"" + theme.calTimeHex + "\"" +
                     ",\"cdMode\":\"" + cfgCdMode + "\"" +
                     ",\"cdDate\":\"" + cfgCdDate + "\"" +
                     ",\"cdLabel\":\"" + cfgCdLabel + "\"" +
                     "}");
    web.send(200, "application/json", cfg);
  });
  web.on("/api/config/backup", HTTP_GET, []() {
    if (configDirty || !LittleFS.exists("/config.json")) saveConfig();
    File f = LittleFS.open("/config.json", "r");
    if (!f) { web.send(404, "text/plain", "no config"); return; }
    web.sendHeader("Content-Disposition", "attachment; filename=\"digiframe-config.json\"");
    web.streamFile(f, "application/json");
    f.close();
  });
  web.on("/api/config/restore", HTTP_POST, []() {
    String payload = web.arg("plain");
    if (!payload.length()) { web.send(400, "text/plain", "no payload"); return; }
    JsonDocument doc;
    if (deserializeJson(doc, payload) != DeserializationError::Ok || !doc.is<JsonObject>()) {
      web.send(400, "text/plain", "invalid config json"); return;
    }
    File f = LittleFS.open("/config.json", "w");
    if (!f) { web.send(500, "text/plain", "write failed"); return; }
    f.print(payload);
    f.close();
    loadConfig();
    web.sendHeader("Connection", "close");
    web.send(200, "text/plain", "Config restored - rebooting...");
    delay(400);
    ESP.restart();
  });
  /* ---- save WiFi creds; wifi_manager picks up wifiRetryNow in loop() ---- */
  web.on("/api/wifi", HTTP_POST, []() {
    if (!ctlSetWifi(web.arg("s"), web.arg("p"))) { web.send(400, "text/plain", "SSID required"); return; }
    web.send(200, "text/plain", "ok — connecting to " + cfgWifiSsid);
  });
  /* ---- save weather location; weatherTask refetches right away ---- */
  web.on("/api/loc", HTTP_POST, []() {
    if (!ctlSetLoc(web.arg("la"), web.arg("lo"))) { web.send(400, "text/plain", "bad lat/lon"); return; }
    web.send(200, "text/plain", "ok");
  });
  /* ---- save timezone (POSIX string or legacy seconds); re-applies immediately ---- */
  web.on("/api/tz", HTTP_POST, []() {
    if (web.hasArg("tz")) ctlSetTimezone(web.arg("tz"));
    else if (web.hasArg("s")) ctlSetTz(web.arg("s").toInt());
    web.send(200, "text/plain", "ok");
  });
  /* ---- save all config (global save button) ---- */
  web.on("/api/saveall", HTTP_POST, []() {
    if (web.hasArg("lang")) ctlSetLang(web.arg("lang").toInt());
    if (web.hasArg("rot")) ctlSetRotation(web.arg("rot").toInt());
    if (web.hasArg("tfm")) ctlSetTimeFmt(web.arg("tfm").toInt());
    if (web.hasArg("iv")) ctlSetInterval(web.arg("iv").toInt());
    if (web.hasArg("ws")) ctlSetWifi(web.arg("ws"), web.arg("wp"));
    if (web.hasArg("la")) ctlSetLoc(web.arg("la"), web.arg("lo"));
    if (web.hasArg("tz")) ctlSetTimezone(web.arg("tz"));
    if (web.hasArg("mqh")) ctlSetMqtt(web.arg("mqe")=="1", web.arg("mqh"), web.arg("mqp").toInt(), web.arg("mqu"), web.arg("mqw"));
    bool doReboot = false;
    if (web.hasArg("cord")) {
       int newCord = constrain(web.arg("cord").toInt(), 0, 5);
       if (colorOrder != newCord) {
           colorOrder = newCord;
           doReboot = true;
       }
    }
    if (web.hasArg("cdepth")) {
       int newDepth = constrain(web.arg("cdepth").toInt(), 3, 8);
       if (panelColorDepth != newDepth) {
           panelColorDepth = newDepth;
           doReboot = true;
       }
    }
    if (web.hasArg("ns")) cfgNightStart = web.arg("ns").toInt();
    if (web.hasArg("ne")) cfgNightEnd = web.arg("ne").toInt();
    if (web.hasArg("nd")) cfgNightDays = web.arg("nd").toInt();
    if (web.hasArg("ns2")) cfgNightStart2 = web.arg("ns2").toInt();
    if (web.hasArg("ne2")) cfgNightEnd2 = web.arg("ne2").toInt();
    if (web.hasArg("nd2")) cfgNightDays2 = web.arg("nd2").toInt();
    if (web.hasArg("no")) cfgNightOverride = web.arg("no").toInt();
    
    if (web.hasArg("cH")) theme.hourHex = web.arg("cH");
    if (web.hasArg("cM")) theme.minHex = web.arg("cM");
    if (web.hasArg("cC")) theme.colonHex = web.arg("cC");
    if (web.hasArg("cS")) theme.secHex = web.arg("cS");
    if (web.hasArg("cD")) theme.dateHex = web.arg("cD");
    if (web.hasArg("cT")) theme.tempHex = web.arg("cT");
    if (web.hasArg("cCtm")) theme.calTimeHex = web.arg("cCtm");
    applyThemeColors();
    
    saveConfig();
    
    web.send(200, "text/plain", "ok");
    if (doReboot) { delay(500); ESP.restart(); }
  });
  /* ---- captive portal: any unknown URL (incl. OS connectivity probes
     like /generate_204, /hotspot-detect.html) redirects to the page ---- */
  web.onNotFound([]() {
    if (portalActive) {
      web.sendHeader("Location", "http://192.168.4.1/", true);
      web.send(302, "text/plain", "");
    } else {
      web.send(404, "text/plain", "not found");
    }
  });
  
  web.serveStatic("/gifs/", LittleFS, "/");
  
  web.begin();
}
