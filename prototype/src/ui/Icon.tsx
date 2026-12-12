import type { ReactNode } from 'react';

export type IconName = 'sun' | 'wood' | 'stone' | 'food' | 'gold' | 'people' | 'gear' | 'pause' | 'play' | 'fast' |
  'swords' | 'hammer' | 'book' | 'chevron' | 'plus' | 'minus' | 'home' | 'close' | 'check' | 'diamond' |
  'mouse' | 'key' | 'help' | 'flag' | 'shield' | 'arrow' | 'lock' | 'sound' | 'mute' | 'map' | 'spark' |
  'expand' | 'reset' | 'heart' | 'compass' | 'rain' | 'snow';

const shapes: Record<IconName, ReactNode> = {
  sun: <><path fill="#c98c52" d="M7 0h2v4H7zM7 12h2v4H7zM0 7h4v2H0zM12 7h4v2h-4zM2 2h2v2H2zM12 2h2v2h-2zM2 12h2v2H2zM12 12h2v2h-2z"/><path fill="#f4d181" d="M6 4h4v1h1v1h1v4h-1v1h-1v1H6v-1H5v-1H4V6h1V5h1z"/><path fill="#fff0b2" d="M6 6h3v1H7v2H6z"/><path fill="#ce8e4e" d="M10 8h1v2h-1v1H7v-1h3z"/></>,
  wood: <><path fill="#513843" d="M3 9h2V7h2V5h2V3h4v1h2v5h-2v2h-2v2H9v2H4v-1H2v-4h1z"/><path fill="#9f664c" d="M4 9h2V7h2V5h2V4h3v2h-2v2H9v2H7v2H4z"/><path fill="#d4985e" d="M6 9h2V7h2V5h2v2h-2v2H8v2H6z"/><path fill="#e9b879" d="M4 11h4v3H4l-1-1v-1zM12 4h2v4h-2z"/><path fill="#ab7653" d="M5 12h2v1H5z"/></>,
  stone: <><path fill="#4b485a" d="M2 10h1V8h2V5h2V3h5v2h2v3h1v5h-2v1H4v-1H2z"/><path fill="#858598" d="M3 10h2V7h2V5h5l2 3v4h-2v1H4l-1-1z"/><path fill="#b3b2b7" d="M5 8h2V5h2V4h3v2h1v2h-2v2H5z"/><path fill="#ded2bd" d="M8 5h4v1h-2v2H8z"/></>,
  food: <><path fill="#775342" d="M7 2h2v2h3v2h2v3h-2v2h-2v2H8v2H6v-3H4V9H2V6h3V4h2z"/><path fill="#efc977" d="M7 2h2v3H7zM4 5h2v2h2v2H5V8H4zM10 5h2v3h-2v1H8V7h2zM3 8h2v2h3v3H6v-2H4v-1H3zM11 8h2v2h-2v2H9v2H7v-3h2V9h2z"/><path fill="#a9a467" d="M6 13h2v3H6z"/></>,
  gold: <><path fill="#875132" d="M5 2h6v1h2v2h1v6h-1v2h-2v1H5v-1H3v-2H2V5h1V3h2z"/><path fill="#e2a954" d="M5 3h6v1h1v2h1v5h-2v2H5v-1H4v-2H3V6h1V4h1z"/><path fill="#f8d482" d="M5 4h6v1h1v4h-1v2H5V9H4V6h1z"/><path fill="#ae723d" d="M8 5h1v1h1v1H9v1h1v2H7V9h2V8H7V6h1z"/></>,
  people: <><path fill="#514655" d="M4 2h5v1h2v2h2v1h1v4h1v4H1v-3h2V9H2V4h2z"/><path fill="#73a8a3" d="M10 5h3v4h-1v1h2v4h-4v-3H9V8h1zM4 10h5v1h2v3H2v-3h2z"/><path fill="#b0cbc0" d="M4 3h5v1h1v4H9v1H4V8H3V5h1z"/><path fill="#568b8c" d="M10 11h1v3H8v-2h2z"/></>,
  gear: <path fill="currentColor" d="M6 1h4v2h2V2h2v2h-1v2h2v4h-2v2h1v2h-2v-1h-2v2H6v-2H4v1H2v-2h1v-2H1V6h2V4H2V2h2v1h2zm0 4v1H5v4h1v1h4v-1h1V6h-1V5z" fillRule="evenodd"/>,
  pause: <path fill="currentColor" d="M4 3h3v10H4zm5 0h3v10H9z"/>,
  play: <path fill="currentColor" d="M4 2h2v1h2v2h2v1h2v1h2v2h-2v1h-2v1H8v2H6v1H4z"/>,
  fast: <path fill="currentColor" d="M2 4h2v1h2v2h2v2H6v2H4v1H2zm6 0h2v1h2v2h2v2h-2v2h-2v1H8z"/>,
  swords: <><path fill="currentColor" d="M2 2h3v1h1v2h2v2h1v2h2v1h1v2h2v2h-2v-1h-2v-2H9v-1H7V8H5V6H3V5H2zM11 2h3v3h-1v1h-2v2H9V6h1V4h1zM5 9h2v2H6v2H4v1H2v-2h2v-2h1z"/><path fill="#855a48" d="M9 10h2v2H9zm-5 0h2v2H4z"/></>,
  hammer: <><path fill="currentColor" d="M2 3h3V2h6v1h3v4h-3V6H9v8H7V6H5v1H2z"/><path fill="#725846" d="M7 8h2v6H7z"/></>,
  book: <path fill="currentColor" d="M2 2h5v1h2V2h5v1h1v10h-5v1H6v-1H1V3h1zm1 2v7h4V5H6V4zm7 0v1H9v6h4V4z" fillRule="evenodd"/>,
  chevron: <path fill="currentColor" d="M5 2h2v2h2v2h2v4H9v2H7v2H5v-3h2V9h2V7H7V5H5z"/>,
  plus: <path fill="currentColor" d="M7 2h2v5h5v2H9v5H7V9H2V7h5z"/>,
  minus: <path fill="currentColor" d="M2 7h12v2H2z"/>,
  home: <path fill="currentColor" d="M7 1h2v2h2v2h2v2h2v2h-2v5H9v-4H7v4H3V9H1V7h2V5h2V3h2z"/>,
  close: <path fill="currentColor" d="M3 3h2v2h2v2h2V5h2V3h2v2h-2v2H9v2h2v2h2v2h-2v-2H9V9H7v2H5v2H3v-2h2V9h2V7H5V5H3z"/>,
  check: <path fill="currentColor" d="M12 3h2v3h-2v2h-2v2H8v2H5v-2H3V8H2V6h3v2h2v2h1V8h2V6h2z"/>,
  diamond: <path fill="currentColor" d="M7 2h2v2h2v2h2v4h-2v2H9v2H7v-2H5v-2H3V6h2V4h2z"/>,
  mouse: <path fill="currentColor" d="M4 1h8v1h2v11h-2v2H4v-2H2V2h2zm0 2v4h3V3zm5 0v4h3V3zM4 9v4h8V9z" fillRule="evenodd"/>,
  key: <path fill="currentColor" d="M1 3h14v10H1zm2 2v6h10V5z" fillRule="evenodd"/>,
  help: <path fill="currentColor" d="M5 2h6v1h2v4h-2v2H9v2H7V8h2V6h2V4H5v2H3V3h2zm2 10h2v2H7z"/>,
  flag: <path fill="currentColor" d="M3 1h2v1h8v5h-2v2H5v6H3z"/>,
  shield: <path fill="currentColor" d="M2 2h12v8h-1v2h-2v2H9v1H7v-1H5v-2H3v-2H2zm2 2v6h2v2h4v-2h2V4z" fillRule="evenodd"/>,
  arrow: <path fill="currentColor" d="M7 1h2v2h2v2h2v2h-3v7H6V7H3V5h2V3h2z"/>,
  lock: <path fill="currentColor" d="M5 2h6v1h1v4h2v7H2V7h2V3h1zm1 2v3h4V4zm1 5v3h2V9z" fillRule="evenodd"/>,
  sound: <path fill="currentColor" d="M1 6h3V4h2V2h2v12H6v-2H4v-2H1zm9 0h2v4h-2zm2-3h2v3h1v4h-1v3h-2v-3h1V6h-1z"/>,
  mute: <path fill="currentColor" d="M1 6h3V4h2V2h2v12H6v-2H4v-2H1zm9-1h2v2h1V5h2v2h-1v2h1v2h-2V9h-1v2h-2V9h1V7h-1z"/>,
  map: <path fill="currentColor" d="M1 3h4V2h3v1h3V2h4v11h-4v1H8v-1H5v1H1zm2 2v7h2V5zm4-1v7h2V4zm4 1v7h2V4h-1v1z" fillRule="evenodd"/>,
  spark: <path fill="currentColor" d="M7 1h2v4h2v2h4v2h-4v2H9v4H7v-4H5V9H1V7h4V5h2z"/>,
  expand: <path fill="currentColor" d="M2 2h5v2H4v3H2zm7 0h5v5h-2V4H9zM2 9h2v3h3v2H2zm10 0h2v5H9v-2h3z"/>,
  reset: <path fill="currentColor" d="M2 2h2v2h2V3h5v1h2v2h1v5h-1v2h-2v1H6v-1H4v-2H3V9h2v2h2v1h4v-2h1V7h-1V5H6v1h2v2H2z"/>,
  heart: <path fill="currentColor" d="M2 3h4v1h1v1h2V4h1V3h4v1h1v5h-1v1h-1v1h-1v1h-1v1H9v1H7v-1H5v-1H4v-1H3v-1H2V9H1V4h1z"/>,
  compass: <><path fill="currentColor" d="M7 0h2v3h2v2h2v2h3v2h-3v2h-2v2H9v3H7v-3H5v-2H3V9H0V7h3V5h2V3h2z"/><path fill="#232935" d="M7 5h2v2h2v2H9v2H7V9H5V7h2z"/></>,
  rain: <><path fill="#a9c6cd" d="M4 2h6v1h2v2h2v4H3V8H1V5h2V3h1z"/><path fill="#d7e1d9" d="M4 3h5v1h2v2h2v1H4V6H3V5h1z"/><path fill="#78a9bb" d="M3 10h2v2H4v2H2v-2h1zM8 10h2v2H9v2H7v-2h1zM12 10h2v2h-1v2h-2v-2h1z"/></>,
  snow: <path fill="currentColor" d="M7 1h2v3h1V3h2v1h-1v2h2V5h2v1h-1v1h2v2h-3v1h2v2h-2v-1h-2v2h1v1h-2v-1h-1v3H7v-3H6v1H4v-1h1v-2H3v1H1v-2h2V9H1V7h2V6H2V5h2v1h2V4H5V3h2v1h1V1zm0 5v1H6v2h1v1h2V9h1V7H9V6z"/>,
};

export function Icon({ name, size = 16, className }: { name: IconName; size?: number; className?: string }) {
  return <svg className={className} width={size} height={size} viewBox="0 0 16 16" fill="none" shapeRendering="crispEdges" aria-hidden="true">{shapes[name]}</svg>;
}