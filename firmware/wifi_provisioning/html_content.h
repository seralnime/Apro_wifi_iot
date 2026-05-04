/*
 * html_content.h
 * Contenido HTML/CSS/JS embebido para el portal cautivo de configuración WiFi.
 * Autor: Sergio
 * Fecha: 2026-05-04
 */

#ifndef HTML_CONTENT_H
#define HTML_CONTENT_H

// ============================================================
// Página principal del portal cautivo
// ============================================================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>ESP32 WiFi Setup</title>
  <style>
    *{box-sizing:border-box;margin:0;padding:0}
    body{font-family:'Segoe UI',sans-serif;background:linear-gradient(135deg,#0f0c29,#302b63,#24243e);
      min-height:100vh;display:flex;align-items:center;justify-content:center;color:#e0e0e0}
    .card{background:rgba(255,255,255,0.07);backdrop-filter:blur(12px);border:1px solid rgba(255,255,255,0.15);
      border-radius:16px;padding:32px;width:90%;max-width:420px;box-shadow:0 8px 32px rgba(0,0,0,0.4)}
    h1{text-align:center;font-size:1.5em;margin-bottom:4px;color:#a78bfa}
    .sub{text-align:center;font-size:0.85em;color:#9ca3af;margin-bottom:24px}
    label{display:block;font-size:0.85em;margin-bottom:4px;color:#c4b5fd}
    input[type=text],input[type=password]{width:100%;padding:10px 12px;border:1px solid rgba(255,255,255,0.2);
      border-radius:8px;background:rgba(255,255,255,0.05);color:#fff;font-size:0.95em;margin-bottom:16px;outline:none}
    input:focus{border-color:#a78bfa;box-shadow:0 0 0 3px rgba(167,139,250,0.3)}
    .btn{width:100%;padding:12px;border:none;border-radius:8px;font-size:1em;cursor:pointer;
      font-weight:600;transition:all 0.3s}
    .btn-primary{background:linear-gradient(135deg,#7c3aed,#a78bfa);color:#fff;margin-bottom:10px}
    .btn-primary:hover{transform:translateY(-1px);box-shadow:0 4px 15px rgba(124,58,237,0.4)}
    .btn-scan{background:rgba(255,255,255,0.1);color:#c4b5fd;margin-bottom:20px}
    .btn-scan:hover{background:rgba(255,255,255,0.15)}
    .btn-danger{background:rgba(239,68,68,0.2);color:#fca5a5;margin-top:12px}
    .btn-danger:hover{background:rgba(239,68,68,0.3)}
    #networks{max-height:200px;overflow-y:auto;margin-bottom:16px;border-radius:8px}
    .net{padding:10px 12px;cursor:pointer;border-bottom:1px solid rgba(255,255,255,0.05);
      display:flex;justify-content:space-between;transition:background 0.2s}
    .net:hover{background:rgba(167,139,250,0.15)}
    .net-name{font-weight:500}.net-rssi{font-size:0.8em;color:#9ca3af}
    #msg{text-align:center;padding:8px;border-radius:8px;margin-top:12px;font-size:0.9em;display:none}
    .ok{background:rgba(34,197,94,0.2);color:#86efac;display:block}
    .err{background:rgba(239,68,68,0.2);color:#fca5a5;display:block}
    .loading{color:#a78bfa;display:block}
    .status-bar{display:flex;justify-content:space-between;font-size:0.75em;color:#6b7280;
      margin-top:16px;padding-top:12px;border-top:1px solid rgba(255,255,255,0.08)}
    .toggle-pass{font-size:0.8em;color:#a78bfa;cursor:pointer;float:right;margin-top:-36px;margin-right:8px}
  </style>
</head>
<body>
  <div class="card">
    <h1>&#128225; ESP32 WiFi Setup</h1>
    <p class="sub">Configure la conexi&oacute;n WiFi del dispositivo</p>
    <button class="btn btn-scan" onclick="scanNetworks()">&#128269; Escanear Redes</button>
    <div id="networks"></div>
    <form id="wifiForm" onsubmit="return connectWiFi(event)">
      <label for="ssid">Nombre de Red (SSID)</label>
      <input type="text" id="ssid" name="ssid" placeholder="Ingrese el SSID" required>
      <label for="password">Contrase&ntilde;a</label>
      <input type="password" id="password" name="password" placeholder="Ingrese la contrase&ntilde;a">
      <span class="toggle-pass" onclick="togglePass()">&#128065; Mostrar</span>
      <br>
      <button type="submit" class="btn btn-primary">&#128279; Conectar</button>
    </form>
    <button class="btn btn-danger" onclick="resetDevice()">&#9888;&#65039; Restablecer Configuraci&oacute;n</button>
    <div id="msg"></div>
    <div class="status-bar">
      <span id="deviceInfo">Cargando...</span>
      <span id="connStatus">Desconectado</span>
    </div>
  </div>
<script>
function showMsg(text,type){var m=document.getElementById('msg');m.textContent=text;m.className=type;}
function togglePass(){var p=document.getElementById('password');p.type=p.type==='password'?'text':'password';}

function scanNetworks(){
  showMsg('Escaneando redes...','loading');
  fetch('/scan').then(r=>r.json()).then(data=>{
    var h='';
    if(data.networks&&data.networks.length>0){
      data.networks.forEach(n=>{
        h+='<div class="net" onclick="document.getElementById(\'ssid\').value=\''+n.ssid+'\'">';
        h+='<span class="net-name">'+(n.secure?'&#128274; ':'')+n.ssid+'</span>';
        h+='<span class="net-rssi">'+n.rssi+' dBm</span></div>';
      });
      showMsg('Se encontraron '+data.networks.length+' redes','ok');
    } else {
      h='<p style="text-align:center;padding:12px;color:#9ca3af">No se encontraron redes</p>';
      showMsg('No se encontraron redes','err');
    }
    document.getElementById('networks').innerHTML=h;
  }).catch(e=>{showMsg('Error al escanear: '+e,'err');});
}

function connectWiFi(e){
  e.preventDefault();
  var ssid=document.getElementById('ssid').value;
  var pass=document.getElementById('password').value;
  if(!ssid){showMsg('Ingrese un SSID','err');return false;}
  showMsg('Conectando a '+ssid+'...','loading');
  fetch('/connect',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body:'ssid='+encodeURIComponent(ssid)+'&password='+encodeURIComponent(pass)
  }).then(r=>r.json()).then(data=>{
    if(data.success){
      showMsg('Conectado exitosamente a '+ssid+'. IP: '+data.ip,'ok');
    } else {
      showMsg('Error: '+(data.message||'No se pudo conectar'),'err');
    }
  }).catch(e=>{showMsg('Error de conexi\u00f3n: '+e,'err');});
  return false;
}

function resetDevice(){
  if(!confirm('\u00bfSeguro que desea restablecer la configuraci\u00f3n WiFi?'))return;
  showMsg('Restableciendo...','loading');
  fetch('/reset',{method:'POST'}).then(r=>r.json()).then(data=>{
    showMsg(data.message||'Dispositivo reiniciando...','ok');
  }).catch(e=>{showMsg('Error: '+e,'err');});
}

function loadInfo(){
  fetch('/info').then(r=>r.json()).then(d=>{
    document.getElementById('deviceInfo').textContent='MAC: '+d.mac;
  }).catch(()=>{});
  fetch('/status').then(r=>r.json()).then(d=>{
    document.getElementById('connStatus').textContent=d.connected?'Conectado: '+d.ip:'Modo AP';
  }).catch(()=>{});
}
window.onload=function(){loadInfo();};
</script>
</body>
</html>
)rawliteral";

#endif // HTML_CONTENT_H
