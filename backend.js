/* Stands in for a server so the dashboards run on GitHub Pages.
   SENSOR READINGS come live over MQTT from the NirbanMQTT broker, where the sensing
   device publishes them. The alert status goes back the same way to the display device.
   RECORDS (trays, patients, stock, orders) are saved only in this browser and start with
   made-up examples. */
(function () {
  const page = location.pathname.split("/").pop().replace(".html", "") || "index";
  const BROKER = "wss://nirbanmqtt.onrender.com";
  const LIBRARY = "https://cdn.jsdelivr.net/npm/mqtt@5.10.1/dist/mqtt.min.js";

  /* ---------- badge that says what is happening ---------- */
  const badge = document.createElement("div");
  badge.style.cssText = "position:fixed;left:10px;bottom:10px;z-index:99999;padding:6px 12px;border-radius:20px;font:600 12px sans-serif;color:#fff;background:#b45309;box-shadow:0 2px 8px #0005;max-width:90vw";
  const show = (text, good) => {
    badge.style.background = good ? "#047857" : "#b45309";
    badge.innerHTML = text + '<a href="../index.html" style="color:#fff;margin-left:10px">Home</a>';
  };
  show("Connecting to the broker… (can take a minute)", false);
  document.body.appendChild(badge);

  /* ---------- sensor readings ---------- */
  const latest = {};
  let client = null;
  const script = document.createElement("script");
  script.src = LIBRARY;
  script.onerror = () => show("The MQTT library did not load. Reload the page.", false);
  script.onload = () => {
    client = window.mqtt.connect(BROKER, { reconnectPeriod: 5000, connectTimeout: 90000 });
    client.on("connect", () => {
      client.subscribe("fruitguard/+/+");
      if (!Object.keys(latest).length) show("Connected. Waiting for the device: switch it on", false);
    });
    client.on("close", () => show("Reconnecting to the broker…", false));
    client.on("message", (topic, payload) => {
      if (!/^fruitguard\/chamber[12]\/(temperature|humidity|ethylene)$/.test(topic)) return;
      if (!Number.isFinite(parseFloat(payload.toString()))) return;
      latest[topic] = payload.toString();
      show("● Readings from the FruitGuard device", true);
    });
  };
  document.head.appendChild(script);
  const readings = () => ({ status: "success", data: { ...latest } });

  /* ---------- saved records ---------- */
  const KEY = "FruitGuard." + page;
  const SEED = {
    polarpulse: {
      next: 100,
      trays: [
        { id: 1, chamber_id: 1, tray_number: 1, label: "Insulin tray" },
        { id: 2, chamber_id: 2, tray_number: 1, label: "Tablet tray" },
      ],
      medicines: [
        { id: 11, tray_id: 1, medicine_name: "Insulin (sample)", quantity: 20, unit: "vials" },
        { id: 12, tray_id: 2, medicine_name: "Paracetamol (sample)", quantity: 120, unit: "tablets" },
      ],
      patients: [
        { id: 21, name: "Sample Patient A", age: 54, gender: "Female", floor_no: 1, bed_number: "B-12", ward: "General", diet: "Diabetic", allergies: "None", diagnosis: "Example record", contact: "" },
      ],
      schedules: [{ id: 31, patient_id: 21, medicine_id: 11, dosage: "1", time_of_day: "08:00", notes: "Before breakfast" }],
    },
    sweetguard: {
      next: 100,
      trays: [{ id: 1, chamber_id: 1, label: "Cream cakes" }, { id: 2, chamber_id: 2, label: "Dry sweets" }],
      inventory: [{ id: 11, name: "Sample Cake", category: "Cake", stock: 12, unit: "units" }],
      orders: [{ id: 21, client_name: "Sample Client", product_name: "Sample Cake", qty: 2, due_date: new Date(Date.now() + 86400000).toISOString().slice(0, 10) }],
    },
  }[page];

  let db;
  try { db = JSON.parse(localStorage.getItem(KEY)); } catch (e) { db = null; }
  db = db || SEED;
  const save = () => { try { localStorage.setItem(KEY, JSON.stringify(db)); } catch (e) { /* private window */ } };
  const num = (v) => parseFloat(v) || 0;
  const ok = (extra) => ({ status: "success", ...extra });
  const drop = (list, id) => list.filter((x) => x.id !== Number(id));

  function polarpulse(action, body) {
    const medicine = (id) => db.medicines.find((m) => m.id === Number(id));
    if (action === "get_chambers") {
      const chambers = [[1, "Chamber 1 – Refrigerated", "refrigerated"], [2, "Chamber 2 – Ambient", "ambient"]].map(([id, name, type]) => ({
        id, name, type, optimal_temp_min: 20, optimal_temp_max: 25, optimal_hum_max: 60,
        trays: db.trays.filter((t) => t.chamber_id === id).sort((a, b) => a.tray_number - b.tray_number)
          .map((t) => ({ ...t, medicines: db.medicines.filter((m) => m.tray_id === t.id) })),
      }));
      return ok({ chambers });
    }
    if (action === "save_tray") {
      const chamber = Number(body.chamber_id), number = Number(body.tray_number);
      let tray = db.trays.find((t) => t.chamber_id === chamber && t.tray_number === number);
      if (!tray) db.trays.push((tray = { id: db.next++, chamber_id: chamber, tray_number: number }));
      tray.label = body.label;
      db.medicines = db.medicines.filter((m) => m.tray_id !== tray.id);
      (body.medicines || []).forEach((m) => db.medicines.push({ id: db.next++, tray_id: tray.id, medicine_name: m.medicine_name, quantity: num(m.quantity), unit: m.unit }));
    } else if (action === "delete_tray") {
      db.trays = drop(db.trays, body.tray_id);
      db.medicines = db.medicines.filter((m) => m.tray_id !== Number(body.tray_id));
    } else if (action === "get_patients") {
      const patients = [...db.patients].reverse().map((p) => ({
        ...p, schedules: db.schedules.filter((s) => s.patient_id === p.id).map((s) => ({ ...s, medicine_name: (medicine(s.medicine_id) || {}).medicine_name })),
      }));
      return ok({ patients });
    } else if (action === "save_patient") {
      const { schedules, ...fields } = body;
      let patient = db.patients.find((p) => p.id === Number(body.id));
      if (!patient) db.patients.push((patient = {}));
      Object.assign(patient, fields, { id: patient.id || db.next++ });
      db.schedules = db.schedules.filter((s) => s.patient_id !== patient.id);
      (schedules || []).forEach((s) => db.schedules.push({ ...s, id: db.next++, patient_id: patient.id, medicine_id: Number(s.medicine_id) }));
    } else if (action === "delete_patient") {
      db.patients = drop(db.patients, body.id);
      db.schedules = db.schedules.filter((s) => s.patient_id !== Number(body.id));
    } else if (action === "get_schedule") {
      const schedule = db.schedules.map((s) => {
        const p = db.patients.find((x) => x.id === s.patient_id) || {}, m = medicine(s.medicine_id) || {};
        return { id: s.id, patient_name: p.name, floor_no: p.floor_no, bed_number: p.bed_number, ward: p.ward, medicine_name: m.medicine_name, stock: m.quantity, unit: m.unit, dosage: s.dosage, time_of_day: s.time_of_day, notes: s.notes };
      }).sort((a, b) => String(a.time_of_day).localeCompare(String(b.time_of_day)));
      return ok({ schedule });
    } else if (action === "dispense") {
      const entry = db.schedules.find((s) => s.id === Number(body.schedule_id)), m = entry && medicine(entry.medicine_id);
      if (!m) return { status: "error" };
      m.quantity = Math.max(0, m.quantity - num(body.quantity));
      save();
      return ok({ remaining: m.quantity, unit: m.unit });
    } else return { status: "error" };
    save();
    return ok();
  }

  function sweetguard(action, body) {
    if (action === "get_inventory") return ok({ inventory: [...db.inventory].sort((a, b) => String(a.name).localeCompare(String(b.name))) });
    if (action === "get_orders") return ok({ orders: [...db.orders].sort((a, b) => String(a.due_date).localeCompare(String(b.due_date))) });
    if (action === "get_chambers") return ok({ trays: [...db.trays].sort((a, b) => a.chamber_id - b.chamber_id || a.id - b.id) });
    if (action === "save_inventory") {
      let item = db.inventory.find((i) => i.id === Number(body.id));
      if (!item) db.inventory.push((item = { id: db.next++ }));
      Object.assign(item, { name: body.name, category: body.category, stock: num(body.stock), unit: body.unit || "units" });
    } else if (action === "delete_inventory") db.inventory = drop(db.inventory, body.id);
    else if (action === "save_order") db.orders.push({ id: db.next++, client_name: body.client_name, product_name: body.product_name, qty: num(body.qty), due_date: body.due_date });
    else if (action === "fulfill_order") {
      const order = db.orders.find((o) => o.id === Number(body.order_id));
      if (!order) return { status: "error" };
      const item = db.inventory.find((i) => i.name === order.product_name && i.stock >= order.qty);
      if (item) item.stock -= order.qty;
      db.orders = drop(db.orders, order.id);
    } else if (action === "save_tray") db.trays.push({ id: db.next++, chamber_id: Number(body.chamber_id), label: body.label });
    else if (action === "delete_tray") db.trays = drop(db.trays, body.id);
    else return { status: "error" };
    save();
    return ok();
  }

  function answer(url, body) {
    const action = new URL(url, location.href).searchParams.get("action");
    if (action === "read") return readings();
    // the SweetGuard page looks for its own topic names
    if (action === "read_sensors") return { status: "success", data: Object.fromEntries(Object.entries(latest).map(([k, v]) => [k.replace("fruitguard/", "sweetguard/"), v])) };
    if (page === "polarpulse") return polarpulse(action, body);
    if (page === "sweetguard") return sweetguard(action, body);
    return { status: "error" };
  }

  /* ---------- catch the calls the pages used to send to PHP ---------- */
  const isApi = (url) => String(url).includes(".php");
  const realFetch = window.fetch.bind(window);
  window.fetch = (url, options) => {
    if (!isApi(url)) return realFetch(url, options);
    // alert status for the display device
    if (String(url).includes("action=publish")) {
      if (client && client.connected) client.publish(options.body.get("topic"), options.body.get("message"));
      return Promise.resolve(new Response('{"status":"success"}'));
    }
    return Promise.resolve(answer(url, {})).then((result) => new Response(JSON.stringify(result)));
  };

  if (window.jQuery) {
    const $ = window.jQuery, realAjax = $.ajax, realGet = $.getJSON;
    const reply = (url, body, success) => {
      const done = $.Deferred();
      setTimeout(() => {
        Promise.resolve(answer(url, body)).then((result) => {
          if (success) success(result);
          done.resolve(result);
        });
      }, 0);
      return done.promise();
    };
    $.getJSON = function (url, success) { return isApi(url) ? reply(url, {}, success) : realGet.apply($, arguments); };
    $.ajax = function (options) {
      if (!options || !isApi(options.url)) return realAjax.apply($, arguments);
      let body = {};
      try { body = JSON.parse(options.data || "{}"); } catch (e) { /* no body */ }
      return reply(options.url, body, options.success);
    };
  }
})();
