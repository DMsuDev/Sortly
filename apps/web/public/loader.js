(() => {
  const appCanvas = document.getElementById("canvas");
  const loader    = document.getElementById("loader");
  const bar       = document.getElementById("loader-bar");
  const bgCanvas  = document.getElementById("bg-nodes");
  const ctx       = bgCanvas.getContext("2d");

  let animId = 0;
  const nodes = [];
  const NODE_COUNT = 38;
  const LINK_DIST  = 145;

  function resizeBg() {
    bgCanvas.width  = window.innerWidth;
    bgCanvas.height = window.innerHeight;
  }

  function initNodes() {
    nodes.length = 0;
    for (let i = 0; i < NODE_COUNT; i++) {
      nodes.push({
        x:  Math.random() * bgCanvas.width,
        y:  Math.random() * bgCanvas.height,
        vx: (Math.random() - 0.5) * 0.45,
        vy: (Math.random() - 0.5) * 0.45,
        r:  1.5 + Math.random() * 1.5
      });
    }
  }

  function renderNodes() {
    ctx.clearRect(0, 0, bgCanvas.width, bgCanvas.height);

    for (let i = 0; i < nodes.length; i++) {
      const a = nodes[i];
      a.x += a.vx;
      a.y += a.vy;

      if (a.x < 0 || a.x > bgCanvas.width)  a.vx *= -1;
      if (a.y < 0 || a.y > bgCanvas.height) a.vy *= -1;

      for (let j = i + 1; j < nodes.length; j++) {
        const b = nodes[j];
        const dx = a.x - b.x;
        const dy = a.y - b.y;
        const dist = Math.hypot(dx, dy);

        if (dist < LINK_DIST) {
          const alpha = (1 - dist / LINK_DIST) * 0.22;
          ctx.strokeStyle = `rgba(79, 219, 191, ${alpha.toFixed(3)})`;
          ctx.lineWidth = 1;
          ctx.beginPath();
          ctx.moveTo(a.x, a.y);
          ctx.lineTo(b.x, b.y);
          ctx.stroke();
        }
      }

      ctx.fillStyle = "rgba(102, 166, 255, 0.55)";
      ctx.beginPath();
      ctx.arc(a.x, a.y, a.r, 0, Math.PI * 2);
      ctx.fill();
    }

    animId = requestAnimationFrame(renderNodes);
  }

  resizeBg();
  initNodes();
  renderNodes();
  window.addEventListener("resize", resizeBg);

  // Emscripten's GLFW reports a touch as a click with no position, so send the position first.
  // Registered before GLFW's own listener, so it runs first.
  appCanvas.addEventListener("touchstart", (event) => {
    const touch = event.targetTouches[0];
    appCanvas.dispatchEvent(new MouseEvent("mousemove", { clientX: touch.clientX, clientY: touch.clientY }));
  }, { capture: true, passive: true });

  window.Module = {
    canvas: appCanvas,
    setStatus(text) {
      const match = text.match(/\((\d+)\/(\d+)\)/);
      if (match && bar) {
        const pct = Math.min(100, Math.round((Number(match[1]) / Number(match[2])) * 100));
        bar.style.width = `${Math.max(15, pct)}%`;
      }
    },
    onRuntimeInitialized() {
      if (bar) bar.style.width = "100%";

      // Wait two frames so ImGui/WebGL finishes rendering the first UI frame underneath.
      requestAnimationFrame(() => {
        requestAnimationFrame(() => {
          loader.classList.add("hidden");
          appCanvas.focus();

          loader.addEventListener("transitionend", () => {
            cancelAnimationFrame(animId);
            window.removeEventListener("resize", resizeBg);
            loader.remove();
          }, { once: true });
        });
      });
    }
  };
})();
