import { AbilityConstant, UIAbility, Want } from '@kit.AbilityKit';
import { window } from '@kit.ArkUI';
import { BusinessError } from '@kit.BasicServicesKit';
import { GameLaunchParams, setGameLaunchParams } from '../service/GameParams';

export default class GameAbility extends UIAbility {
  onCreate(want: Want, launchParam: AbilityConstant.LaunchParam): void {
    const raw = want.parameters?.['payload'] as string | undefined;
    if (raw !== undefined) {
      try {
        const params = JSON.parse(raw) as GameLaunchParams;
        setGameLaunchParams(params);
      } catch (error) {
        const err = error as BusinessError;
        console.error('game payload ' + err.message);
      }
    }
  }

  onWindowStageCreate(windowStage: window.WindowStage): void {
    windowStage.loadContent('pages/GamePage', (err) => {
      if (err.code !== 0) {
        console.error('game page load ' + err.message);
      }
    });
    windowStage.getMainWindow().then((main: window.Window) => {
      main.setPreferredOrientation(window.Orientation.LANDSCAPE);
      main.setWindowLayoutFullScreen(true);
    }).catch((err: BusinessError) => {
      console.error('game window ' + err.message);
    });
  }
}