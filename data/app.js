
(function(){
  function $(q){ return document.querySelector(q); }
  function on(el,ev,fn){ if(el) el.addEventListener(ev,fn); }
  function fmt(t){ return (!isFinite(t) ? "No probe" : (t.toFixed(1) + "°C")); }

  function init(){
    // ---- Tabs ----
    const navHome = $("#tab-home");
    const navSettings = $("#tab-settings");
    const secHome = $("#home");
    const secSettings = $("#settings");
    function showTab(which){
      if(!secHome||!secSettings||!navHome||!navSettings) return;
      const goHome = (which === "home");
      secHome.style.display = goHome ? "" : "none";
      secSettings.style.display = goHome ? "none" : "";
      navHome.classList.toggle("active", goHome);
      navSettings.classList.toggle("active", !goHome);
    }
    on(navHome,"click",e=>{ e.preventDefault(); showTab("home"); });
    on(navSettings,"click",e=>{ e.preventDefault(); showTab("settings"); });

    async function postJSON(path, body){
      const r = await fetch(path,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});
      if(!r.ok) throw new Error("Request failed");
      try { return await r.json(); } catch { return {}; }
    }

    async function getState(){
      try{
        const r = await fetch("/api/state"); if(!r.ok) return;
        const s = await r.json();
        const verEl = document.getElementById('ver'); if (verEl && s) verEl.textContent = s.fw || verEl.textContent;

        const t_supply = $("#t_supply"), t_tub = $("#t_tub"), spv = $("#sp-value");
        if (t_supply) t_supply.textContent = fmt(s.t_supply);
        if (t_tub) t_tub.textContent = fmt(s.t_tub);
        if (spv && isFinite(s.setpoint_c)) spv.textContent = s.setpoint_c.toFixed(1) + "°C";
        if (typeof setSetpointUI === 'function' && isFinite(s.setpoint_c)) setSetpointUI(s.setpoint_c);

        const fillBtn = $("#btn-fill"); if (fillBtn) fillBtn.classList.toggle("on", !!s.valve_inlet);
        const drainBtn = $("#drain"); if (drainBtn) drainBtn.classList.toggle("on", !!s.valve_drain);

        const modeSel = $("#mode"); if (modeSel && s.mode) modeSel.value = s.mode;
      }catch(e){ console.log("state error", e); }
    }

    document.querySelectorAll(".toggle").forEach(btn=>{
      on(btn,"click", async ()=>{
        const id = btn.dataset.id; const onNow = !btn.classList.contains("on");
        try{ await postJSON("/api/valve",{id, on:onNow}); await getState(); }catch(e){ alert(e.message); }
      });
    });

    on($("#mode"), "change", async e=>{
      try{ await postJSON("/api/mode",{mode:e.target.value}); await getState(); }catch(e2){ alert(e2.message); }
    });

    on($("#drain"), "click", async ()=>{
      if (!confirm("Open DRAIN valve?")) return;
      try{ await postJSON("/api/valve",{id:"valve_drain",on:true}); await getState(); }catch(e){ alert(e.message); }
    });

    // ---- Dial ----
    const dial = document.getElementById('dial');
    let dialVal = 39.0;
    const minC = 10.0, maxC = 45.0;
    function drawDial(value){
      if(!dial) return;
      const ctx = dial.getContext('2d');
      const W = dial.width, H = dial.height, cx=W/2, cy=H/2, r=Math.min(cx,cy)-8;
      ctx.clearRect(0,0,W,H);
      const A0 = Math.PI*1.25; // 225°
      const A1 = Math.PI*1.75; // 315°
      ctx.lineWidth = 12; ctx.lineCap='round';
      // track
      ctx.beginPath(); ctx.strokeStyle = '#bce5f7'; ctx.arc(cx,cy,r,A0,A1,false); ctx.stroke();
      // value
      const frac = (value - minC)/(maxC-minC);
      const a = A0 + frac*(A1-A0);
      ctx.beginPath(); ctx.strokeStyle = '#0796d1'; ctx.arc(cx,cy,r,A0,a,false); ctx.stroke();
      // thumb
      const tx = cx + r*Math.cos(a), ty = cy + r*Math.sin(a);
      ctx.beginPath(); ctx.fillStyle = '#0796d1'; ctx.arc(tx,ty,8,0,Math.PI*2); ctx.fill();
      const valEl = document.getElementById('sp-value'); if (valEl) valEl.textContent = value.toFixed(1) + "°C";
    }
    function setSetpointUI(val){ dialVal = Math.min(maxC, Math.max(minC, val)); drawDial(dialVal); }
    function commitSetpoint(){ postJSON("/api/setpoint",{ setpoint:dialVal }).then(getState).catch(console.log); }
    function angleToValue(x,y){
      const rect = dial.getBoundingClientRect();
      const cx = rect.left + rect.width/2;
      const r = Math.min(rect.width, rect.height)/2 - 8;
      let frac = (x - (cx - r)) / (2*r);
      frac = Math.max(0, Math.min(1, frac));
      return minC + frac*(maxC - minC);
    }
    if (dial){
      drawDial(dialVal);
      const onMove = (x,y)=>{ setSetpointUI(angleToValue(x,y)); };
      dial.addEventListener('pointerdown', e=>{ dial.setPointerCapture(e.pointerId); onMove(e.clientX, e.clientY); });
      dial.addEventListener('pointermove', e=>{ if(e.pressure>0) onMove(e.clientX,e.clientY); });
      dial.addEventListener('pointerup', ()=>{ commitSetpoint(); });
      on($("#sp-up"), "click", ()=>{ setSetpointUI(dialVal + 0.5); commitSetpoint(); });
      on($("#sp-down"), "click", ()=>{ setSetpointUI(dialVal - 0.5); commitSetpoint(); });
    }

    getState();
    setInterval(getState, 2000);
  }

  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", init);
  else init();
})();
