(function () {
  'use strict';

  var root = document.documentElement;

  /* ---------------- theme ---------------- */
  var themeButton = document.getElementById('theme-toggle');

  function applyTheme(theme) {
    root.setAttribute('data-theme', theme);
    try { localStorage.setItem('gameboy-theme', theme); } catch (error) { /* storage may be blocked */ }
    var meta = document.querySelector('meta[name="theme-color"]');
    if (meta) {
      meta.setAttribute('content', theme === 'dark' ? '#12160d' : '#fdf8f5');
    }
    if (themeButton) {
      themeButton.setAttribute('aria-label', theme === 'dark' ? 'Switch to light theme' : 'Switch to dark theme');
    }
  }

  applyTheme(root.getAttribute('data-theme') || 'light');
  if (themeButton) {
    themeButton.addEventListener('click', function () {
      applyTheme(root.getAttribute('data-theme') === 'dark' ? 'light' : 'dark');
    });
  }

  /* ---------------- mobile menu ---------------- */
  var menuButton = document.getElementById('menu-toggle');
  var navLinks = document.getElementById('nav-links');

  function setMenu(open) {
    if (!navLinks || !menuButton) { return; }
    navLinks.classList.toggle('open', open);
    menuButton.setAttribute('aria-expanded', open ? 'true' : 'false');
    menuButton.setAttribute('aria-label', open ? 'Close menu' : 'Open menu');
    var openIcon = menuButton.querySelector('.icon-open');
    var closeIcon = menuButton.querySelector('.icon-close');
    if (openIcon) { openIcon.toggleAttribute('hidden', open); }
    if (closeIcon) { closeIcon.toggleAttribute('hidden', !open); }
  }

  if (menuButton) {
    menuButton.addEventListener('click', function () {
      setMenu(!navLinks.classList.contains('open'));
    });
  }

  if (navLinks) {
    navLinks.addEventListener('click', function (event) {
      if (event.target.tagName === 'A') { setMenu(false); }
    });
  }

  document.addEventListener('keydown', function (event) {
    if (event.key === 'Escape' && navLinks && navLinks.classList.contains('open')) {
      setMenu(false);
      menuButton.focus();
    }
  });

  /* ---------------- active section ---------------- */
  var navAnchors = navLinks ? [].slice.call(navLinks.querySelectorAll('a')) : [];
  var sections = navAnchors
    .map(function (anchor) { return document.querySelector(anchor.getAttribute('href')); })
    .filter(Boolean);

  function markActive(id) {
    navAnchors.forEach(function (anchor) {
      var on = anchor.getAttribute('href') === '#' + id;
      anchor.classList.toggle('active', on);
      if (on) { anchor.setAttribute('aria-current', 'true'); }
      else { anchor.removeAttribute('aria-current'); }
    });
  }

  if ('IntersectionObserver' in window && sections.length) {
    var spy = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (entry.isIntersecting) { markActive(entry.target.id); }
      });
    }, { rootMargin: '-45% 0px -50% 0px' });
    sections.forEach(function (section) { spy.observe(section); });

    // At the very top no section reaches the trigger band, so the first link is
    // marked instead of leaving the whole bar unhighlighted.
    var topGuard = function () {
      if (window.scrollY < 120 && sections[0]) { markActive(sections[0].id); }
    };
    window.addEventListener('scroll', topGuard, { passive: true });
    topGuard();
  }

  /* ---------------- copy buttons ---------------- */
  [].forEach.call(document.querySelectorAll('.copy'), function (button) {
    button.addEventListener('click', function () {
      var wrap = button.closest('.code-wrap');
      var pre = wrap ? wrap.querySelector('pre') : null;
      if (!pre) { return; }
      var text = pre.innerText;
      var done = function () {
        var original = button.textContent;
        button.textContent = 'Copied';
        setTimeout(function () { button.textContent = original; }, 1600);
      };
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(done, function () { button.textContent = 'Press Ctrl+C'; });
      } else {
        button.textContent = 'Press Ctrl+C';
      }
    });
  });

  /* ---------------- back to top ---------------- */
  var toTop = document.getElementById('to-top');
  if (toTop) {
    var onScroll = function () {
      var max = document.documentElement.scrollHeight - window.innerHeight;
      var progress = max > 8 ? Math.min(1, Math.max(0, window.scrollY / max)) : 0;
      // Drives the conic-gradient reading ring around the button.
      toTop.style.setProperty('--progress', (progress * 100).toFixed(2));
      toTop.classList.toggle('show', window.scrollY > 600);
    };
    window.addEventListener('scroll', onScroll, { passive: true });
    window.addEventListener('resize', onScroll, { passive: true });
    onScroll();
    toTop.addEventListener('click', function () {
      window.scrollTo({ top: 0, behavior: 'smooth' });
    });
  }

  /* ---------------- gallery filtering ---------------- */
  var grid = document.getElementById('gallery-grid');
  if (!grid) { return; }

  var shots = [].slice.call(grid.querySelectorAll('.shot'));
  var chips = [].slice.call(document.querySelectorAll('.chip'));
  var search = document.getElementById('gallery-search');
  var empty = document.getElementById('gallery-empty');
  var activeCategory = 'all';

  function visibleShots() {
    return shots.filter(function (shot) { return !shot.classList.contains('hide'); });
  }

  function applyFilter() {
    var term = (search && search.value ? search.value : '').trim().toLowerCase();
    var shown = 0;

    shots.forEach(function (shot) {
      var text = (shot.textContent + ' ' + (shot.dataset.caption || '')).toLowerCase();
      var matchesCategory = activeCategory === 'all' || shot.dataset.cat === activeCategory;
      var matchesTerm = !term || text.indexOf(term) !== -1;
      var ok = matchesCategory && matchesTerm;
      shot.classList.toggle('hide', !ok);
      if (ok) { shown += 1; }
    });

    if (empty) { empty.style.display = shown === 0 ? 'block' : 'none'; }
  }

  chips.forEach(function (chip) {
    chip.addEventListener('click', function () {
      activeCategory = chip.dataset.filter || 'all';
      chips.forEach(function (other) { other.setAttribute('aria-pressed', other === chip ? 'true' : 'false'); });
      applyFilter();
    });
  });

  if (search) { search.addEventListener('input', applyFilter); }

  /* ---------------- lightbox ---------------- */
  var lightbox = document.getElementById('lightbox');
  var stage = document.getElementById('lb-stage');
  var image = document.getElementById('lb-image');
  var caption = document.getElementById('lb-caption');
  var counter = document.getElementById('lb-count');
  var open = false;
  var index = 0;
  var zoom = 1;
  var offsetX = 0;
  var offsetY = 0;
  var lastFocus = null;

  function render() {
    if (image) {
      image.style.transform =
        'translate(' + offsetX + 'px,' + offsetY + 'px) scale(' + zoom + ')';
    }
    if (stage) { stage.classList.toggle('zoomed', zoom > 1.01); }
  }

  function resetView() {
    zoom = 1;
    offsetX = 0;
    offsetY = 0;
    render();
  }

  function show(nextIndex) {
    var list = visibleShots();
    if (!list.length) { return; }
    index = ((nextIndex % list.length) + list.length) % list.length;

    var shot = list[index];
    var source = shot.dataset.full;
    var full = shot.querySelector('img');

    if (image) {
      image.src = source;
      image.alt = full ? full.alt : '';
    }
    if (caption) { caption.textContent = shot.dataset.caption || ''; }
    if (counter) { counter.textContent = (index + 1) + ' / ' + list.length; }
    resetView();
  }

  function openAt(shot) {
    lastFocus = document.activeElement;
    open = true;
    lightbox.classList.add('open');
    document.body.style.overflow = 'hidden';
    show(visibleShots().indexOf(shot));
    var close = document.getElementById('lb-close');
    if (close) { close.focus(); }
  }

  function closeLightbox() {
    if (!open) { return; }
    open = false;
    lightbox.classList.remove('open');
    document.body.style.overflow = '';
    if (lastFocus) { lastFocus.focus(); }
  }

  function zoomBy(factor) {
    zoom = Math.min(4, Math.max(1, zoom * factor));
    if (zoom === 1) { offsetX = 0; offsetY = 0; }
    render();
  }

  shots.forEach(function (shot) {
    var button = shot.querySelector('.shot-btn');
    if (button) {
      button.addEventListener('click', function () { openAt(shot); });
    }
  });

  if (lightbox) {
    var closeBtn = document.getElementById('lb-close');
    var prevBtn = document.getElementById('lb-prev');
    var nextBtn = document.getElementById('lb-next');
    var zoomIn = document.getElementById('lb-zoom-in');
    var zoomOut = document.getElementById('lb-zoom-out');

    if (closeBtn) { closeBtn.addEventListener('click', closeLightbox); }
    if (prevBtn) { prevBtn.addEventListener('click', function () { show(index - 1); }); }
    if (nextBtn) { nextBtn.addEventListener('click', function () { show(index + 1); }); }
    if (zoomIn) { zoomIn.addEventListener('click', function () { zoomBy(1.5); }); }
    if (zoomOut) { zoomOut.addEventListener('click', function () { zoomBy(1 / 1.5); }); }
    if (stage) {
      stage.addEventListener('click', function () {
        if (zoom > 1.01) { resetView(); }
        else { closeLightbox(); }
      });
    }
  }

  document.addEventListener('keydown', function (event) {
    if (!open) { return; }
    if (event.key === 'Escape') { closeLightbox(); }
    else if (event.key === 'ArrowRight') { show(index + 1); }
    else if (event.key === 'ArrowLeft') { show(index - 1); }
    else if (event.key === '+' || event.key === '=') { zoomBy(1.5); }
    else if (event.key === '-') { zoomBy(1 / 1.5); }
    else if (event.key === '0') { resetView(); }
    else if (event.key === 'Tab') {
      var focusable = [].slice.call(lightbox.querySelectorAll('button'));
      if (!focusable.length) { return; }
      var position = focusable.indexOf(document.activeElement);
      event.preventDefault();
      var step = event.shiftKey ? -1 : 1;
      focusable[(position + step + focusable.length) % focusable.length].focus();
    }
  });

  /* wheel zoom */
  if (stage) {
    stage.addEventListener('wheel', function (event) {
      if (!open) { return; }
      event.preventDefault();
      zoomBy(event.deltaY < 0 ? 1.2 : 1 / 1.2);
    }, { passive: false });
  }

  /* drag to pan while zoomed */
  var dragging = false;
  var startX = 0;
  var startY = 0;
  var originX = 0;
  var originY = 0;
  var moved = false;

  if (stage) {
    stage.addEventListener('pointerdown', function (event) {
      if (zoom <= 1.01) { return; }
      dragging = true;
      moved = false;
      startX = event.clientX;
      startY = event.clientY;
      originX = offsetX;
      originY = offsetY;
      stage.classList.add('dragging');
      stage.setPointerCapture(event.pointerId);
    });

    stage.addEventListener('pointermove', function (event) {
      if (!dragging) { return; }
      moved = true;
      offsetX = originX + (event.clientX - startX);
      offsetY = originY + (event.clientY - startY);
      render();
    });

    stage.addEventListener('pointerup', function (event) {
      dragging = false;
      stage.classList.remove('dragging');
      if (stage.hasPointerCapture(event.pointerId)) {
        stage.releasePointerCapture(event.pointerId);
      }
    });

    stage.addEventListener('click', function (event) {
      if (moved) {
        event.stopPropagation();
        moved = false;
      }
    }, true);
  }

  /* swipe between figures on touch */
  var touchStartX = 0;
  var touchStartY = 0;

  if (lightbox) {
    lightbox.addEventListener('touchstart', function (event) {
      var touch = event.changedTouches[0];
      touchStartX = touch.clientX;
      touchStartY = touch.clientY;
    }, { passive: true });

    lightbox.addEventListener('touchend', function (event) {
      if (zoom > 1.01) { return; }
      var touch = event.changedTouches[0];
      var dx = touch.clientX - touchStartX;
      var dy = touch.clientY - touchStartY;
      if (Math.abs(dx) > 50 && Math.abs(dx) > Math.abs(dy) * 1.3) {
        show(index + (dx < 0 ? 1 : -1));
      } else if (dy > 90 && Math.abs(dy) > Math.abs(dx) * 1.5) {
        closeLightbox();
      }
    }, { passive: true });
  }
})();
