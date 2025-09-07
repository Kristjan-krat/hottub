<section>
  <h3>Wi-Fi</h3>
  <label>SSID</label>
  <select id="ssid"></select>
  <label>Password</label>
  <input id="pass" type="password" placeholder="Wi-Fi password">
  <button id="save">Save & Connect</button>
  <div id="msg"></div>
</section>

<script>
async function loadCurrent(){
  try {
    const r = await fetch('/api/wifi'); const j = await r.json();
    if (j.ssid) {
      const sel = document.getElementById('ssid');
      const o = document.createElement('option'); o.value=o.textContent=j.ssid; sel.appendChild(o);
    }
  } catch(e){}
}
async function scan(){
  try {
    const r = await fetch('/api/scan'); const arr = await r.json();
    const sel = document.getElementById('ssid');
    arr.sort((a,b)=>b.rssi-a.rssi).forEach(x=>{
      const o=document.createElement('option'); o.value=o.textContent=x.ssid; sel.appendChild(o);
    });
  } catch(e){}
}
async function save(){
  const ssid = document.getElementById('ssid').value;
  const pass = document.getElementById('pass').value;
  const body = new URLSearchParams({ssid, pass}).toString();
  const r = await fetch('/api/wifi', {
    method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body
  });
  document.getElementById('msg').textContent =
    r.ok ? 'Saving… device will reconnect/reboot.' : 'Save failed';
}
document.getElementById('save').onclick = save;
loadCurrent(); scan();
</script>
