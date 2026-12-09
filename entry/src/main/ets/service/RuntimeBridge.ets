import runtime from 'libcmc_runtime.so';

export interface LaunchRequest {
  instanceId: string;
  gameVersion: string;
  memoryMb: number;
  jvmArgs: string;
  renderer: string;
  planJson: string;
}

export interface LaunchResult {
  code: number;
  message: string;
}

export function runtimeVersion(): string {
  return runtime.runtimeVersion();
}

export function launchGame(request: LaunchRequest): LaunchResult {
  const code = runtime.launch(JSON.stringify(request));
  if (code === 0) {
    return { code: code, message: 'started' };
  }
  if (code === -1001) {
    return { code: code, message: 'runtime not installed' };
  }
  return { code: code, message: 'launch failed' };
}