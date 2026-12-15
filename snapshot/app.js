// NAGARA Snapshot Overview — Progressive interactive controls
// Follows Modern Web Guidance patterns for navbar, tabs, dialog exit/light-dismiss, and theme override.

const SCREEN_DATA = [
  {
    id: "title",
    title: "1. Title Screen",
    src: "screenshots/title.png",
    width: 1920,
    height: 1080,
    alt: "NAGARA title screen with ornate gold frame and Start Game, Settings, and Quit buttons",
    file: "snapshot/screenshots/title.png · 1920×1080 · CommonUI Lvl_Title",
    badges: [
      { cls: "badge-built", label: "✓ Built" },
      { cls: "badge-planned", label: "✦ Package Refresh" },
    ],
    current:
      "Ornate black, gold & emerald CommonUI title menu with Start Game, Settings, and Quit buttons, keyboard/gamepad prompts, and UE 5.9 build tag.",
    future:
      "Re-package into Build/Windows/Nagara.exe (current Dec 9 exe predates recent passes), verify cold boot with gamepad, and finalize title serif font.",
    futureType: "future",
  },
  {
    id: "mode-selection",
    title: "2. Mode Selection Screen",
    src: "screenshots/mode-selection.png",
    width: 1920,
    height: 1080,
    alt: "Mode selection menu offering Story Mode Chapter I The Ruins, Open World, and Back",
    file: "snapshot/screenshots/mode-selection.png · 1920×1080 · UNagaraModeScreen",
    badges: [
      { cls: "badge-built", label: "✓ Built" },
      { cls: "badge-planned", label: "✦ M1 Shell" },
    ],
    current:
      "Offers Story Mode (Chapter I · The Ruins on Lvl_Mission1), Open World (Lvl_ForestWorldV2), and Back.",
    future:
      "Verify Open World world-selector sub-screen, loading screen transition with tips, and full gamepad menu tour (C49, C70, M1).",
    futureType: "future",
  },
  {
    id: "settings",
    title: "3. Settings Menu (5 Tabs)",
    src: "screenshots/settings.png",
    width: 1920,
    height: 1080,
    alt: "Settings screen showing Graphics tab with Quality preset, Display mode, Frame rate limit 30, and description panel",
    file: "snapshot/screenshots/settings.png · 1920×1080 · UNagaraSettingsScreen",
    badges: [
      { cls: "badge-built", label: "✓ Built" },
      { cls: "badge-planned", label: "✦ M1 Audit" },
    ],
    current:
      "Graphics, Audio, Controls, Gameplay, and Accessibility tabs with live frame-rate impact descriptions, Apply, Back, and Reset Tab.",
    future:
      "Visually inspect Audio/Controls/Gameplay/Accessibility tabs (C85), add key-rebind view and Reduced Motion verification, and add owed CC-BY rock credits screen (M1).",
    futureType: "future",
  },
  {
    id: "world-start",
    title: "4. World 1 Start & In-Game HUD",
    src: "screenshots/world-start.png",
    width: 1920,
    height: 1080,
    alt: "World 1 start view showing hero, compass, objective banner, quick slots, Astra diamonds, and controls panel",
    file: "snapshot/screenshots/world-start.png · 1920×1080 · Lvl_ForestWorldV2",
    badges: [
      { cls: "badge-built", label: "✓ Built" },
      { cls: "badge-issue", label: "▲ Input Label Mismatch" },
      { cls: "badge-placeholder", label: "◌ Hero Mesh" },
    ],
    current:
      "In-game HUD (objective, compass, minimap, quick-item slots, vitals, 4 Astra diamonds), controls/combos overlay, and Highland Valley terrain.",
    future:
      "Fix input label mismatch: overlay shows Ctrl=Dodge / Space=Jump while Moves screen lists Space=Dodge and Q=Block (controller comments say Q cycles quick items). Also 4 Astra diamonds shown vs 3 in art ref (C72).",
    futureType: "issue",
  },
  {
    id: "full-map",
    title: "5. Highland Valley Full Map (Tab)",
    src: "screenshots/full-map.png",
    width: 1920,
    height: 1080,
    alt: "Highland Valley full Tab map showing west and east lobes, river, trails, camps, start, goal, and placeholder legend icons",
    file: "snapshot/screenshots/full-map.png · 1920×1080 · Highland Valley (1800×1200 m)",
    badges: [
      { cls: "badge-built", label: "✓ Built" },
      { cls: "badge-planned", label: "✦ Quests & Loops" },
    ],
    current:
      "Zoomable/pannable Tab map showing fixed World 1 layout (TrailSeed 1234), river, branching trails, camps, Start, and Goal markers.",
    future:
      "Convert placeholder markers (Side quest, Dungeon, Landmark) into playable M2 quests, add 300 m Viewpoint reveals, trail cross-links, hill clustering, and place Goal right outside the city back gate.",
    futureType: "future",
  },
  {
    id: "city-hall",
    title: "6. Hill City Temple Hall",
    src: "screenshots/city-hall.png",
    width: 1280,
    height: 720,
    alt: "Interior of the Hill City Grand Temple boss hall showing stone floor circle, torches, barred side gate, and hero",
    file: "snapshot/screenshots/city-hall.png · 1280×720 · SM_POI_GrandTemple",
    badges: [
      { cls: "badge-built", label: "✓ Built" },
      { cls: "badge-issue", label: "▲ Climb Unverified" },
    ],
    current:
      "Grand Temple interior with custom stone/moss materials (MI_Temple_Stone), torches, floor seal, and back door actor (ANagaraTempleDoor).",
    future:
      "Automated check starts inside the hall (street ends 3.7 m below hall floor). Walk from street into hall by hand, tune back-hall torch light, confirm dais footprint, and wire grate collision (C102, C106).",
    futureType: "issue",
  },
  {
    id: "boss-seal",
    title: "7. Boss Seal & Boss Bar Check",
    src: "screenshots/boss-seal.png",
    width: 1280,
    height: 720,
    alt: "Boss seal check showing Grave-Claw Scuttler boss bar at top while hero model fills foreground",
    file: "snapshot/screenshots/boss-seal.png · 1280×720 · Boss Phase 1 Check",
    badges: [
      { cls: "badge-built", label: "✓ Phase 1 Built" },
      { cls: "badge-issue", label: "▲ Close Frame" },
      { cls: "badge-placeholder", label: "◌ Grave-Claw Scuttler" },
    ],
    current:
      "Crossing entrance seals front door, wakes Grave-Claw Scuttler (Phase 1 tethered, A1–A4 tells), and shows top HP/posture bar.",
    future:
      "Check normal camera distance & hard-lock framing in hall; build Phase 2 (55% rope snap, scuttle charges, pillar stuns, 2 raiders + 1 elite adds, desperation <25%) and final Meshy boss model (M2/M5).",
    futureType: "future",
  },
  {
    id: "gear",
    title: "8. Gear & Bag Screen (Key I)",
    src: "screenshots/gear.png",
    width: 1280,
    height: 720,
    alt: "Gear screen showing Worn slots, Bag 6 of 20 items across tiers, and Common Helm comparison stats",
    file: "snapshot/screenshots/gear.png · 1280×720 · UNagaraGearScreen",
    badges: [
      { cls: "badge-built", label: "✓ Built" },
      { cls: "badge-issue", label: "▲ Live Fight Verification Owed" },
    ],
    current:
      "5 slots, 5 tiers, 13 affixes, 3 legendaries, 2 sets, stash chest, and stat delta inspection.",
    future:
      "Screen banner still notes 'Worn gear does not change combat yet (next loot step)' — unit rules exist, live combat scaling & legendary effects playtest owed (C86, C94), plus distinct item bases (M3).",
    futureType: "issue",
  },
  {
    id: "death-pick",
    title: "9. Keep One Piece (Death Pick)",
    src: "screenshots/death-pick.png",
    width: 1280,
    height: 720,
    alt: "Keep One Piece death screen letting the player pick one item out of five to save in the stash",
    file: "snapshot/screenshots/death-pick.png · 1280×720 · Death Keep-One Flow",
    badges: [
      { cls: "badge-built", label: "✓ Built" },
      { cls: "badge-issue", label: "▲ Manual Flow Owed" },
      { cls: "badge-decision", label: "◆ Death Rule" },
    ],
    current:
      "Open-world death lets player keep 1 worn or carried item in stash before resetting temporary run rewards.",
    future:
      "Hand-play full death → keep-one → next-loop flow and 0.45 s mash-lock (C86); decide whether to add Second Wind boss respawn and fixed 1 → 2 world progression.",
    futureType: "future",
  },
];

