(() => {
  'use strict';
  const tabs = document.querySelector('.tabs');
  const routes = new Set(['builds','skills','operators','gear','weapons','armor','atlas','pets','enemies','wardens','runs','spells','melee','radar','workshop','expedition','jumps','manual','outlands','lifeline','drills','screens','farshore']);
  const films = new Map();
  const stamp = t => Math.floor(t / 60)+':'+(t%60).toFixed(1).padStart(4,'0');
  const filmURL = (id,t) => location.pathname + (t ? '?t=' + t : '') + '#' + id;
  const valid = t => Number.isFinite(t) && t >= 0 && t < 90;
  let active;

  for (const tab of tabs.querySelectorAll('button')) {
    const id = tab.getAttribute('aria-controls');
    const panel = document.getElementById(id);
    const video = panel.querySelector('video');
    const play = panel.querySelector('.play');
    const list = panel.querySelector('ol');
    const status = panel.querySelector('[role=status]');
    const index = window.FLUX_FILMS?.[id];
    const scenes = Array.isArray(index) ? index.filter(s => s && valid(s.t) && typeof s.title === 'string' &&
      s.title.trim() && routes.has(s.guide)).sort((a,b) => a.t - b.t) : [];
    const entry = {tab, panel, video, pending: null};
    films.set(id,entry);
    panel.setAttribute('role','tabpanel');
    panel.setAttribute('aria-labelledby',tab.id);
    tab.addEventListener('click', () => {
      if (active !== id) choose(id,0);
    });
    tab.addEventListener('keydown', ev => {
      const names = [...films.keys()], i = names.indexOf(id), n = names.length;
      const target = {ArrowRight:(i+1)%n,ArrowLeft:(i+n-1)%n,Home:0,End:n-1}[ev.key];
      if (!Number.isInteger(target)) return;
      ev.preventDefault();
      const next = films.get(names[target]).tab;
      next.focus();
      next.click();
    });

    const links = [];
    for (const {t,title,guide,kit,detail} of scenes) {
      const row = document.createElement('li');
      const jump = document.createElement('a');
      jump.href = filmURL(id,t);
      const clock = document.createElement('time');
      clock.dateTime = 'PT' + t + 'S';
      clock.textContent = stamp(t);
      jump.append(clock, document.createTextNode(title));
      jump.addEventListener('click', ev => {
        if (ev.button || ev.metaKey || ev.ctrlKey || ev.shiftKey || ev.altKey) return;
        ev.preventDefault();
        choose(id,t);
        if (video.getBoundingClientRect().top < 0) video.scrollIntoView({block:'nearest'});
      });
      links.push(jump);
      const read = document.createElement('a');
      const spec = (typeof kit === 'string' && /^\d{1,4}(?:\.\d{1,4}){5}$/.test(kit)) ? '&kit=' + kit : '';
      const path = (typeof detail === 'string' && /^[a-z0-9]+(?:\/[a-z0-9]+){0,3}$/.test(detail)) ? '/' + detail : '';
      read.href = 'guide/?film=' + id + '&t=' + t + spec + '#' + guide + path;
      read.textContent = 'Guide ↗';
      read.setAttribute('aria-label','Guide for ' + title);
      row.append(jump,read);
      list.append(row);
    }
    if (scenes.length) {
      panel.querySelector('.description').hidden = true;
      list.hidden = false;
    }
    let current = -1;
    if (scenes.length > 6) {
      const tools = document.createElement('div');
      tools.className = 'scene-tools';
      const find = document.createElement('input');
      find.type = 'search';
      find.placeholder = 'Find a scene';
      find.autocomplete = 'off';
      find.enterKeyHint = 'go';
      find.setAttribute('aria-label','Search ' + panel.querySelector('h3').textContent + ' scenes');
      const copy = document.createElement('button');
      copy.type = 'button';
      copy.textContent = 'Copy link';
      copy.setAttribute('aria-label','Copy a link to the current scene');
      const report = document.createElement('p');
      report.setAttribute('aria-live','polite');
      report.className = 'scene-report';
      const url = document.createElement('input');
      url.readOnly = true;
      url.hidden = true;
      url.setAttribute('aria-label','Link to the chosen scene');
      const normalize = value => value.normalize('NFKD').toLowerCase().replace(/[\u0300-\u036f]/g,'').replace(/[^a-z0-9]+/g,' ').trim();
      const index = scenes.map(s => normalize([s.title,s.guide,s.terms || '',stamp(s.t)].join(' ')));
      const filter = () => {
        const phrase = normalize(find.value);
        const words = phrase.split(' ');
        let count = 0;
        links.forEach((link, i) => {
          const match = words.every(part => index[i].includes(part));
          link.parentElement.hidden = !match;
          if (match) count++;
        });
        list.scrollTop = 0;
        url.hidden = true;
        report.textContent = !phrase ? '' : count ? count + (count === 1 ? ' scene' : ' scenes') : 'No matches. Try a different name.';
      };
      find.addEventListener('input',filter);
      find.addEventListener('keydown', ev => {
        if (ev.key === 'Escape' && find.value) {
          ev.preventDefault();
          find.value = '';
          filter();
        } else if (ev.key === 'Enter' && !ev.isComposing && find.value.trim()) {
          ev.preventDefault();
          const first = links.find(link => !link.parentElement.hidden);
          if (first) { first.click(); first.focus({preventScroll:true}); }
        }
      });
      let reply = 0;
      copy.addEventListener('click', async () => {
        const i = Math.max(current,0), href = links[i].href;
        const request = ++reply;
        url.hidden = true;
        try {
          await navigator.clipboard.writeText(href);
          if (request !== reply) return;
          report.textContent = 'Link copied for ' + stamp(scenes[i].t) + '.';
        } catch {
          if (request !== reply) return;
          report.textContent = 'Select and copy this scene link.';
          url.value = href;
          url.hidden = false;
          url.focus();
          url.select();
        }
      });
      tools.append(find,copy,report,url);
      list.before(tools);
      entry.resetSearch = () => {
        reply++;
        find.value = '';
        filter();
      };
    }
    entry.mark = t => {
      let i = scenes.length - 1;
      while (i >= 0 && scenes[i].t > t + .001) --i;
      if (i === current) return;
      links[current]?.removeAttribute('aria-current');
      links[i]?.setAttribute('aria-current','time');
      // Keep the current cue visible without moving the page or interrupting someone browsing the list.
      if (links[i] && !links[i].parentElement.hidden && list.clientHeight && !list.matches(':focus-within,:hover')) {
        const row = links[i].parentElement.getBoundingClientRect(), box = list.getBoundingClientRect();
        if (row.top < box.top-1 || row.bottom > box.bottom+1) {
          list.scrollTop += row.top - box.top - Math.max(0,(box.height-row.height)*.4);
        }
      }
      current = i;
    };
    entry.mark(0);
    video.addEventListener('seeking', () => { entry.mark(video.currentTime); });
    video.addEventListener('pause', () => {
      if (!video.currentTime || video.ended) play.hidden = false;
    });
    video.addEventListener('timeupdate', () => entry.mark(entry.pending ?? video.currentTime));
    video.addEventListener('loadedmetadata', () => {
      if (entry.pending !== null) seek(entry,entry.pending);
    });
    video.addEventListener('play', () => {
      status.textContent = '';
      play.hidden = true;
    });
    video.addEventListener('ended', () => { play.hidden = false; });
    video.addEventListener('error', () => {
      play.hidden = true;
      status.textContent = 'This film could not load. Use the full-quality MP4 link below.';
    });
    play.hidden = false;
    play.addEventListener('click', async () => {
      video.focus({preventScroll:true});
      try { await video.play(); }
      catch (error) {
        if (!video.error && error.name !== 'AbortError') {
          play.hidden = true;
          status.textContent = 'Use the video controls to start playback.';
        }
      }
    });
  }

  function seek(entry,t) {
    const {video} = entry;
    entry.mark(t);
    if (video.readyState < 1) {
      entry.pending = t;
      if (t > 0 && video.preload === 'none') {
        video.preload = 'metadata';
        video.load();
      }
      return;
    }
    entry.pending = null;
    video.currentTime = Math.min(t, video.duration || 90);
  }
  function show(id,t) {
    if (active !== id) films.get(id).resetSearch?.();
    active = id;
    for (const [key,{tab,panel,video}] of films) {
      const selected = key === id;
      tab.tabIndex = selected ? 0 : -1;
      tab.setAttribute('aria-selected',String(selected));
      if (!selected) video.pause();
      panel.hidden = !selected;
    }
    seek(films.get(id),t);
  }
  function choose(id,t) {
    const url = filmURL(id,t);
    if (location.pathname + location.search + location.hash !== url) history.pushState(null,'',url);
    show(id,t);
  }
  function restore() {
    const segment = location.hash.slice(1);
    if (segment === 'parts-windows' || segment === 'parts-source') {
      const panel=document.getElementById(segment);
      if (panel) {
        panel.open=true;
        requestAnimationFrame(()=>panel.scrollIntoView({block:'start'}));
      }
    }
    const id = segment === 'field' ? 'gameplay' : segment;
    if (films.has(id)) {
      const seconds = Number(new URLSearchParams(location.search).get('t'));
      show(id,valid(seconds) ? seconds : 0);
      films.get(id).panel.scrollIntoView({block:'nearest'});
    } else if (!active) {
      show('gameplay',0);
    } else if (id !== 'trailers') {
      films.get(active).video.pause();
    }
  }
  tabs.hidden = false;
  for (const open of document.querySelectorAll('[data-film-play]')) {
    open.addEventListener('click',ev=>{
      if (ev.button || ev.metaKey || ev.ctrlKey || ev.shiftKey || ev.altKey) return;
      ev.preventDefault();
      const id=open.dataset.filmPlay;
      choose(id,0);
      const entry=films.get(id);
      entry.panel.scrollIntoView({block:'center'});
      entry.panel.querySelector('.play').click();
    });
  }
  restore();
  window.addEventListener('popstate',restore);
})();
