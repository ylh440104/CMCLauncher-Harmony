import runtime from 'libcmc_runtime.so';

interface RuntimeApi {
  runtimeVersion(): string;
  launch(request: string): number;
}

const runtimeApi = runtime as RuntimeApi;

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
  return runtimeApi.runtimeVersion();
}

export function launchGame(request: LaunchRequest): LaunchResult {
  const code: number = runtimeApi.launch(JSON.stringify(request));
  if (code === 0) {
    return { code: code, message: 'started' };
  }
  if (code === -1001) {
    return { code: code, message: 'runtime not installed' };
  }
  return { code: code, message: 'launch failed' };
}