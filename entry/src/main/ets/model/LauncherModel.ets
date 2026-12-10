import { common } from '@kit.AbilityKit';
import { preferences } from '@kit.ArkData';
import { util } from '@kit.ArkTS';

export interface GameVersion {
  id: string;
  type: string;
  url: string;
  releaseTime: string;
}

export interface Instance {
  id: string;
  name: string;
  gameVersion: string;
  loader: string;
  memoryMb: number;
  createdAt: number;
}

export interface Account {
  name: string;
  uuid: string;
  type?: string;
  accessToken?: string;
  refreshToken?: string;
  server?: string;
}

export interface Settings {
  memoryMb: number;
  jvmArgs: string;
  renderer: string;
}

const STORE_NAME = 'cmc_store';
const KEY_INSTANCES = 'instances';
const KEY_SETTINGS = 'settings';
const KEY_SELECTED = 'selected';
const KEY_ACCOUNT = 'account';

let store: preferences.Preferences | null = null;

export async function initStore(context: common.UIAbilityContext): Promise<void> {
  if (store === null) {
    store = await preferences.getPreferences(context, STORE_NAME);
  }
}

function requireStore(): preferences.Preferences {
  if (store === null) {
    throw new Error('store not initialized');
  }
  return store;
}

export function defaultSettings(): Settings {
  return {
    memoryMb: 2048,
    jvmArgs: '',
    renderer: 'auto'
  };
}

export async function loadInstances(): Promise<Instance[]> {
  const raw = await requireStore().get(KEY_INSTANCES, '[]') as string;
  return JSON.parse(raw) as Instance[];
}

export async function saveInstances(list: Instance[]): Promise<void> {
  const p = requireStore();
  await p.put(KEY_INSTANCES, JSON.stringify(list));
  await p.flush();
}

export async function loadSettings(): Promise<Settings> {
  const raw = await requireStore().get(KEY_SETTINGS, '') as string;
  if (raw.length === 0) {
    return defaultSettings();
  }
  return JSON.parse(raw) as Settings;
}

export async function saveSettings(value: Settings): Promise<void> {
  const p = requireStore();
  await p.put(KEY_SETTINGS, JSON.stringify(value));
  await p.flush();
}

export async function loadSelected(): Promise<string> {
  return await requireStore().get(KEY_SELECTED, '') as string;
}

export async function saveSelected(id: string): Promise<void> {
  const p = requireStore();
  await p.put(KEY_SELECTED, id);
  await p.flush();
}

export async function loadAccount(): Promise<Account> {
  const raw = await requireStore().get(KEY_ACCOUNT, '') as string;
  if (raw.length > 0) {
    return JSON.parse(raw) as Account;
  }
  const value: Account = {
    name: 'Player',
    uuid: util.generateRandomUUID(true)
  };
  await saveAccount(value);
  return value;
}

export async function saveAccount(value: Account): Promise<void> {
  const p = requireStore();
  await p.put(KEY_ACCOUNT, JSON.stringify(value));
  await p.flush();
}

export function createInstance(version: GameVersion, memoryMb: number): Instance {
  return {
    id: util.generateRandomUUID(false),
    name: version.id,
    gameVersion: version.id,
    loader: 'vanilla',
    memoryMb: memoryMb,
    createdAt: Date.now()
  };
}