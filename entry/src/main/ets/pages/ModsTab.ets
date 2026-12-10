import { promptAction } from '@kit.ArkUI';
import { ModProject, searchModrinth, installModrinthMod } from '../service/ModrinthService';
import { searchCurseForge, installCurseForgeMod } from '../service/CurseForgeService';

@Component
export struct ModsTab {
  @Prop gameVersion: string = '';
  @Prop loader: string = 'fabric';
  @Prop modsDir: string = '';
  @State source: string = 'modrinth';
  @State query: string = '';
  @State list: ModProject[] = [];
  @State busy: boolean = false;
  @State status: string = '';

  private async search(): Promise<void> {
    if (this.gameVersion.length === 0) {
      this.status = '请先创建实例';
      return;
    }
    this.busy = true;
    this.status = '搜索中';
    try {
      if (this.source === 'modrinth') {
        this.list = await searchModrinth(this.query, this.gameVersion, this.loader);
      } else {
        this.list = await searchCurseForge(this.query, this.gameVersion, this.loader);
      }
      this.status = '共 ' + this.list.length + ' 个结果';
    } catch (error) {
      const err = error as Error;
      this.status = err.message;
    } finally {
      this.busy = false;
    }
  }

  private async install(project: ModProject): Promise<void> {
    if (this.modsDir.length === 0) {
      this.status = '请先创建实例';
      return;
    }
    this.busy = true;
    this.status = '下载 ' + project.title;
    try {
      let target = '';
      if (project.source === 'modrinth') {
        target = await installModrinthMod(project.id, this.gameVersion, this.loader, this.modsDir);
      } else {
        target = await installCurseForgeMod(project.id, this.gameVersion, this.loader, this.modsDir);
      }
      this.status = '已安装 ' + target.substring(target.lastIndexOf('/') + 1);
      promptAction.showToast({ message: this.status });
    } catch (error) {
      const err = error as Error;
      this.status = '安装失败 ' + err.message;
    } finally {
      this.busy = false;
    }
  }

  build() {
    Column({ space: 12 }) {
      Row({ space: 8 }) {
        Button('Modrinth')
          .fontSize(14)
          .height(36)
          .backgroundColor(this.source === 'modrinth' ? $r('app.color.brand') : $r('app.color.surface_high'))
          .fontColor(this.source === 'modrinth' ? '#10130F' : $r('app.color.text_secondary'))
          .onClick(() => {
            this.source = 'modrinth';
          })
        Button('CurseForge')
          .fontSize(14)
          .height(36)
          .backgroundColor(this.source === 'curseforge' ? $r('app.color.brand') : $r('app.color.surface_high'))
          .fontColor(this.source === 'curseforge' ? '#10130F' : $r('app.color.text_secondary'))
          .onClick(() => {
            this.source = 'curseforge';
          })
        Blank()
        Text(this.gameVersion + ' · ' + this.loader)
          .fontSize(12)
          .fontColor($r('app.color.text_secondary'))
      }
      .width('100%')
      Row({ space: 8 }) {
        TextInput({ placeholder: '搜索模组', text: this.query })
          .layoutWeight(1)
          .height(44)
          .backgroundColor($r('app.color.surface'))
          .fontColor($r('app.color.text_primary'))
          .onChange((value: string) => {
            this.query = value;
          })
        Button(this.busy ? '请稍候' : '搜索')
          .height(44)
          .enabled(!this.busy)
          .backgroundColor($r('app.color.brand'))
          .fontColor('#10130F')
          .onClick(() => {
            this.search();
          })
      }
      .width('100%')
      if (this.status.length > 0) {
        Text(this.status)
          .width('100%')
          .fontSize(12)
          .fontColor($r('app.color.text_secondary'))
      }
      List({ space: 10 }) {
        ForEach(this.list, (item: ModProject) => {
          ListItem() {
            Row({ space: 12 }) {
              Column({ space: 4 }) {
                Text(item.title)
                  .fontSize(16)
                  .fontWeight(FontWeight.Medium)
                  .fontColor($r('app.color.text_primary'))
                  .maxLines(1)
                  .textOverflow({ overflow: TextOverflow.Ellipsis })
                Text(item.description)
                  .fontSize(12)
                  .fontColor($r('app.color.text_secondary'))
                  .maxLines(2)
                  .textOverflow({ overflow: TextOverflow.Ellipsis })
                Text(item.author + ' · ' + item.downloads.toString())
                  .fontSize(11)
                  .fontColor($r('app.color.text_secondary'))
              }
              .alignItems(HorizontalAlign.Start)
              .layoutWeight(1)
              Button('安装')
                .fontSize(13)
                .height(34)
                .enabled(!this.busy)
                .backgroundColor($r('app.color.surface_high'))
                .fontColor($r('app.color.brand'))
                .onClick(() => {
                  this.install(item);
                })
            }
            .width('100%')
            .padding(14)
            .backgroundColor($r('app.color.surface'))
            .borderRadius(14)
          }
        }, (item: ModProject) => item.source + item.id)
      }
      .layoutWeight(1)
      .width('100%')
    }
    .width('100%')
    .height('100%')
    .padding({ left: 20, right: 20, top: 12 })
  }
}