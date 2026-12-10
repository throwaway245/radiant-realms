import { useState, type CSSProperties, type ReactNode } from 'react';
import type { RadiantRealmsEngine } from '../../prototype/src/game/engine';
import { BUILDING_DEFS, TECH_DEFS, UNIT_DEFS } from '../../prototype/src/game/realms';
import type { SpriteAtlas } from '../../prototype/src/game/sprites';
import type { GameSnapshot, PlayerBuildingKind, Resources, ResourceType, TechId, UnitKind } from '../../prototype/src/game/types';
import { Icon, type IconName } from './Icon';

export const resourceKinds: ResourceType[] = ['wood', 'stone', 'food', 'gold'];
export const chapterNames = ['I', 'II', 'III'];
export const clock = (n: number) => `${String(Math.floor(n / 60)).padStart(2, '0')}:${String(n % 60).padStart(2, '0')}`;
export const upgradeCost = { wood: 160, stone: 140, gold: 80 };
export type CommandTab = 'build' | 'army' | 'research';

export function Costs({ cost }: { cost: Partial<Resources> }) {
  return <span className="costs">{resourceKinds.filter((r) => cost[r]).map((r) => <span key={r} title={`${cost[r]} ${r}`}><Icon name={r} size={15} />{cost[r]}<span className="sr-only"> {r}</span></span>)}</span>;
}

export function IconButton({ icon, label, onClick, pressed, className = '', disabled }: {
  icon: IconName; label: string; onClick: () => void; pressed?: boolean; className?: string; disabled?: boolean;
}) {
  return <button className={`icon-button ${className}`} type="button" title={label} aria-label={label} aria-pressed={pressed} onClick={onClick} disabled={disabled}><Icon name={icon} /></button>;
}

export function ResourcesBar({ snap }: { snap: GameSnapshot | null }) {
  return <div className="resources" aria-label="Settlement resources">
    {resourceKinds.map((kind) => <div className="resource" key={kind} title={`${kind[0].toUpperCase() + kind.slice(1)}: ${snap?.resources[kind] ?? 0}`}>
      <Icon name={kind} size={27} /><div><span className="resource-label">{kind}</span><strong data-resource={kind}>{Math.floor(snap?.resources[kind] ?? 0)}</strong></div>
    </div>)}
    <div className="resource resource-pop" title="Population"><Icon name="people" size={26} /><div><span className="resource-label">Population</span><strong>{snap?.popCurrent ?? 0}<small> / {snap?.popMax ?? 0}</small></strong></div></div>
  </div>;
}

export function Objectives({ snap, onCamp, onArmy, onJournal }: { snap: GameSnapshot; onCamp: () => void; onArmy: () => void; onJournal: () => void }) {
  const [open, setOpen] = useState(() => window.innerWidth >= 650);
  const goals = [
    { name: 'Build a Lumber Camp', done: snap.builtLumberCamp, action: onCamp },
    { name: 'Train two soldiers', done: snap.trainedSoldiers >= 2, action: onArmy, counter: `${Math.min(2, snap.trainedSoldiers)}/2` },
    { name: 'Defeat the Dread Horde', done: snap.enemyBuildingsRemaining === 0, action: onJournal },
  ];
  const completed = goals.filter((g) => g.done).length;
  const next = goals.findIndex((g) => !g.done);
  return <aside className="game-panel objectives" aria-label="Chapter objectives">
    <button className="chapter-heading" onClick={() => setOpen((v) => !v)} aria-expanded={open} title={open ? 'Collapse objectives' : 'Expand objectives'}>
      <span className="eyebrow chapter-number"><Icon name="diamond" size={10} /> Chapter {chapterNames[snap.realmId - 1]}</span>
      <span className="chapter-title">{snap.realmName}</span>
      <Icon name="chevron" size={13} className={open ? 'fold-chevron is-open' : 'fold-chevron'} />
    </button>
    {open && <div className="objective-body">
      <div className="objective-caption"><span className="eyebrow">Objectives</span><span className="mono">{completed}/{goals.length}</span></div>
      <ul className="objective-list">
        {goals.map((goal, i) => <li key={goal.name}>
          <button className={`objective ${goal.done ? 'is-complete' : i === next ? 'is-current' : ''}`} onClick={goal.action} disabled={goal.done}>
            <span className="quest-tick">{goal.done ? <Icon name="check" size={10} /> : i === next ? <span /> : null}</span>
            <span>{goal.name}</span>{goal.counter && !goal.done && <small>{goal.counter}</small>}
          </button>
        </li>)}
      </ul>
    </div>}
  </aside>;
}