// 1. Scroll progress fallback for browsers without animation-timeline: scroll()
const progressEl = document.querySelector(".scroll-progress");
const reducedMotionQuery = window.matchMedia("(prefers-reduced-motion: reduce)");

if (progressEl && !CSS.supports("animation-timeline", "scroll()") && !reducedMotionQuery.matches) {
  const updateProgress = () => {
    const scrollable = document.documentElement.scrollHeight - window.innerHeight;
    const ratio = scrollable > 0 ? Math.min(1, Math.max(0, window.scrollY / scrollable)) : 0;
    progressEl.style.transform = `scaleX(${ratio})`;
  };
  window.addEventListener("scroll", updateProgress, { passive: true });
  updateProgress();
}

// 2. Sticky header scroll-state fallback
const stickyWrap = document.querySelector(".sticky-header-wrap");
if (stickyWrap && !CSS.supports("container-type", "scroll-state")) {
  const observer = new IntersectionObserver(
    ([entry]) => {
      stickyWrap.classList.toggle("is-stuck", entry.intersectionRatio < 1);
    },
    { threshold: [1], rootMargin: "-1px 0px 0px 0px" }
  );
  observer.observe(stickyWrap);
}

// 3. Responsive Navbar measurement (wide inline vs narrow popover)
const siteHeader = document.getElementById("site-header");
const headerInner = siteHeader?.querySelector(".header-inner");
const siteMenu = document.getElementById("site-menu");

