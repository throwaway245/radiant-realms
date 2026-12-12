import { useState } from 'react';
import { BUILDING_DEFS, CAMPAIGN_REALMS, TECH_DEFS } from '../prototype/src/game/realms';
import { getSpriteAtlas } from '../prototype/src/game/sprites';
import type { TechId } from '../prototype/src/game/types';
import { CommandDock, Costs, IconButton, Objectives, RaidWatch, ResourcesBar, SelectionPanel, chapterNames, clock, upgradeCost } from './ui/Hud';
import { FieldDialog, FieldGuide } from './ui/Dialogs';
import { Icon } from './ui/Icon';
import { stored, useRealm } from './useRealm';

type Overlay = 'help' | 'settings' | 'campaign' | 'raid' | 'tech' | 'upgrade' | 'restart';

export default function App() {
  const [overlay, setOverlay] = useState<Overlay | null>(null);
  const [tech, setTech] = useState<TechId>('archery_blueprint');
  const [smallMap, setSmallMap] = useState(false);
  const [destination, setDestination] = useState<number | null>(null);
  const openTech = (id: TechId) => { setTech(id); setOverlay('tech'); };
  const close = () => { setOverlay(null); setDestination(null); };
  const game = useRealm({ dialog: overlay !== null, openHelp: () => setOverlay('help'), openTech });
  const { engine, snap } = game;
  const atlas = snap ? getSpriteAtlas() : null;
  const start = (id: number) => { close(); game.start(id); };

  function dialog() {
    if (!snap) return null;
    const limit = Math.max(1, Number(stored('radiant_realms_unlocked')) || 1);
    if (snap.status !== 'playing') {
      const won = snap.status === 'victory';
      const next = CAMPAIGN_REALMS[snap.realmId];
      return <FieldDialog title={won ? 'Realm secured' : 'The Keep has fallen'} label={`Chapter ${chapterNames[snap.realmId - 1]}`}>
        <p className="dialog-intro">{won ? `${snap.realmName} is free of the Dread Horde.` : 'The frontier needs a fresh start. Gather timber early and keep your soldiers near the Keep when raiders arrive.'}</p>
        <div className="report-line"><span>{snap.kills} enemies defeated</span><span>{clock(Math.floor(snap.timeElapsed))} elapsed</span></div>
        <div className="dialog-actions"><button className="dialog-button" onClick={() => start(snap.realmId)}>{won ? 'Replay chapter' : 'Try again'}</button>{won && next && <button className="gold-button" onClick={() => start(next.id)}>Travel to {next.name}</button>}</div>
      </FieldDialog>;
    }
    if (snap.pendingRelicChoices) return <FieldDialog title="Choose a relic" label="Spoils of the outpost">
      <p className="dialog-intro">One relic can be carried back to your settlement. Its blessing lasts for this chapter.</p>
      <div className="dialog-rows">{snap.pendingRelicChoices.map((relic) => <button key={relic.id} className="dialog-row" onClick={() => { engine.chooseRelic(relic.id); engine.emitSnapshot(); game.save(); }}>
        <span className="relic-mark" style={{ color: relic.accentColor }}><Icon name="spark" size={23} /></span><span><strong>{relic.name}</strong><small>{relic.description}</small></span><Icon name="chevron" size={13} />
      </button>)}</div>
    </FieldDialog>;
    if (overlay === 'help') return <FieldDialog title="Frontier Field Guide" label="Campaign journal" onClose={close}><FieldGuide /></FieldDialog>;
    if (overlay === 'settings') return <FieldDialog title="Game Menu" label="Radiant Realms" onClose={close}>
      <div className="dialog-rows">
        <button className="dialog-row" onClick={() => game.setMuted((v) => !v)}><Icon name={game.muted ? 'mute' : 'sound'} size={20} /><span><strong>Sound effects</strong><small>{game.muted ? 'Muted' : 'On'}</small></span><span className={`toggle ${game.muted ? '' : 'is-on'}`} /></button>
        <button className="dialog-row" onClick={() => setOverlay('campaign')}><Icon name="map" size={20} /><span><strong>Campaign realms</strong><small>View the three chapters.</small></span><Icon name="chevron" size={13} /></button>
        <button className="dialog-row" onClick={() => setOverlay('help')}><Icon name="book" size={20} /><span><strong>Field guide</strong><small>Objectives, controls, and art credits.</small></span><Icon name="chevron" size={13} /></button>
        <button className="dialog-row" onClick={() => setOverlay('restart')}><Icon name="reset" size={20} /><span><strong>Restart chapter</strong><small>Begin this settlement again.</small></span><Icon name="chevron" size={13} /></button>
      </div>
      <div className="dialog-actions"><button className="gold-button" onClick={close}>Return to the realm</button></div>
    </FieldDialog>;
    if (overlay === 'campaign') return <FieldDialog title="Frontier Campaign" label="World atlas" onClose={close}>
      <div className="dialog-rows">{CAMPAIGN_REALMS.map((realm) => <button className="dialog-row realm-row" key={realm.id} disabled={realm.id > limit}
        onClick={() => { if (realm.id === snap.realmId) close(); else { setDestination(realm.id); setOverlay('restart'); } }}>
        <span className={`realm-number biome-${realm.biome}`}>{chapterNames[realm.id - 1]}</span><span><strong>{realm.name}</strong><small>{realm.id === snap.realmId ? 'Current settlement' : realm.id > limit ? `Complete Chapter ${chapterNames[realm.id - 2]} to unlock` : realm.difficulty}</small></span>
        <Icon name={realm.id > limit ? 'lock' : 'chevron'} size={14} />
      </button>)}</div>
    </FieldDialog>;
    if (overlay === 'restart') return <FieldDialog label="Campaign journal" title={destination ? 'Leave this realm?' : 'Restart this chapter?'} onClose={close}>
      <p className="dialog-intro">Your current settlement and its local save will be replaced. Unlocked chapters will remain available.</p>
      <div className="dialog-actions"><button className="dialog-button" onClick={close}>Keep playing</button><button className="gold-button" onClick={() => start(destination ?? snap.realmId)}>{destination ? 'Start chapter' : 'Restart chapter'}</button></div>
    </FieldDialog>;
    if (overlay === 'raid') return <FieldDialog title="Raid Watch" label="Border scouts" onClose={close}>
      <p className="dialog-intro">Wave {snap.waveNumber + 1} will set out in <strong>{clock(snap.waveTimer)}</strong>. Keep a company near the settlement. Scouts report the Dread Stronghold to the northeast.</p>
      <p className="dialog-intro">If you are ready early, sound the horn for a bonus of 60 gold.</p>
      <div className="dialog-actions"><button className="dialog-button" onClick={close}>Keep preparing</button><button className="gold-button" onClick={() => { engine.callWaveEarly(); game.save(); close(); }}>Call raid now</button></div>
    </FieldDialog>;
    if (overlay === 'upgrade') return <FieldDialog title="Raise the Citadel" label="Keep upgrade / Tier II" onClose={close}>
      <p className="dialog-intro">Upgrade the Keep to add 6 population slots, increase its health and vision, and unlock Tier II research.</p>
      <div className="report-line"><Costs cost={upgradeCost} /></div>
      {!engine.canAfford(upgradeCost) && <p className="dialog-message">You need more resources for this upgrade.</p>}
      <div className="dialog-actions"><button className="gold-button" disabled={!engine.canAfford(upgradeCost)} onClick={() => { if (engine.upgradeKeep()) { close(); game.save(); } }}>Upgrade Keep</button></div>
    </FieldDialog>;
    if (overlay === 'tech') {
      const def = TECH_DEFS[tech];
      const known = snap.unlockedTechs.includes(tech);
      const tier = Boolean(def.requiresKeepTier && snap.keepTier < def.requiresKeepTier);
      const affordable = engine.canAfford(def.cost);
      return <FieldDialog title={def.name} label={`Royal codex / ${def.category}`} onClose={close}>
        <p className="dialog-intro">{def.description}</p>
        <div className="report-line"><Costs cost={def.cost} /></div>
        {tier && <p className="dialog-message">Requires a Tier II Keep.</p>}
        {!tier && !known && !affordable && <p className="dialog-message">Gather more resources to research this.</p>}
        <div className="dialog-actions"><button className="gold-button" disabled={known || tier || !affordable} onClick={() => { if (game.research(tech)) close(); }}>{known ? 'Researched' : 'Research technology'}</button></div>
      </FieldDialog>;
    }
    return null;
  }

  const day = String(1 + Math.floor((snap?.timeElapsed ?? 0) / 120)).padStart(2, '0');
  const season = snap?.season ?? 'summer';
  const weather = snap?.weather ?? 'clear';
  const weatherName = weather === 'clear' ? 'Clear' : weather === 'rain' ? 'Rain' : 'Snow';
  const weatherIcon = weather === 'clear' ? 'sun' : weather;
  const climateTitle = `${season === 'winter' ? 'Winter' : 'Summer'} · ${weatherName} · Next weather front in ${clock(snap?.weatherTimer ?? 0)} · Next season in ${clock(snap?.seasonTimer ?? 0)}`;
  const mode = snap?.placingBuilding ? `Place ${BUILDING_DEFS[snap.placingBuilding].name}` : snap?.targetingSolarFlare ? 'Aim Solar Flare' :
    snap?.commandMode === 'attack' ? 'Choose an attack destination' : snap?.commandMode === 'move' ? (snap.selectedBuildingId ? 'Choose a rally point' : 'Choose a destination') : null;

  return <main className="game-shell">
    <h1 className="sr-only">Radiant Realms</h1>
    <header className="top-bar">
      <button className="brand" onClick={() => setOverlay('campaign')} title="Open campaign atlas" aria-label="Radiant Realms campaign atlas">
        <span className="brand-seal"><Icon name="sun" size={28} /></span>
        <span className="brand-text"><span className="wordmark">Radiant Realms</span><span className="brand-subtitle">Frontier Campaign</span></span>
      </button>
      <ResourcesBar snap={snap} />
      <div className="top-controls">
        <div className={`day-indicator weather-${weather}`} title={climateTitle} aria-label={climateTitle}><Icon name={weatherIcon} size={20} /><span><small className="eyebrow"><span className="climate-season">{season === 'winter' ? 'Winter' : 'Summer'} · </span>Day {day}</small><strong>{weatherName}</strong></span></div>
        <div className="time-controls">
          <IconButton icon={snap?.paused ? 'play' : 'pause'} label={snap?.paused ? 'Resume game' : 'Pause game'} onClick={game.pause} pressed={snap?.paused} />
          <button className="icon-button speed-button" title="Toggle game speed" aria-label={`Game speed ${snap?.speed ?? 1}x. Toggle speed`} onClick={game.speed}>{snap?.speed ?? 1}x</button>
        </div>
        <IconButton icon="gear" label="Game menu" className="settings-button" onClick={() => setOverlay('settings')} />
      </div>
    </header>

    <section className="world-stage" aria-label="Playable realm">
      <canvas ref={game.canvas} className={`world-canvas ${mode ? 'is-targeting' : ''}`} aria-label="Game map. Click to select or build, right-click to order. Open the Field Guide for controls."
        tabIndex={0} onContextMenu={(e) => e.preventDefault()} onPointerDown={game.pointerDown} onPointerMove={game.pointerMove} onPointerUp={game.pointerUp}
        onPointerCancel={game.pointerCancel} onPointerLeave={game.pointerLeave} onWheel={(e) => { if (e.deltaY !== 0) game.zoom(e.deltaY < 0 ? 1 : -1, game.screenPoint(e.clientX, e.clientY)); }} />
      <div className="world-vignette" aria-hidden="true" />
      {!snap && <div className="loading-world"><Icon name="sun" size={34} /><span>Charting the frontier...</span></div>}
      {snap && atlas && <>
        <Objectives key={snap.realmId} snap={snap} onCamp={() => game.chooseBuilding('lumber_camp')} onArmy={game.armyTraining} onJournal={() => setOverlay('help')} />
        <RaidWatch snap={snap} interval={engine.realm.waveInterval} onClick={() => setOverlay('raid')} />
        {(mode || snap.paused || snap.eventBanner) && <div className="world-messages" aria-live="polite">
          {mode && <div className="mode-hint"><Icon name={snap.placingBuilding ? 'hammer' : snap.targetingSolarFlare ? 'sun' : 'flag'} size={16} /><span>{mode}</span>{snap.placingBuilding && <Costs cost={BUILDING_DEFS[snap.placingBuilding].cost} />}<button aria-label="Cancel command" title="Cancel command" onClick={() => game.clearModes()}><kbd>Esc</kbd></button></div>}
          {!mode && snap.paused && <div className="mode-hint paused-hint"><Icon name="pause" size={13} />Paused<button onClick={game.pause}>Resume</button></div>}
          {snap.eventBanner && <div key={snap.eventBanner.text} className={`event-banner ${snap.eventBanner.tone}`}><Icon name={snap.eventBanner.tone === 'warning' ? 'flag' : 'spark'} size={14} />{snap.eventBanner.text}</div>}
        </div>}
        <SelectionPanel engine={engine} snap={snap} atlas={atlas} onClear={() => game.clearSelection()} onTrain={game.train} onUpgrade={() => setOverlay('upgrade')}
          onRally={() => game.command('move', true)} onFlare={game.aimFlare} onRole={game.assignRole} onHome={game.centerHome} />
        <CommandDock tab={game.tab} onTab={game.changeTab} snap={snap} atlas={atlas} onBuild={game.chooseBuilding} onTrain={game.train} onTech={openTech}
          onArmy={game.selectArmy} onMove={() => game.command('move')} onAttack={() => game.command('attack')} onFlare={game.aimFlare} onStance={game.cycleStance} />
        <div className={`map-area ${smallMap ? 'is-expanded' : ''}`}>
          <button className="game-panel toggle-map" aria-label={smallMap ? 'Hide minimap' : 'Show minimap'} aria-expanded={smallMap} onClick={() => setSmallMap((v) => !v)}><Icon name={smallMap ? 'close' : 'map'} size={17} /></button>
          <aside className="game-panel minimap" aria-label="Realm minimap">
            <div className="minimap-heading"><span className="eyebrow"><Icon name="compass" size={13} />Realm map</span><small>{snap.exploredPct}% explored</small></div>
            <div className="map-chart"><canvas width={200} height={108} ref={game.minimap} aria-label="Click or drag the map to pan" onPointerDown={(e) => { if (e.button !== 0) return; e.currentTarget.setPointerCapture(e.pointerId); game.panMap(e); }} onPointerMove={(e) => { if (e.currentTarget.hasPointerCapture(e.pointerId)) game.panMap(e); }} />
              <span className="chart-north"><span>N</span><Icon name="compass" size={14} /></span></div>
            <div className="map-controls"><button className="map-home" onClick={game.centerHome} title="Center on the Keep (H)"><Icon name="home" size={13} />Home</button><div><IconButton icon="minus" label="Zoom out" onClick={() => game.zoom(-1)} /><IconButton icon="plus" label="Zoom in" onClick={() => game.zoom(1)} /></div></div>
          </aside>
        </div>
      </>}
    </section>
    <footer className="status-bar">
      <div className="shortcut-list"><span><Icon name="mouse" size={13} /> <b>LMB</b> Select</span><span><Icon name="mouse" size={13} /> <b>RMB</b> Order</span><span><kbd>WASD</kbd> Pan</span><span><kbd>Space</kbd> Pause</span>
        <button onClick={() => setOverlay('help')}><Icon name="help" size={13} /> Field Guide</button>
      </div>
      <div className="save-status"><span className={game.saveAvailable ? 'save-light' : 'save-light is-off'} />{game.saveAvailable ? 'Local autosave' : 'Autosave unavailable'}</div>
    </footer>
    {dialog()}
  </main>;
}