export function RaidWatch({ snap, interval, onClick }: { snap: GameSnapshot; interval: number; onClick: () => void }) {
  const pending = Math.max(0, Math.min(100, (snap.waveTimer / interval) * 100));
  return <button className={`game-panel raid-watch ${snap.waveTimer < 16 ? 'raid-urgent' : ''}`} onClick={onClick} aria-label="Raid watch details">
    <span className="raid-emblem"><Icon name="swords" size={20} /></span>
    <span className="raid-content"><span className="eyebrow">Next raid</span><strong>{clock(snap.waveTimer)}</strong></span>
    <span className="raid-round">WAVE {String(snap.waveNumber + 1).padStart(2, '0')}</span>
    <span className="raid-track"><span style={{ width: `${pending}%` }} /></span>
  </button>;
}

type SelectionProps = {
  engine: RadiantRealmsEngine; snap: GameSnapshot; atlas: SpriteAtlas; onClear: () => void;
  onTrain: (kind: UnitKind, bld?: string) => void; onUpgrade: () => void; onRally: () => void; onFlare: () => void;
  onRole: (role: ResourceType) => void; onHome: () => void;
};

export function SelectionPanel({ engine, snap, atlas, onClear, onTrain, onUpgrade, onRally, onFlare, onRole, onHome }: SelectionProps) {
  const building = engine.buildings.find((b) => b.id === snap.selectedBuildingId);
  const node = engine.nodes.find((n) => n.id === snap.selectedNodeId);
  const unit = engine.units.find((u) => u.id === snap.selectedUnitIds[0]);
  const multiple = snap.selectedUnitIds.length > 1;
  const name = building ? BUILDING_DEFS[building.kind].name : unit ? multiple ? `Company of ${snap.selectedUnitIds.length}` : UNIT_DEFS[unit.kind].name :
    node ? { tree: 'Fir Tree', oak: 'Oak Tree', stone: 'Stone Outcrop', gold: 'Gold Vein', berry: 'Berry Bush' }[node.kind] : 'Settlement';
  const detail = building ? building.faction === 'enemy' ? 'Dread Horde' : building.kind === 'keep' ? `Town center / Tier ${building.tier === 1 ? 'I' : 'II'}` : building.constructed ? BUILDING_DEFS[building.kind].category : 'Under construction' :
    unit ? multiple ? 'Selected units' : unit.kind === 'serf' ? `Worker / ${unit.workerRole}` : unit.kind === 'warden' ? 'Radiant champion' : 'Royal army' : node ? `${node.resource} deposit` : 'No unit selected';
  const standing = building ?? (multiple ? undefined : unit);
  const highGround = Boolean(standing && engine.isHighGround(standing.x, standing.y));
  const preview = building ? building.kind === 'keep' && building.tier === 2 ? atlas.keepTier2Icon : atlas.buildingIcons[building.kind] : unit ? atlas.unitIcons[unit.kind] : null;
  const hp = building?.hp ?? unit?.hp ?? node?.amount ?? 0;
  const maxHp = building?.maxHp ?? unit?.maxHp ?? node?.maxAmount ?? 1;
  const progress = building && !building.constructed ? building.buildProgress : hp / maxHp;
  const training = building?.constructed && building.faction === 'player' ? Object.values(UNIT_DEFS).filter((u) => u.trainedAt === building.kind) : [];
  const currentQueue = building?.queue[0];
  const hasSelection = Boolean(unit || building || node);
  const roman = building?.tier === 2 ? 'II' : 'I';
  return <aside className="game-panel inspector" aria-label="Selection details">
    <div className="inspector-main">
      <div className="portrait">{preview ? <img src={preview} alt="" draggable={false} /> : <Icon name={node?.resource ?? 'home'} size={28} />}</div>
      <div className="inspector-info"><span className="eyebrow inspector-kind" title={highGround ? 'On high ground: wider sight, and longer reach for archers, mages, and towers.' : undefined}>{detail}{highGround ? ' / High ground' : ''}</span><h2>{name}</h2>
        {hasSelection && <div className="hitpoints"><div className="hp-track"><span style={{ width: `${Math.max(0, Math.min(progress, 1)) * 100}%` }} /></div><span>{building && !building.constructed ? `${Math.floor(progress * 100)}%` : `${Math.ceil(hp)} / ${maxHp}${node ? '' : ' HP'}`}</span></div>}
      </div>
      {hasSelection && <button className="inspector-close" aria-label="Clear selection" onClick={onClear}><Icon name="close" size={11} /></button>}
    </div>
    {!!currentQueue && <div className="train-queue"><span style={{ width: `${(currentQueue.progress / currentQueue.duration) * 100}%` }} /><small>{UNIT_DEFS[currentQueue.unitKind].name} in training{(building?.queue.length ?? 0) > 1 ? ` +${building!.queue.length - 1}` : ''}</small></div>}
    <div className="inspector-actions">
      {!!training.length && training.map((def, i) => <button key={def.kind} className={`hud-button ${i === 0 ? 'hud-action-primary' : ''}`} title={`${def.name} (${resourceKinds.filter((r) => def.cost[r]).map((r) => `${def.cost[r]} ${r}`).join(', ')})`} onClick={() => onTrain(def.kind, building!.id)}>
        {i === 0 && <Icon name={def.kind === 'serf' ? 'people' : 'swords'} size={14} />}{def.kind === 'serf' ? 'Train Villager' : def.name.replace('Royal ', '').replace('Sunbow ', '')}{def.kind === 'serf' && <kbd>V</kbd>}
      </button>)}
      {building?.kind === 'keep' && roman === 'I' && <IconButton icon="arrow" label="Upgrade Keep to Tier II" onClick={onUpgrade} />}
      {!!training.length && building?.kind !== 'keep' && <IconButton icon="flag" label="Set rally point" onClick={onRally} pressed={snap.commandMode === 'move'} />}
      {unit?.kind === 'warden' && <button className="hud-button hud-action-primary" onClick={onFlare}><Icon name="sun" size={15} />Solar Flare<kbd>Q</kbd></button>}
      {unit?.kind === 'serf' && !multiple && !building && resourceKinds.map((r) => <IconButton key={r} icon={r} label={`Assign to ${r}`} onClick={() => onRole(r)} pressed={unit.workerRole === r} />)}
      {!hasSelection && <button className="hud-button hud-action-primary" onClick={onHome}><Icon name="home" size={14} />Select the Keep<kbd>H</kbd></button>}
      {node && <span className="selection-hint">Order a villager here to gather.</span>}
      {building && !building.constructed && <span className="selection-hint">A nearby villager will build this.</span>}
      {building?.faction === 'enemy' && <span className="selection-hint">Order your army to attack.</span>}
      {unit && unit.kind !== 'serf' && unit.kind !== 'warden' && <span className="selection-hint">Right-click to issue an order.</span>}
    </div>
  </aside>;
}

