/* Ring schedule math. Keep in sync with include/ring_math.h. */
(function (root, factory) {
  const api = factory();
  if (typeof module === "object" && module.exports) module.exports = api;
  root.Wake = api;
})(typeof globalThis !== "undefined" ? globalThis : this, function () {
  const timezones = [
    { id: "Europe/Paris", label: "Paris" },
    { id: "Europe/Brussels", label: "Bruxelles" },
    { id: "Europe/Zurich", label: "Zurich" },
    { id: "Europe/London", label: "Londres" },
    { id: "Europe/Lisbon", label: "Lisbonne" },
    { id: "Europe/Madrid", label: "Madrid" },
    { id: "Europe/Berlin", label: "Berlin" },
    { id: "Europe/Rome", label: "Rome" },
    { id: "Europe/Amsterdam", label: "Amsterdam" },
    { id: "Africa/Algiers", label: "Alger" },
    { id: "America/Martinique", label: "Martinique" },
    { id: "America/Guadeloupe", label: "Guadeloupe" },
    { id: "America/Cayenne", label: "Guyane" },
    { id: "Indian/Reunion", label: "La Réunion" },
    { id: "Indian/Mayotte", label: "Mayotte" },
    { id: "Pacific/Noumea", label: "Nouvelle-Calédonie" },
    { id: "Pacific/Tahiti", label: "Tahiti" },
    { id: "America/Montreal", label: "Montréal" },
    { id: "America/New_York", label: "New York" },
    { id: "America/Los_Angeles", label: "Los Angeles" },
    { id: "UTC", label: "UTC" },
  ];

  function defaultPeriods() {
    return [
      { name: "Nuit", start: "20:00", end: "06:00", color: "#7C3AED", brightness: 10 },
      { name: "Réveil", start: "06:00", end: "07:00", color: "#FF0000", brightness: 100 },
      { name: "Lever", start: "07:00", end: "07:30", color: "#FF8000", brightness: 100 },
      { name: "Debout", start: "07:30", end: "08:00", color: "#00FF00", brightness: 100 },
    ].map(function (period) { return Object.assign({}, period); });
  }

  function parseHHMM(text) {
    const match = /^(\d{2}):(\d{2})$/.exec(text || "");
    if (!match) return -1;
    const hour = Number(match[1]);
    const minute = Number(match[2]);
    if (hour > 23 || minute > 59) return -1;
    return hour * 60 + minute;
  }

  function formatHHMM(minute) {
    if (minute < 0) minute = 0;
    minute %= 1440;
    const hour = Math.floor(minute / 60);
    const min = minute % 60;
    return String(hour).padStart(2, "0") + ":" + String(min).padStart(2, "0");
  }

  function parseColor(text) {
    const match = /^#([0-9a-fA-F]{6})$/.exec(text || "");
    if (!match) return null;
    const value = parseInt(match[1], 16);
    return { r: (value >> 16) & 255, g: (value >> 8) & 255, b: value & 255 };
  }

  function durationMin(startMin, endMin) {
    if (startMin === endMin) return 1440;
    if (endMin > startMin) return endMin - startMin;
    return 1440 - startMin + endMin;
  }

  function containsMin(startMin, endMin, minute) {
    if (minute < 0 || minute >= 1440) return false;
    if (startMin === endMin) return true;
    if (startMin < endMin) return minute >= startMin && minute < endMin;
    return minute >= startMin || minute < endMin;
  }

  function rangesOverlap(startA, endA, startB, endB) {
    if (startA === endA || startB === endB) return true;
    return containsMin(startA, endA, startB) || containsMin(startB, endB, startA);
  }

  function normalizeMs(nowMs) {
    if (nowMs < 0) return 0;
    const day = 86400000;
    if (nowMs >= day) return nowMs % day;
    return nowMs;
  }

  function containsMs(startMin, endMin, nowMs) {
    nowMs = normalizeMs(nowMs);
    if (startMin === endMin) return true;
    const start = startMin * 60000;
    const end = endMin * 60000;
    if (start < end) return nowMs >= start && nowMs < end;
    return nowMs >= start || nowMs < end;
  }

  function elapsedMs(startMin, endMin, nowMs) {
    nowMs = normalizeMs(nowMs);
    const start = startMin * 60000;
    const duration = durationMin(startMin, endMin) * 60000;
    let elapsed;
    if (startMin < endMin) elapsed = nowMs - start;
    else if (startMin === endMin) {
      elapsed = nowMs - start;
      if (elapsed < 0) elapsed += 86400000;
    } else if (nowMs >= start) elapsed = nowMs - start;
    else elapsed = (86400000 - start) + nowMs;
    if (elapsed < 0) elapsed = 0;
    if (elapsed > duration) elapsed = duration;
    return elapsed;
  }

  function levelThousandths(elapsed, duration, count) {
    const out = new Array(count).fill(0);
    if (count <= 0) return out;
    if (duration <= 0) duration = 1;
    if (elapsed < 0) elapsed = 0;
    if (elapsed > duration) elapsed = duration;
    const scaled = Math.floor((elapsed * count * 1000) / duration);
    const full = Math.floor(scaled / 1000);
    const frac = scaled % 1000;
    for (let i = 0; i < count; i++) {
      if (i < full) out[i] = 1000;
      else if (i === full && full < count) out[i] = frac;
      else out[i] = 0;
    }
    return out;
  }

  function brightnessDuty(brightness) {
    if (brightness < 0) brightness = 0;
    if (brightness > 100) brightness = 100;
    return Math.floor((brightness * brightness + 50) / 100);
  }

  function scaleChannel(value, brightness, thousandths) {
    if (value < 0) value = 0;
    if (value > 255) value = 255;
    if (brightness < 0) brightness = 0;
    if (brightness > 100) brightness = 100;
    if (thousandths < 0) thousandths = 0;
    if (thousandths > 1000) thousandths = 1000;
    let n = Math.floor((value * brightness * brightness * thousandths + 5000000) / 10000000);
    if (n === 0 && brightness > 0 && thousandths === 1000 && value > 0) n = 1;
    if (n < 0) n = 0;
    if (n > 255) n = 255;
    return n;
  }

  function physicalIndex(logical, count, rotation, reversed) {
    if (count <= 0) return 0;
    let index = reversed ? (rotation - logical) : (logical + rotation);
    index %= count;
    if (index < 0) index += count;
    return index;
  }

  function hexByte(n) {
    return n.toString(16).padStart(2, "0").toUpperCase();
  }

  function hexColor(r, g, b, brightness, thousandths) {
    return "#" + hexByte(scaleChannel(r, brightness, thousandths)) +
      hexByte(scaleChannel(g, brightness, thousandths)) +
      hexByte(scaleChannel(b, brightness, thousandths));
  }

  function frame(opts) {
    const count = opts.count || 24;
    const nowMs = opts.nowMs;
    const colors = new Array(count).fill("#000000");
    const lit = new Array(count).fill(0);
    let period = null;
    const periods = opts.periods || [];
    for (let i = 0; i < periods.length; i++) {
      if (containsMs(periods[i].startMin, periods[i].endMin, nowMs)) {
        period = periods[i];
        break;
      }
    }
    let progress = 0;
    if (period) {
      const duration = durationMin(period.startMin, period.endMin) * 60000;
      const elapsed = elapsedMs(period.startMin, period.endMin, nowMs);
      progress = duration ? elapsed / duration : 0;
      const logical = levelThousandths(elapsed, duration, count);
      for (let i = 0; i < count; i++) {
        if (logical[i] <= 0) continue;
        const phys = physicalIndex(i, count, opts.rotation || 0, !!opts.reversed);
        lit[phys] = logical[i];
        colors[phys] = hexColor(period.r, period.g, period.b, period.brightness, logical[i]);
      }
    }
    return { period: period, progress: progress, lit: lit, colors: colors };
  }

  function overlapMessage(periods) {
    for (let i = 0; i < periods.length; i++) {
      for (let j = i + 1; j < periods.length; j++) {
        if (rangesOverlap(periods[i].startMin, periods[i].endMin, periods[j].startMin, periods[j].endMin)) {
          const a = periods[i].name || "Sans nom";
          const b = periods[j].name || "Sans nom";
          return "« " + a + " » chevauche « " + b + " ».";
        }
      }
    }
    return "";
  }

  function scheduleError(periods) {
    if (periods.length > 12) return "12 plages maximum.";
    for (let i = 0; i < periods.length; i++) {
      if (periods[i].startMin < 0 || periods[i].endMin < 0) return "Une heure est invalide.";
      if (periods[i].brightness < 0 || periods[i].brightness > 100) return "L'intensité doit être entre 0 et 100.";
    }
    return overlapMessage(periods);
  }

  function segments(startMin, endMin) {
    if (startMin === endMin) return [[0, 1440]];
    if (startMin < endMin) return [[startMin, endMin]];
    const out = [[startMin, 1440]];
    if (endMin > 0) out.push([0, endMin]);
    return out;
  }

  function formatClock(nowMs) {
    nowMs = normalizeMs(nowMs);
    const totalMin = Math.floor(nowMs / 60000);
    const hour = Math.floor(totalMin / 60);
    const minute = totalMin % 60;
    return String(hour).padStart(2, "0") + ":" + String(minute).padStart(2, "0");
  }

  function remainingMinutes(startMin, endMin, nowMs) {
    const duration = durationMin(startMin, endMin) * 60000;
    const left = duration - elapsedMs(startMin, endMin, nowMs);
    return Math.max(0, Math.round(left / 60000));
  }

  function nextPeriod(periods, nowMs) {
    const nowMin = Math.floor(normalizeMs(nowMs) / 60000);
    let best = null;
    let bestWait = 1e9;
    for (let i = 0; i < periods.length; i++) {
      const period = periods[i];
      if (containsMin(period.startMin, period.endMin, nowMin)) continue;
      const wait = (period.startMin - nowMin + 1440) % 1440;
      if (wait === 0 || wait >= bestWait) continue;
      bestWait = wait;
      best = period;
    }
    return best;
  }

  function at(hour, minute, second, ms) {
    return ((hour * 60 + minute) * 60 + (second || 0)) * 1000 + (ms || 0);
  }

  return {
    timezones: timezones,
    defaultPeriods: defaultPeriods,
    parseHHMM: parseHHMM,
    formatHHMM: formatHHMM,
    parseColor: parseColor,
    durationMin: durationMin,
    containsMin: containsMin,
    rangesOverlap: rangesOverlap,
    normalizeMs: normalizeMs,
    containsMs: containsMs,
    elapsedMs: elapsedMs,
    levelThousandths: levelThousandths,
    brightnessDuty: brightnessDuty,
    scaleChannel: scaleChannel,
    physicalIndex: physicalIndex,
    hexColor: hexColor,
    frame: frame,
    overlapMessage: overlapMessage,
    scheduleError: scheduleError,
    segments: segments,
    formatClock: formatClock,
    remainingMinutes: remainingMinutes,
    nextPeriod: nextPeriod,
    at: at,
  };
});