if (siteHeader && headerInner && siteMenu) {
  let collapsedAtWidth = 0;

  const measureHeader = () => {
    if (!siteHeader.classList.contains("is-wide") && siteHeader.clientWidth <= collapsedAtWidth) {
      return;
    }

    let wasOpen = false;
    try {
      wasOpen = siteMenu.matches(":popover-open");
    } catch {}
    siteHeader.classList.add("is-measuring", "is-wide");
    siteMenu.removeAttribute("popover");

    const fitsInline = headerInner.scrollWidth <= headerInner.clientWidth;

    if (fitsInline) {
      collapsedAtWidth = 0;
    } else {
      siteHeader.classList.remove("is-wide");
      siteMenu.setAttribute("popover", "auto");
      collapsedAtWidth = siteHeader.clientWidth;
      if (wasOpen && typeof siteMenu.showPopover === "function") {
        siteMenu.showPopover();
      }
    }

    requestAnimationFrame(() => {
      siteHeader.classList.remove("is-measuring");
    });
  };

  // Close mobile popover when clicking an anchor link inside it
  siteMenu.addEventListener("click", (event) => {
    const link = event.target.closest("a");
    if (!link) return;
    if (siteMenu.hasAttribute("popover") && typeof siteMenu.hidePopover === "function") {
      try {
        siteMenu.hidePopover();
      } catch {}
    }
    for (const a of siteMenu.querySelectorAll("a")) {
      a.removeAttribute("aria-current");
    }
    link.setAttribute("aria-current", "location");
  });

  const headerObserver = new ResizeObserver(measureHeader);
  headerObserver.observe(siteHeader);
  headerObserver.observe(siteMenu);
  measureHeader();
}