const buildings: { kind: PlayerBuildingKind; label: string }[] = [
  { kind: 'cottage', label: 'Cottage' }, { kind: 'lumber_camp', label: 'Lumber Camp' },
  { kind: 'quarry', label: 'Quarry' }, { kind: 'windmill', label: 'Windmill' },
  { kind: 'barracks', label: 'Barracks' }, { kind: 'watchtower', label: 'Watchtower' },
  { kind: 'stone_wall', label: 'Stone Wall' }, { kind: 'archery_range', label: 'Archery Range' },
  { kind: 'blacksmith', label: 'Blacksmith' }, { kind: 'sun_sanctum', label: 'Sun Sanctum' },
];

export const buildHotkeys = Object.fromEntries(buildings.map(({ kind }) => [BUILDING_DEFS[kind].hotkey!, kind])) as Record<string, PlayerBuildingKind>;

function Slot({ label, icon, img, keyHint, locked, active, onClick, detail, recommended, children }: {
  label: string; icon?: IconName; img?: string; keyHint?: string; locked?: boolean; active?: boolean;
  onClick: () => void; detail?: string; recommended?: boolean; children?: ReactNode;
}) {
  return <button className={`dock-slot ${recommended ? 'is-recommended' : ''} ${locked ? 'is-locked' : ''}`} aria-label={label} aria-pressed={active} onClick={onClick}>
    {keyHint && <span className="slot-key">{keyHint}</span>}
    {locked && <Icon className="slot-lock" name="lock" size={12} />}
    {img ? <img src={img} alt="" draggable={false} /> : icon && <Icon className="slot-icon" name={icon} size={28} />}
    <span className="slot-label">{label}</span>
    {detail && <span className="slot-tip" aria-hidden="true"><strong>{label}</strong><span>{detail}</span>{children}</span>}
  </button>;
}

type DockProps = {
  tab: CommandTab; onTab: (tab: CommandTab) => void; snap: GameSnapshot; atlas: SpriteAtlas;
  onBuild: (kind: PlayerBuildingKind) => void; onTrain: (kind: UnitKind) => void; onTech: (tech: TechId) => void;
  onArmy: () => void; onMove: () => void; onAttack: () => void; onFlare: () => void; onStance: () => void;
};

