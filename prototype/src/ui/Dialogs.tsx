import { useEffect, useRef, type ReactNode } from 'react';
import { Icon } from './Icon';

export function FieldDialog({ title, label, children, onClose }: { title: string; label: string; children: ReactNode; onClose?: () => void }) {
  const ref = useRef<HTMLDialogElement>(null);
  useEffect(() => {
    const dialog = ref.current;
    if (dialog && !dialog.open) dialog.showModal();
    return () => { if (dialog?.open) dialog.close(); };
  }, []);
  return <dialog ref={ref} className="field-dialog game-panel" aria-labelledby="field-dialog-title" onCancel={(e) => { e.preventDefault(); onClose?.(); }}
    onClick={(e) => { if (e.target === ref.current) { const rect = ref.current.getBoundingClientRect(); if (e.clientX < rect.left || e.clientX > rect.right || e.clientY < rect.top || e.clientY > rect.bottom) onClose?.(); } }}>
    <div className="dialog-heading">
      <div className="dialog-seal"><Icon name="book" size={22} /></div>
      <div><span className="eyebrow">{label}</span><h2 id="field-dialog-title">{title}</h2></div>
      {onClose && <button className="icon-button dialog-close" onClick={onClose} aria-label="Close dialog"><Icon name="close" /></button>}
    </div>
    <div className="dialog-body">{children}</div>
  </dialog>;
}

const controls = [
  ['Left click', 'Select a villager, soldier, or building. Drag to select a company.'],
  ['Right click', 'Order a selected unit to move, gather, or attack.'],
  ['WASD / Arrows', 'Pan the camera. You can also drag with the middle mouse button.'],
  ['Scroll / + / -', 'Zoom the map. Press H to return to the Keep.'],
  ['1 to 0', 'Choose a building. Click the ground to place it; Shift places another.'],
  ['V / R', 'Train a Villager at the Keep or a Spearman at the Barracks.'],
  ['F / X / Q', 'Select the army, attack-move, or aim the Warden\'s Solar Flare.'],
  ['Space / Esc', 'Pause the realm or cancel a command.'],
];

export function FieldGuide() {
  return <>
    <p className="dialog-intro">Build up your settlement, train a company, and march northeast to defeat the Dread Stronghold and its outposts. If your Keep falls, the realm is lost.</p>
    <dl className="control-list">{controls.map(([key, text]) => <div key={key}><dt><kbd>{key}</kbd></dt><dd>{text}</dd></div>)}</dl>
    <p className="guide-footnote">On touchscreens, drag to pan and tap a command in the Army tab before choosing a destination.</p>
    <p className="guide-footnote">Rain and snow reduce unit and building vision. Winter freezes lakes and rivers into walkable ice; summer thaws them again.</p>
    <p className="guide-footnote">Hills rise one level above the plains. Their cliffs cannot be climbed, so walk up the flat side, marked by a worn trail. Troops and buildings on a hilltop see farther, archers, mages, and towers there shoot farther, and every hill holds some gold and stone.</p>
    <p className="guide-footnote">Select sprites adapted from <a href="https://jonkeller.itch.io/arclands-asset-pack-i" target="_blank" rel="noreferrer">Arclands by Jon Keller</a> under <a href="https://creativecommons.org/licenses/by/4.0/" target="_blank" rel="noreferrer">CC BY 4.0</a>.</p>
  </>;
}