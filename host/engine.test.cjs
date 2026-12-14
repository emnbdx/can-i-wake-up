const fs = require("fs");
const path = require("path");
const Wake = require("../data/engine.js");

let fails = 0;
function check(cond, label) {
  if (!cond) {
    fails++;
    console.error("FAIL", label);
  }
}

function preparedDefaults() {
  return Wake.defaultPeriods().map((period) => {
    const rgb = Wake.parseColor(period.color);
    return Object.assign({}, period, rgb, {
      startMin: Wake.parseHHMM(period.start),
      endMin: Wake.parseHHMM(period.end),
    });
  });
}

const periods = preparedDefaults();
check(Wake.overlapMessage(periods) === "", "default schedule overlaps");
check(Wake.scheduleError(periods) === "", "default schedule error");

const night = Wake.frame({ periods, rotation: 0, reversed: false, nowMs: Wake.at(22, 32), count: 24 });
check(night.period.name === "Nuit", "22:32 is Nuit");
check(night.colors[5] === "#010102", "night led 5 " + night.colors[5]);
check(night.colors[6] === "#000000", "night partial " + night.colors[6]);
check(night.colors[7] === "#000000", "night led 7 off");
check(Wake.formatClock(Wake.at(22, 32)) === "22:32", "clock label");

const wake = Wake.frame({ periods, rotation: 0, reversed: false, nowMs: Wake.at(6, 30), count: 24 });
check(wake.period.name === "Réveil", "06:30 is Réveil");
check(Math.abs(wake.progress - 0.5) < 1e-9, "wake progress");
check(wake.colors[0] === "#FF0000" && wake.colors[11] === "#FF0000" && wake.colors[12] === "#000000", "12 red leds");

const lever = Wake.frame({ periods, rotation: 0, reversed: false, nowMs: Wake.at(7, 15), count: 24 });
check(lever.period.name === "Lever" && Math.abs(lever.progress - 0.5) < 1e-9, "07:15 Lever");

const up = Wake.frame({ periods, rotation: 0, reversed: false, nowMs: Wake.at(7, 45), count: 24 });
check(up.period.name === "Debout" && Math.abs(up.progress - 0.5) < 1e-9, "07:45 Debout");

const day = Wake.frame({ periods, rotation: 0, reversed: false, nowMs: Wake.at(8, 0), count: 24 });
check(day.period === null && day.colors.every((color) => color === "#000000"), "08:00 off");

const boundary = Wake.frame({ periods, rotation: 0, reversed: false, nowMs: Wake.at(6, 0), count: 24 });
check(boundary.period.name === "Réveil" && boundary.progress === 0, "06:00 starts Réveil empty");

check(Wake.durationMin(20 * 60, 6 * 60) === 600, "night duration");
check(Wake.segments(20 * 60, 6 * 60).length === 2, "night ribbon split");
check(Wake.segments(23 * 60, 0).length === 1, "until midnight is one segment");
check(!Wake.containsMs(20 * 60, 6 * 60, Wake.at(6, 0)), "06:00 not in night");
check(Wake.physicalIndex(1, 24, 0, true) === 23, "reversed index");

const seen = new Set();
for (let rotation = 0; rotation < 24; rotation++) {
  for (const reversed of [false, true]) {
    seen.clear();
    for (let logical = 0; logical < 24; logical++) {
      const phys = Wake.physicalIndex(logical, 24, rotation, reversed);
      check(phys >= 0 && phys < 24 && !seen.has(phys), "perm " + rotation + " " + reversed + " " + logical);
      seen.add(phys);
    }
  }
}

check(Wake.brightnessDuty(10) === 1 && Wake.brightnessDuty(40) === 16, "duty curve");
check(Wake.scaleChannel(124, 10, 1000) === 1, "violet red channel");
check(Wake.scaleChannel(58, 10, 1000) === 1, "violet green channel");
check(Wake.scaleChannel(237, 10, 1000) === 2, "violet blue channel");
check(Wake.scaleChannel(255, 1, 1000) === 1 && Wake.scaleChannel(255, 7, 1000) === 1, "below 8 still glows");
check(Wake.scaleChannel(255, 0, 1000) === 0 && Wake.scaleChannel(255, 1, 80) === 0, "off stays off");
check(Wake.levelThousandths(9120000, 36000000, 24)[6] === 80, "partial thousandths");

const levels = Wake.levelThousandths(18000000, 36000000, 24);
check(levels[11] === 1000 && levels[12] === 0, "half ring");

const root = path.join(__dirname, "..");
const tzCpp = fs.readFileSync(path.join(root, "src/tz.cpp"), "utf8");
const found = [...tzCpp.matchAll(/\{"([^"]+)", "([^"]+)", "([^"]+)"\}/g)].map((match) => ({
  id: match[1],
  label: match[2],
}));
check(found.length === Wake.timezones.length, "tz count " + found.length);
Wake.timezones.forEach((zone, index) => {
  check(found[index] && found[index].id === zone.id && found[index].label === zone.label, "tz " + zone.id);
});

const storage = fs.readFileSync(path.join(root, "src/storage.cpp"), "utf8");
Wake.defaultPeriods().forEach((period) => {
  [period.name, period.start, period.end, period.color, String(period.brightness)].forEach((bit) => {
    check(storage.includes(bit), "storage missing " + bit);
  });
});

const overlap = Wake.overlapMessage([
  { name: "A", startMin: 6 * 60, endMin: 8 * 60 },
  { name: "B", startMin: 7 * 60, endMin: 9 * 60 },
]);
check(overlap.includes("A") && overlap.includes("B"), "overlap names");

if (fails) {
  console.error(fails + " check(s) failed");
  process.exit(1);
}
console.log("engine ok");