export function CommandDock({ tab, onTab, snap, atlas, onBuild, onTrain, onTech, onArmy, onMove, onAttack, onFlare, onStance }: DockProps) {
  const [pages, setPages] = useState({ build: 0, research: 0, army: 0 });
  const page = pages[tab];
  const tabs: readonly [CommandTab, string, IconName][] = [['build', 'Build', 'hammer'], ['army', 'Army', 'swords'], ['research', 'Research', 'book']];
  const visible = tab === 'build' ? buildings.slice(page * 7, page * 7 + 7) : [];
  const techs = tab === 'research' ? Object.values(TECH_DEFS).slice(page * 7, page * 7 + 7) : [];
  const techIcons: Record<TechId, IconName> = { archery_blueprint: 'flag', watchtower_blueprint: 'shield', blacksmith_blueprint: 'hammer', knight_training: 'swords',
    sanctum_blueprint: 'sun', tempered_blades: 'swords', plate_armor: 'shield', forester_axes: 'wood', prismatic_rites: 'spark' };
  return <section className="game-panel command-dock" aria-label="Command palette">
    <div className="dock-header">
      <div className="dock-tabs" role="group" aria-label="Command category">
        {tabs.map(([id, name, icon]) => <button key={id} aria-pressed={tab === id} onClick={() => onTab(id)}><Icon name={icon} size={15} />{name}</button>)}
      </div>
      <div className="dock-page">{tab === 'army' ? <span className="eyebrow">{snap.armyCount} in company</span> : <>
        <IconButton icon="chevron" label="Previous page" className="reverse" onClick={() => setPages({ ...pages, [tab]: 0 })} disabled={page === 0} />
        <span>{page + 1} / 2</span>
        <IconButton icon="chevron" label="Next page" onClick={() => setPages({ ...pages, [tab]: 1 })} disabled={page === 1} />
      </>}</div>
    </div>
    <div className="dock-slots" style={{ '--slots': 7 } as CSSProperties}>
      {tab === 'build' && visible.map(({ kind, label }) => {
        const def = BUILDING_DEFS[kind];
        const locked = Boolean(def.requiresTech && !snap.unlockedTechs.includes(def.requiresTech));
        return <Slot key={kind} label={label} img={atlas.buildingIcons[kind]} keyHint={def.hotkey} active={snap.placingBuilding === kind} locked={locked}
          detail={locked ? `Requires ${TECH_DEFS[def.requiresTech!].name}.` : def.description} recommended={kind === 'lumber_camp' && !snap.builtLumberCamp}
          onClick={() => onBuild(kind)}><Costs cost={def.cost} /></Slot>;
      })}
      {tab === 'research' && techs.map((tech) => <Slot key={tech.id} label={tech.name} icon={techIcons[tech.id]} active={snap.unlockedTechs.includes(tech.id)}
        locked={Boolean(tech.requiresKeepTier && snap.keepTier < tech.requiresKeepTier)} detail={snap.unlockedTechs.includes(tech.id) ? 'Already researched.' : tech.description} onClick={() => onTech(tech.id)}><Costs cost={tech.cost} /></Slot>)}
      {tab === 'army' && <>
        <Slot label="Recruit Spear" img={atlas.unitIcons.spearman} keyHint="R" detail="Recruit a Spearman from the nearest Royal Barracks." onClick={() => onTrain('spearman')}><Costs cost={UNIT_DEFS.spearman.cost} /></Slot>
        <Slot label="Select Army" icon="people" keyHint="F" detail="Select all your military units." onClick={onArmy} />
        <Slot label="Move" icon="flag" active={snap.commandMode === 'move'} detail="Choose a destination for the selected units." onClick={onMove} />
        <Slot label="Attack" icon="swords" keyHint="X" active={snap.commandMode === 'attack'} detail="March and attack enemies along the way." onClick={onAttack} />
        <Slot label="Solar Flare" icon="sun" keyHint="Q" active={snap.targetingSolarFlare} detail={snap.heroAbilityReadyIn ? `Ready in ${snap.heroAbilityReadyIn} seconds.` : 'The Warden calls down a burst of sunlight.'} onClick={onFlare} />
        <Slot label={snap.armyStance[0].toUpperCase() + snap.armyStance.slice(1)} icon="shield" detail="Cycle between Defend, Hold, and Aggressive stances." onClick={onStance} />
        <Slot label="Recruit Archer" img={atlas.unitIcons.archer} locked={!snap.unlockedTechs.includes('archery_blueprint')} detail="Recruit a Sunbow Archer from an Archery Range." onClick={() => onTrain('archer')}><Costs cost={UNIT_DEFS.archer.cost} /></Slot>
      </>}
    </div>
  </section>;
}