// 4. Three-state Theme Override (System / Dark / Light)
const themeMeta = document.querySelector('meta[name="color-scheme"]');
const themeRadios = document.querySelectorAll('input[name="theme-mode"]');
const systemLabel = document.getElementById("system-theme-label");
const darkSchemeMql = window.matchMedia("(prefers-color-scheme: dark)");

const updateSystemThemeLabel = () => {
  if (!systemLabel) return;
  systemLabel.textContent = `System default (${darkSchemeMql.matches ? "currently dark" : "currently light"})`;
};

const applyThemeMode = (mode, persist = true) => {
  const nextMeta = mode === "light" || mode === "dark" ? mode : "light dark";
  if (themeMeta) themeMeta.content = nextMeta;

  for (const radio of themeRadios) {
    radio.checked = radio.value === mode;
  }

  if (persist) {
    try {
      if (mode === "system") {
        localStorage.removeItem("nagara-color-scheme");
      } else {
        localStorage.setItem("nagara-color-scheme", mode);
      }
    } catch {}
  }
};

const getSavedTheme = () => {
  try {
    const saved = localStorage.getItem("nagara-color-scheme");
    return saved === "light" || saved === "dark" ? saved : "system";
  } catch {
    return "system";
  }
};

updateSystemThemeLabel();
applyThemeMode(getSavedTheme(), false);

darkSchemeMql.addEventListener("change", updateSystemThemeLabel);

for (const radio of themeRadios) {
  radio.addEventListener("change", () => {
    if (radio.checked) applyThemeMode(radio.value, true);
  });
}

window.addEventListener("storage", (event) => {
  if (event.key === "nagara-color-scheme") {
    applyThemeMode(getSavedTheme(), false);
  }
});

// 5. Filter Pills + Search Filter across Screens, Systems, and Roadmap
const filterButtons = document.querySelectorAll(".filter-pill");
const searchInput = document.getElementById("card-search");
const filterableGroups = [
  { grid: document.getElementById("screens-grid"), empty: document.getElementById("screens-empty") },
  { grid: document.getElementById("systems-grid"), empty: document.getElementById("systems-empty") },
  { grid: document.getElementById("roadmap-grid"), empty: document.getElementById("roadmap-empty") },
];

let activeFilter = "all";

const applyFilters = () => {
  const query = (searchInput?.value ?? "").trim().toLowerCase();

  for (const { grid, empty } of filterableGroups) {
    if (!grid) continue;
    let visibleCount = 0;

    for (const item of grid.children) {
      const categories = (item.dataset.category ?? "").split(/\s+/);
      const matchesFilter = activeFilter === "all" || categories.includes(activeFilter);
      const matchesText = !query || item.textContent.toLowerCase().includes(query);
      const visible = matchesFilter && matchesText;
      item.hidden = !visible;
      if (visible) visibleCount += 1;
    }

    if (empty) empty.hidden = visibleCount > 0;
  }
};

for (const btn of filterButtons) {
  btn.addEventListener("click", () => {
    activeFilter = btn.dataset.filter ?? "all";
    for (const b of filterButtons) {
      b.setAttribute("aria-pressed", String(b === btn));
    }
    applyFilters();
  });
}

searchInput?.addEventListener("input", applyFilters);

