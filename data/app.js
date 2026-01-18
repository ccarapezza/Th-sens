const tempEl = document.getElementById('temp');
const humEl = document.getElementById('hum');
const vpdEl = document.getElementById('vpd');
const vpdStageEl = document.getElementById('vpdStage');
const vpdRelationEl = document.getElementById('vpdRelation');
const vpdBadgeEl = document.getElementById('vpdBadge');
const stageSelect = document.getElementById('stageSelect');
const targetRangeEl = document.getElementById('targetRange');
const targetStageLabelEl = document.getElementById('targetStageLabel');
const statusEl = document.getElementById('status');
const lastUpdatedEl = document.getElementById('lastUpdated');
const saveStatusEl = document.getElementById('saveStatus');
const recommendationEl = document.getElementById('recommendation');

async function fetchStatus() {
  try {
    const res = await fetch('/status');
    if (!res.ok) throw new Error('HTTP ' + res.status);
    const data = await res.json();

    const tempValid = data.temperature !== null;
    const humValid = data.humidity !== null;

    tempEl.textContent = tempValid ? `${data.temperature.toFixed(2)} °C` : '--.- °C';
    humEl.textContent = humValid ? `${data.humidity.toFixed(2)} %` : '--.- %';

    const vpdValid = data.vpdValid === true && typeof data.vpd === 'number';
    vpdEl.textContent = vpdValid ? `${data.vpd.toFixed(2)}` : '--.--';

    const stageValid = data.vpdStageValid === true && typeof data.vpdStage === 'string';
    vpdStageEl.textContent = stageValid ? `Etapa medida: ${data.vpdStage}` : 'Etapa medida: --';

    if (typeof data.vpdRelation === 'string') {
      const rel = data.vpdRelation;
      let relTxt = 'Estado: --';
      let badgeClass = 'neutral';
      let badgeTxt = '--';
      let recTxt = 'Sin datos suficientes para recomendar.';
      if (rel === 'below') relTxt = 'Estado: Por debajo del rango';
      else if (rel === 'within') relTxt = 'Estado: Dentro del rango';
      else if (rel === 'above') relTxt = 'Estado: Por encima del rango';
      if (rel === 'within') { badgeClass = 'success'; badgeTxt = '✅ Dentro del rango'; }
      else if (rel === 'below') { badgeClass = 'warn'; badgeTxt = '⬇️ Bajo'; }
      else if (rel === 'above') { badgeClass = 'danger'; badgeTxt = '⬆️ Alto'; }
      vpdRelationEl.textContent = relTxt;
      if (vpdBadgeEl) {
        vpdBadgeEl.className = `badge ${badgeClass}`;
        vpdBadgeEl.textContent = badgeTxt;
      }
      if (recommendationEl) {
        if (rel === 'below') recTxt = 'Aumenta la temperatura o reduce la humedad para subir el VPD.';
        else if (rel === 'above') recTxt = 'Reduce la temperatura o aumenta la humedad para bajar el VPD.';
        else if (rel === 'within') recTxt = 'VPD dentro del rango: mantener condiciones actuales.';
        recommendationEl.textContent = recTxt;
      }
    }

    if (data.targetRangeValid === true && typeof data.targetMin === 'number' && typeof data.targetMax === 'number') {
      targetRangeEl.textContent = `Rango recomendado: ${data.targetMin.toFixed(2)} - ${data.targetMax.toFixed(2)} kPa`;
    } else {
      targetRangeEl.textContent = 'Rango recomendado: --';
    }

    if (typeof data.targetStageKey === 'string') {
      stageSelect.value = data.targetStageKey;
    }
    if (typeof data.targetStageLabel === 'string') {
      targetStageLabelEl.textContent = `Etapa seleccionada: ${data.targetStageLabel}`;
    }

    const now = new Date();
    const stamp = now.toLocaleString();
    statusEl.textContent = 'Actualizado';
    lastUpdatedEl.textContent = `Ultima actualizacion: ${stamp}`;
    statusEl.classList.remove('error');
  } catch (err) {
    statusEl.textContent = `Error: ${err.message}`;
    statusEl.classList.add('error');
    if (recommendationEl) recommendationEl.textContent = 'Error al obtener datos.';
  }
}

stageSelect.addEventListener('change', async () => {
  const stage = stageSelect.value;
  saveStatusEl.textContent = 'Guardando...';
  try {
    const res = await fetch('/config', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: `stage=${encodeURIComponent(stage)}`
    });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    saveStatusEl.textContent = 'Guardado';
    fetchStatus();
  } catch (err) {
    saveStatusEl.textContent = `Error al guardar: ${err.message}`;
  }
});

fetchStatus();
setInterval(fetchStatus, 4000);
