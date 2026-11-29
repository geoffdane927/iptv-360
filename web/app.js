(() => {
  "use strict";
  const $ = (id) => document.getElementById(id);
  const STORE = "iptv360.sources.v1";
  let sources = loadSources();
  let channels = [];
  let videos = [];
  let activeChannel = null;
  let activeVideoUrl = null;
  let toastTimer;

  function loadSources() {
    try { const value = JSON.parse(localStorage.getItem(STORE) || "[]"); return Array.isArray(value) ? value : []; }
    catch (_) { return []; }
  }
  function saveSources() { localStorage.setItem(STORE, JSON.stringify(sources)); }
  function notify(message) {
    const node = $("toast"); node.textContent = message; node.classList.add("show");
    clearTimeout(toastTimer); toastTimer = setTimeout(() => node.classList.remove("show"), 3300);
  }
  function showView(name) {
    document.querySelectorAll(".view").forEach(v => v.classList.toggle("active", v.id === "view-" + name));
    document.querySelectorAll(".nav-item").forEach(v => v.classList.toggle("active", v.dataset.view === name));
    $("crumb").textContent = name.replace("-", " ").toUpperCase();
  }
  document.querySelectorAll("[data-view]").forEach(b => b.addEventListener("click", () => showView(b.dataset.view)));
  document.querySelectorAll("[data-go]").forEach(b => b.addEventListener("click", () => showView(b.dataset.go)));

  function parseM3U(text, sourceName) {
    const lines = text.replace(/^\uFEFF/, "").split(/\r?\n/);
    const found = []; let meta = null;
    for (const raw of lines) {
      const line = raw.trim(); if (!line) continue;
      if (line.startsWith("#EXTINF:")) {
        const comma = line.indexOf(",");
        const attrs = comma >= 0 ? line.slice(0, comma) : line;
        const name = comma >= 0 ? line.slice(comma + 1).trim() : "Unnamed channel";
        const get = key => { const m = attrs.match(new RegExp(key + '="([^"]*)"','i')); return m ? m[1] : ""; };
        meta = { name: name || get("tvg-name") || "Unnamed channel", group: get("group-title") || "Other", logo: get("tvg-logo"), tvgId: get("tvg-id"), source: sourceName };
      } else if (!line.startsWith("#") && meta) {
        found.push({ ...meta, url: line }); meta = null;
      }
    }
    return found;
  }
  function renderChannels() {
    const query = ($("channel-search").value || "").toLowerCase();
    const shown = channels.filter(c => (c.name + " " + c.group).toLowerCase().includes(query));
    $("channel-count").textContent = channels.length + " CHANNELS";
    const list = $("channel-list");
    if (!shown.length) {
      list.innerHTML = '<div class="empty-state"><span>◉</span><b>' + (channels.length ? "No matching channels" : "No channels yet") + '</b><small>' + (channels.length ? "Try another search term." : "Add an M3U playlist in Sources to populate your channel list.") + '</small></div>';
      return;
    }
    list.innerHTML = shown.map((c, i) => '<button class="channel-row ' + (activeChannel === c ? "selected" : "") + '" data-channel="' + channels.indexOf(c) + '"><span class="channel-logo">' + escapeHtml((c.name[0] || "T").toUpperCase()) + '</span><span><b>' + escapeHtml(c.name) + '</b><small>' + escapeHtml(c.group) + ' · ' + escapeHtml(c.source) + '</small></span><span class="channel-arrow">›</span></button>').join("");
    list.querySelectorAll("[data-channel]").forEach(b => b.addEventListener("click", () => playChannel(channels[Number(b.dataset.channel)])));
  }
  function playChannel(channel) {
    activeChannel = channel;
    const video = $("live-video"); video.pause(); video.removeAttribute("src"); video.load();
    $("live-title").textContent = channel.name; $("live-subtitle").textContent = channel.group + " · " + channel.source;
    $("live-frame").querySelector(".video-placeholder").style.display = "flex";
    $("live-frame").querySelector(".video-placeholder b").textContent = "Opening stream…";
    video.classList.remove("visible");
    // The browser can play only formats/codecs it supports; IPTV CORS and mixed-content policies may also apply.
    video.src = channel.url; video.classList.add("visible");
    $("live-frame").querySelector(".video-placeholder").style.display = "none";
    video.play().catch(() => notify("Stream couldn't autoplay. Press Play, or check browser codec/CORS support."));
    renderChannels();
  }
  function renderSources() {
    $("source-count").textContent = sources.length + " SOURCES";
    const host = $("source-list");
    if (!sources.length) { host.innerHTML = '<div class="empty-strip"><span class="empty-symbol">⌁</span><div><b>No sources saved yet.</b><small>Add your first playlist above.</small></div></div>'; return; }
    host.innerHTML = sources.map((s,i) => '<div class="source-row"><span class="source-badge">⌁</span><div class="source-info"><b>' + escapeHtml(s.name) + '</b><small>' + escapeHtml(s.url) + '</small></div><div class="source-actions"><button data-load="' + i + '">Load</button><button data-delete="' + i + '">Remove</button></div></div>').join("");
    host.querySelectorAll("[data-load]").forEach(b => b.addEventListener("click", () => loadSource(sources[Number(b.dataset.load)])));
    host.querySelectorAll("[data-delete]").forEach(b => b.addEventListener("click", () => { sources.splice(Number(b.dataset.delete),1); saveSources(); renderSources(); notify("Source removed."); }));
  }
  async function loadSource(source) {
    $("source-message").textContent = "Loading " + source.name + "…";
    try {
      const response = await fetch(source.url, { headers: { "Accept": "application/x-mpegURL, audio/x-mpegurl, text/plain, */*" } });
      if (!response.ok) throw new Error("HTTP " + response.status);
      const parsed = parseM3U(await response.text(), source.name);
      if (!parsed.length) throw new Error("No channel entries found in this playlist.");
      channels = parsed; activeChannel = null; renderChannels(); showView("live");
      $("source-message").textContent = "Loaded " + parsed.length + " channels from " + source.name + ".";
      notify("Loaded " + parsed.length + " channels.");
    } catch (err) {
      const reason = err instanceof TypeError ? "The server may block browser requests (CORS). Try importing the M3U file instead, or use a local proxy." : err.message;
      $("source-message").textContent = reason; notify("Couldn't load playlist: " + reason);
    }
  }
  $("source-form").addEventListener("submit", e => {
    e.preventDefault();
    const name = $("source-name").value.trim(), url = $("source-url").value.trim();
    if (!name || !/^https?:\/\//i.test(url)) { notify("Enter a name and a valid HTTP(S) playlist URL."); return; }
    sources.push({ name, url }); saveSources(); renderSources();
    $("source-name").value = ""; $("source-url").value = ""; $("source-message").textContent = "Saved. Choose Load to fetch channels.";
    notify("Playlist source saved.");
  });
  $("playlist-file").addEventListener("change", async e => {
    const file = e.target.files[0]; if (!file) return;
    try {
      const parsed = parseM3U(await file.text(), file.name);
      if (!parsed.length) throw new Error("No channel entries found.");
      channels = parsed; activeChannel = null; renderChannels(); showView("live");
      notify("Imported " + parsed.length + " channels from file.");
    } catch (err) { notify("Playlist import failed: " + err.message); }
    e.target.value = "";
  });
  $("channel-search").addEventListener("input", renderChannels);

  function addVideoFiles(files) {
    for (const file of files) {
      if (!file.type.startsWith("video/") && !/\.mp4$/i.test(file.name)) continue;
      const url = URL.createObjectURL(file);
      videos.push({ file, url, name: file.name });
    }
    renderVideos();
    if (files.length) notify("Added " + videos.length + " video(s). Files remain local to this browser session.");
  }
  function renderVideos() {
    const query = ($("video-search").value || "").toLowerCase();
    const shown = videos.filter(v => v.name.toLowerCase().includes(query));
    $("video-count").textContent = videos.length;
    const grid = $("video-grid");
    if (!shown.length) {
      grid.innerHTML = '<div class="empty-state wide"><span>▣</span><b>' + (videos.length ? "No matching videos" : "Your library is waiting") + '</b><small>' + (videos.length ? "Try another search term." : "Select one or more MP4 files to start watching. Nothing is uploaded.") + '</small><label class="btn btn-primary btn-small file-button">Choose files<input type="file" accept="video/mp4,video/*" multiple id="video-files-empty"></label></div>';
      const emptyInput = $("video-files-empty"); emptyInput.addEventListener("change", e => addVideoFiles(e.target.files));
      return;
    }
    grid.innerHTML = shown.map(v => '<button class="video-card" data-video="' + videos.indexOf(v) + '"><div class="video-thumb">▶</div><div class="video-info"><b>' + escapeHtml(v.name) + '</b><small>' + formatBytes(v.file.size) + '</small></div></button>').join("");
    grid.querySelectorAll("[data-video]").forEach(b => b.addEventListener("click", () => playLocalVideo(videos[Number(b.dataset.video)])));
  }
  function playLocalVideo(item) {
    const video = $("live-video"); video.pause();
    if (activeVideoUrl) URL.revokeObjectURL(activeVideoUrl);
    activeVideoUrl = item.url; video.src = item.url; video.classList.add("visible");
    $("live-frame").querySelector(".video-placeholder").style.display = "none";
    $("live-title").textContent = item.name; $("live-subtitle").textContent = "Local video · " + formatBytes(item.file.size);
    activeChannel = null; showView("live"); video.play().catch(() => {});
  }
  $("video-files").addEventListener("change", e => { addVideoFiles(e.target.files); e.target.value = ""; });
  $("video-files-empty").addEventListener("change", e => addVideoFiles(e.target.files));
  $("video-search").addEventListener("input", renderVideos);
  $("clear-data").addEventListener("click", () => { if (!confirm("Remove all saved playlist sources from this browser?")) return; sources = []; saveSources(); renderSources(); notify("Saved sources cleared."); });

  function escapeHtml(value) { return String(value).replace(/[&<>"']/g, ch => ({ "&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;" }[ch])); }
  function formatBytes(n) { if (!n) return "0 B"; const units=["B","KB","MB","GB"]; const i=Math.min(Math.floor(Math.log(n)/Math.log(1024)),3); return (n/Math.pow(1024,i)).toFixed(i ? 1 : 0)+" "+units[i]; }
  window.addEventListener("beforeunload", () => { videos.forEach(v => URL.revokeObjectURL(v.url)); if(activeVideoUrl) URL.revokeObjectURL(activeVideoUrl); });
  renderSources(); renderVideos(); renderChannels();
})();