// 6. Accessible Tabs (focusgroup + hidden="until-found" + beforematch + keyboard fallback)
const tablist = document.querySelector('.tablist[focusgroup]');
if (tablist) {
  const tabs = [...tablist.querySelectorAll('[role="tab"]')];
  const panels = tabs.map((tab) => document.querySelector(`[aria-labelledby="${CSS.escape(tab.id)}"]`));

  const selectTab = (nextTab, focusTab = false) => {
    for (let i = 0; i < tabs.length; i += 1) {
      const tab = tabs[i];
      const panel = panels[i];
      const isSelected = tab === nextTab;

      tab.setAttribute("aria-selected", String(isSelected));
      tab.toggleAttribute("focusgroupstart", isSelected);

      if (panel) {
        if (isSelected) {
          panel.hidden = false;
          panel.setAttribute("tabindex", "0");
        } else {
          panel.hidden = "until-found";
          panel.removeAttribute("tabindex");
        }
      }
    }

    nextTab.scrollIntoView({ block: "nearest", inline: "nearest", container: "nearest" });
    if (focusTab) nextTab.focus();
  };

  for (const tab of tabs) {
    tab.addEventListener("click", () => selectTab(tab));
    tab.addEventListener("focus", () => selectTab(tab));
  }

  // Keyboard arrow fallback when native focusgroup isn't supported
  if (!Object.hasOwn(HTMLElement.prototype, "focusGroup")) {
    tablist.addEventListener("keydown", (event) => {
      const idx = tabs.indexOf(document.activeElement);
      if (idx === -1) return;

      let nextIdx = -1;
      if (event.key === "ArrowRight") nextIdx = (idx + 1) % tabs.length;
      else if (event.key === "ArrowLeft") nextIdx = (idx - 1 + tabs.length) % tabs.length;
      else if (event.key === "Home") nextIdx = 0;
      else if (event.key === "End") nextIdx = tabs.length - 1;

      if (nextIdx !== -1) {
        event.preventDefault();
        selectTab(tabs[nextIdx], true);
      }
    });
  }

  // Sync tab state when browser find-in-page matches hidden="until-found" panel
  document.addEventListener("beforematch", (event) => {
    const matchedPanel = event.target.closest?.('[role="tabpanel"]');
    if (!matchedPanel) return;
    const ownerTab = tabs.find((t) => t.id === matchedPanel.getAttribute("aria-labelledby"));
    if (ownerTab) selectTab(ownerTab);
  });
}

// 7. Accordion Expand/Collapse All (Invoker Commands + fallback)
const toggleAllBtn = document.querySelector('[command="--toggle-all"]');
const decisionsAccordion = document.getElementById("decisions-accordion");

if (toggleAllBtn && decisionsAccordion) {
  const syncToggleLabel = () => {
    const items = [...decisionsAccordion.querySelectorAll(":scope > details")];
    const allOpen = items.length > 0 && items.every((d) => d.open);
    toggleAllBtn.setAttribute("aria-expanded", String(allOpen));
  };

  const runToggleAll = () => {
    const expand = toggleAllBtn.getAttribute("aria-expanded") !== "true";
    for (const details of decisionsAccordion.querySelectorAll(":scope > details")) {
      details.open = expand;
    }
    syncToggleLabel();
  };

  if ("commandForElement" in HTMLButtonElement.prototype) {
    decisionsAccordion.addEventListener(
      "command",
      (event) => {
        if (event.command === "--toggle-all") runToggleAll();
      },
      { capture: true }
    );
  } else {
    toggleAllBtn.addEventListener("click", runToggleAll);
  }

  decisionsAccordion.addEventListener(
    "toggle",
    (event) => {
      if (event.target.matches?.("#decisions-accordion > details")) {
        syncToggleLabel();
      }
    },
    { capture: true }
  );

  syncToggleLabel();
}

// 8. Native Screen Inspector <dialog> (closedby fallback + smooth top-layer exit fallback)
const dialog = document.getElementById("screen-dialog");
const dialogImg = document.getElementById("dialog-img");
const dialogTitle = document.getElementById("dialog-title");
const dialogBadges = document.getElementById("dialog-badges");
const dialogCurrent = document.getElementById("dialog-current");
const dialogFuture = document.getElementById("dialog-future");
const dialogFutureBox = document.getElementById("dialog-future-box");
const dialogFile = document.getElementById("dialog-file");
const dialogPrev = document.getElementById("dialog-prev");
const dialogNext = document.getElementById("dialog-next");
const dialogCloseTop = document.getElementById("dialog-close-top");

let currentScreenIdx = 0;

