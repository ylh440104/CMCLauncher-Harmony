import { common } from '@kit.AbilityKit';
import { fileIo as fs } from '@kit.CoreFileKit';
import { resourceManager } from '@kit.LocalizationKit';
import entry from 'libentry.so';
import { LaunchPlan } from './LaunchPlan';
import { Instance, Settings } from '../model/LauncherModel';
import { ensureJdk, JdkProgress } from './JdkInstaller';

export interface RuntimeLaunchResult {
  code: number;
  status: string;
}

function join(base: string, child: string): string {
  if (base.endsWith('/')) {
    return base + child;
  }
  return base + '/' + child;
}

async function stageLwjgl(context: common.UIAbilityContext, target: string): Promise<void> {
  if (!fs.accessSync(target)) {
    fs.mkdirSync(target, true);
  }
  const manager: resourceManager.ResourceManager = context.resourceManager;
  const names: string[] = await manager.getRawFileList('lwjgl');
  for (let index = 0; index < names.length; index++) {
    const name = names[index];
    const file = join(target, name);
    if (fs.accessSync(file)) {
      continue;
    }
    const content: Uint8Array = await manager.getRawFileContent('lwjgl/' + name);
    const out = fs.openSync(file, fs.OpenMode.CREATE | fs.OpenMode.READ_WRITE | fs.OpenMode.TRUNC);
    try {
      fs.writeSync(out.fd, content.buffer as ArrayBuffer);
    } finally {
      fs.closeSync(out);
    }
  }
}

export async function launchWithRuntime(
  context: common.UIAbilityContext,
  instance: Instance,
  settings: Settings,
  plan: LaunchPlan,
  jdkMajor: number,
  onProgress: (message: string) => void
): Promise<RuntimeLaunchResult> {
  onProgress('准备 JDK ' + jdkMajor.toString());
  const jdk = await ensureJdk(context, jdkMajor, (progress: JdkProgress) => {
    if (progress.stage === 'download') {
      const mb = Math.round(progress.received / 1048576);
      onProgress('下载 JDK ' + mb.toString() + ' MB');
    } else {
      onProgress('解压 JDK');
    }
  });
  onProgress('JDK ' + jdk);
  const mcDir = join(context.filesDir, 'minecraft');
  const lwjglDir = join(mcDir, 'lwjgl-ohos');
  await stageLwjgl(context, lwjglDir);
  onProgress('获取运行槽');
  const slot: string = entry.runtimeSlotAcquire(lwjglDir);
  if (slot.length === 0) {
    return { code: -2, status: '运行槽不可用' };
  }
  const extraJvmArgs: string[] = [];
  for (let index = 0; index < plan.jvmArgs.length; index++) {
    if (!plan.jvmArgs[index].startsWith('-Xmx') && !plan.jvmArgs[index].startsWith('-Xms')) {
      extraJvmArgs.push(plan.jvmArgs[index]);
    }
  }
  onProgress('创建 JVM');
  const code: number = entry.mcLaunchWithProfileV2(
    context.filesDir,
    mcDir,
    jdkMajor.toString(),
    settings.memoryMb,
    plan.mainClass,
    plan.classpath,
    plan.gameArgs,
    extraJvmArgs,
    false
  );
  if (code !== 0) {
    entry.runtimeSlotRelease(slot);
    let status = '';
    try {
      status = entry.mcGetStatus();
    } catch (error) {
      status = 'native status unavailable';
    }
    return { code: code, status: status };
  }
  return { code: 0, status: instance.name + ' 已启动' };
}