export interface GameLaunchParams {
  instanceId: string;
  name: string;
  gameVersion: string;
  loader: string;
  memoryMb: number;
  jvmArgs: string;
  renderer: string;
  accountName: string;
  accountUuid: string;
}

let pending: GameLaunchParams | null = null;

export function setGameLaunchParams(value: GameLaunchParams): void {
  pending = value;
}

export function getGameLaunchParams(): GameLaunchParams | null {
  return pending;
}