let supportsDisplayTransition;
const canTransitionDisplay = () => {
  if (supportsDisplayTransition !== undefined) return supportsDisplayTransition;
  if (!window.CSS?.supports?.("transition-behavior", "allow-discrete") || !document.body) {
    return false;
  }
  const probe = document.createElement("div");
  probe.style.cssText = "transition: display 1s allow-discrete !important; display: block;";
  document.body.appendChild(probe);
  getComputedStyle(probe).display;
  probe.style.display = "none";
  supportsDisplayTransition = getComputedStyle(probe).display === "block";
  probe.remove();
  return supportsDisplayTransition;
};

const supportsTopLayerExit = () =>
  Boolean(window.CSS?.supports?.("overlay", "auto") && canTransitionDisplay());

const closeDialogSmoothly = async () => {
  if (!dialog || !dialog.open) return;
  if (!supportsTopLayerExit()) {
    dialog.setAttribute("data-closing", "");
    const animations = dialog.getAnimations({ subtree: true });
    if (animations.length > 0) {
      await Promise.race([
        Promise.allSettled(animations.map((a) => a.finished)),
        new Promise((resolve) => setTimeout(resolve, 400)),
      ]);
    }
    if (!dialog.hasAttribute("data-closing")) return;
    dialog.removeAttribute("data-closing");
  }
  dialog.close();
};

const renderDialogScreen = (idx) => {
  const item = SCREEN_DATA[idx];
  if (!item || !dialog) return;
  currentScreenIdx = idx;

  if (dialogTitle) dialogTitle.textContent = item.title;
  if (dialogImg) {
    dialogImg.src = item.src;
    dialogImg.alt = item.alt;
    dialogImg.width = item.width;
    dialogImg.height = item.height;
  }
  if (dialogCurrent) dialogCurrent.textContent = item.current;
  if (dialogFuture) dialogFuture.textContent = item.future;
  if (dialogFutureBox) {
    dialogFutureBox.className = `state-row ${item.futureType === "issue" ? "is-issue" : "is-future"}`;
  }
  if (dialogFile) dialogFile.textContent = item.file;

  if (dialogBadges) {
    const badgeEls = item.badges.map((b) => {
      const span = document.createElement("span");
      span.className = `badge ${b.cls}`;
      span.textContent = b.label;
      return span;
    });
    dialogBadges.replaceChildren(...badgeEls);
  }
};

for (const btn of document.querySelectorAll("[data-inspect]")) {
  btn.addEventListener("click", () => {
    const id = btn.dataset.inspect;
    const idx = SCREEN_DATA.findIndex((s) => s.id === id);
    if (idx === -1 || !dialog) return;
    dialog.removeAttribute("data-closing");
    renderDialogScreen(idx);
    dialog.showModal();
  });
}

dialogPrev?.addEventListener("click", () => {
  renderDialogScreen((currentScreenIdx - 1 + SCREEN_DATA.length) % SCREEN_DATA.length);
});

dialogNext?.addEventListener("click", () => {
  renderDialogScreen((currentScreenIdx + 1) % SCREEN_DATA.length);
});

dialogCloseTop?.addEventListener("click", () => closeDialogSmoothly());

if (dialog) {
  dialog.addEventListener("cancel", (event) => {
    event.preventDefault();
    closeDialogSmoothly();
  });

  dialog.addEventListener("close", () => {
    dialog.returnValue = "";
    dialog.removeAttribute("data-closing");
  });

  if (!("closedBy" in HTMLDialogElement.prototype)) {
    let pressedOutside = false;
    const isOutside = (event) => {
      const r = dialog.getBoundingClientRect();
      return (
        event.clientX < r.left ||
        event.clientX > r.right ||
        event.clientY < r.top ||
        event.clientY > r.bottom
      );
    };
    dialog.addEventListener("pointerdown", (event) => {
      pressedOutside = isOutside(event);
    });
    dialog.addEventListener("pointerup", (event) => {
      if (pressedOutside && isOutside(event)) closeDialogSmoothly();
    });
  }
}
