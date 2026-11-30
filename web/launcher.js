// Kroz web launcher.
//
// Shows a "click to play" screen first: browsers only allow audio to start
// after a click or key press, so the game (kroz.js + kroz.wasm, built with
// Emscripten) is loaded on that gesture.  ?game=<key> picks the game, e.g.
// ?game=caverns (keys: kingdom caverns dungeons return temple crusade lost
// lost_demo); otherwise choose with G on the title screen.  ?autostart=1
// skips the click screen (handy when embedding; browsers then keep the sound
// muted until the first click or key press).
(function () {
  'use strict';

  var canvas = document.getElementById('canvas');
  var overlay = document.getElementById('overlay');
  var status = document.getElementById('status');
  var started = false;

  var params = new URLSearchParams(window.location.search);
  var game = params.get('game');
  var args = game && /^[a-z_]+$/.test(game) ? ['--game', game] : [];

  function setStatus(text) {
    status.textContent = text || '';
  }

  // Emscripten reads this global before kroz.js runs.
  window.Module = {
    canvas: canvas,
    arguments: args,
    print: function (text) { console.log(text); },
    printErr: function (text) { console.warn(text); },
    setStatus: setStatus,
    onRuntimeInitialized: function () {
      overlay.hidden = true;
      setStatus('');
      canvas.focus();
    },
    // Called from main() when the player quits (see src/main.cpp).
    onGameExit: function () {
      overlay.innerHTML = '<div class="big">Thanks for playing!</div>' +
                          '<div>Click to play again.</div>';
      overlay.hidden = false;
      overlay.addEventListener('click', function () { window.location.reload(); }, { once: true });
    },
    onAbort: function (what) {
      setStatus('The game stopped unexpectedly: ' + what);
    },
  };

  function start() {
    if (started) return;
    started = true;
    overlay.innerHTML = '<div class="big">Loading&hellip;</div>';
    setStatus('Loading the game...');
    var script = document.createElement('script');
    script.src = 'kroz.js';
    script.async = true;
    script.onerror = function () {
      setStatus('Could not load kroz.js. Was the web build copied next to this page?');
    };
    document.body.appendChild(script);
  }

  if (params.get('autostart') === '1') { start(); return; }

  overlay.addEventListener('click', start);
  overlay.addEventListener('keydown', start);
  window.addEventListener('keydown', function onFirstKey() {
    window.removeEventListener('keydown', onFirstKey);
    start();
  });
  overlay.focus();
})();
